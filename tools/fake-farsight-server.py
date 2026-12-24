#!/usr/bin/env python3
"""Fake RFB server with the TightVNC handshake, for the input control tests.

Listens on 127.0.0.1 only and speaks RFB 3.8 with security type Tight (16), no
tunnelling and no authentication, like a TightVNC 2.8 server configured
without a password. The framebuffer is a still picture sent with Raw encoding.

--mode tightvnc   advertises what a TightVNC server advertises for the
                  clipboard (UTF-8 cut text, vendor TGHT) and nothing else:
                  the viewer must behave exactly as before.
--mode farsight   also advertises the input control capabilities of the
                  FarSight server (vendor FSVC, see libs/rfb/MsgDefs.h,
                  InputControlDefs): local activity reports and the input lock.

In farsight mode the server answers LOCAL_ACTIVITY_ENABLE with the state
given by --activity (a list of "on@SECONDS" / "off@SECONDS" steps counted
from the request) and answers each INPUT_LOCK_REQUEST as --lock-reply says
(confirm, refuse or none). It never locks anything: it is a fake.

Every message of the viewer is recorded; the JSON log (--log) lists the bytes
the viewer sent during the handshake and the code of each later message, so a
test can prove that a viewer sent no FarSight message to a TightVNC server.

Examples:
  python tools/fake-farsight-server.py --port 5921 --mode farsight --activity on@1 --duration 120
  python tools/fake-farsight-server.py --port 5922 --mode tightvnc --log build-logs/tight.json
"""
import argparse
import json
import socket
import struct
import sys
import threading
import time

SEC_TIGHT = 16

CLIENT_CUT_TEXT_UTF8 = 0xFC000200
ENABLE_CUT_TEXT_UTF8 = 0xFC000201
SERVER_CUT_TEXT_UTF8 = 0xFC000200
LOCAL_ACTIVITY_ENABLE = 0xFC000402
INPUT_LOCK_REQUEST = 0xFC000403
LOCAL_ACTIVITY_STATE = 0xFC000401
INPUT_LOCK_STATE = 0xFC000402

LOCK_ANSWER = 0
LOCK_REFUSED = 1


def cap(code, vendor, name):
    return struct.pack('>I', code) + vendor + name


def recv_exact(sock, count, record=None):
    chunks = []
    while count:
        chunk = sock.recv(count)
        if not chunk:
            raise ConnectionError('client closed the connection')
        chunks.append(chunk)
        count -= len(chunk)
    data = b''.join(chunks)
    if record is not None:
        record.append(data)
    return data


class PixelFormat:
    def __init__(self, bpp=32, depth=24, big_endian=0, maxes=(255, 255, 255), shifts=(16, 8, 0)):
        self.bpp, self.depth, self.big_endian = bpp, depth, big_endian
        self.maxes, self.shifts = maxes, shifts

    @classmethod
    def parse(cls, data):
        bpp, depth, big_endian, true_color, rmax, gmax, bmax, rsh, gsh, bsh = struct.unpack('>BBBBHHHBBB3x', data)
        if not true_color or bpp not in (8, 16, 32):
            raise ValueError('unsupported pixel format bpp=%d' % bpp)
        return cls(bpp, depth, big_endian, (rmax, gmax, bmax), (rsh, gsh, bsh))

    def pack(self):
        return struct.pack('>BBBBHHHBBB3x', self.bpp, self.depth, self.big_endian, 1, *self.maxes, *self.shifts)

    def pixel(self, rgb):
        value = 0
        for channel, maximum, shift in zip(rgb, self.maxes, self.shifts):
            value |= (channel * maximum // 255) << shift
        return value.to_bytes(self.bpp // 8, 'big' if self.big_endian else 'little')


def picture(width, height, pf):
    """A calm desktop: a slate background, a lighter band and a few windows."""
    rows = []
    background = pf.pixel((44, 62, 80))
    band = pf.pixel((52, 73, 94))
    window = pf.pixel((236, 240, 241))
    title = pf.pixel((41, 128, 185))
    boxes = [(80, 70, 520, 330), (640, 160, 1180, 520), (180, 420, 560, 640)]
    for y in range(height):
        row = bytearray((band if 0 <= y % 120 < 4 else background) * width)
        for left, top, right, bottom in boxes:
            if top <= y < bottom:
                color = title if y < top + 28 else window
                size = len(color)
                row[left * size:right * size] = color * (right - left)
        rows.append(bytes(row))
    return b''.join(rows)


class Server:
    def __init__(self, args):
        self.args = args
        self.width, self.height = (int(v) for v in args.size.split('x'))
        self.log = {'mode': args.mode, 'sessions': []}
        self.lock = threading.Lock()
        self.done = threading.Event()

    def caps(self):
        server_caps = [cap(SERVER_CUT_TEXT_UTF8, b'TGHT', b'UTF8CUTS')]
        client_caps = [cap(CLIENT_CUT_TEXT_UTF8, b'TGHT', b'UTF8CUTC'),
                       cap(ENABLE_CUT_TEXT_UTF8, b'TGHT', b'UTF8CUTE')]
        if self.args.mode == 'farsight':
            server_caps += [cap(LOCAL_ACTIVITY_STATE, b'FSVC', b'FSVCLAST'),
                            cap(INPUT_LOCK_STATE, b'FSVC', b'FSVCILST')]
            client_caps += [cap(LOCAL_ACTIVITY_ENABLE, b'FSVC', b'FSVCLAEN'),
                            cap(INPUT_LOCK_REQUEST, b'FSVC', b'FSVCILRQ')]
        return (struct.pack('>HHHH', len(server_caps), len(client_caps), 0, 0)
                + b''.join(server_caps) + b''.join(client_caps))

    def serve(self):
        listener = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        listener.bind(('127.0.0.1', self.args.port))
        listener.listen(4)
        listener.settimeout(0.5)
        print('LISTENING 127.0.0.1:%d mode=%s' % (self.args.port, self.args.mode), flush=True)
        deadline = time.monotonic() + self.args.duration
        while time.monotonic() < deadline and not self.done.is_set():
            try:
                sock, _ = listener.accept()
            except socket.timeout:
                continue
            threading.Thread(target=self.handle, args=(sock,), daemon=True).start()
        listener.close()
        self.write_log()

    def write_log(self):
        if self.args.log:
            with self.lock:
                with open(self.args.log, 'w', encoding='utf-8') as out:
                    json.dump(self.log, out, indent=1)

    def handle(self, sock):
        session = {'handshake': '', 'messages': [], 'sent': []}
        with self.lock:
            self.log['sessions'].append(session)
        write_lock = threading.Lock()

        def send(data, what=None):
            with write_lock:
                sock.sendall(data)
            if what:
                session['sent'].append(what)
                print('SENT %s' % what, flush=True)
                self.write_log()

        try:
            record = []
            sock.sendall(b'RFB 003.008\n')
            recv_exact(sock, 12, record)
            sock.sendall(bytes([1, SEC_TIGHT]))
            if recv_exact(sock, 1, record) != bytes([SEC_TIGHT]):
                raise ValueError('the viewer did not take the Tight security type')
            # No tunnelling and no authentication type: what a TightVNC server
            # without a password sends (the viewer then picks None).
            sock.sendall(struct.pack('>I', 0) + struct.pack('>I', 0))
            sock.sendall(struct.pack('>I', 0))              # SecurityResult ok
            recv_exact(sock, 1, record)                     # ClientInit
            session['handshake'] = b''.join(record).hex()
            name = self.args.name.encode('utf-8')
            pf = PixelFormat()
            sock.sendall(struct.pack('>HH', self.width, self.height) + pf.pack()
                         + struct.pack('>I', len(name)) + name + self.caps())
            print('CONNECTED', flush=True)
            self.read_loop(sock, session, send)
        except (ConnectionError, OSError, ValueError) as error:
            print('session ended: %s' % error, flush=True)
        session['ended'] = True
        self.write_log()
        sock.close()

    def activity_steps(self):
        steps = []
        for item in filter(None, self.args.activity.split(',')):
            state, _, at = item.partition('@')
            steps.append((float(at or 0), state == 'on'))
        return sorted(steps)

    def read_loop(self, sock, session, send):
        pf = PixelFormat()
        frame = None
        while True:
            kind = recv_exact(sock, 1)[0]
            code = kind
            if kind == 0xFC:
                code = 0xFC000000 | int.from_bytes(recv_exact(sock, 3), 'big')
            entry = {'code': '0x%X' % code}
            if code == 0:
                pf = PixelFormat.parse(recv_exact(sock, 19)[3:])
                frame = None
            elif code == 2:
                count = struct.unpack('>xH', recv_exact(sock, 3))[0]
                recv_exact(sock, 4 * count)
            elif code == 3:
                incremental, x, y, w, h = struct.unpack('>BHHHH', recv_exact(sock, 9))
                if not incremental:
                    if frame is None:
                        frame = picture(self.width, self.height, pf)
                    send(struct.pack('>BxH', 0, 1) + struct.pack('>HHHHi', 0, 0, self.width, self.height, 0) + frame)
                entry = None if incremental else entry
            elif code == 4:
                recv_exact(sock, 7)
            elif code == 5:
                recv_exact(sock, 5)
                entry = None
            elif code == 6:
                length = struct.unpack('>3xI', recv_exact(sock, 7))[0]
                recv_exact(sock, length)
            elif code == ENABLE_CUT_TEXT_UTF8:
                pass
            elif code == CLIENT_CUT_TEXT_UTF8:
                length = struct.unpack('>I', recv_exact(sock, 4))[0]
                recv_exact(sock, length)
            elif code == LOCAL_ACTIVITY_ENABLE and self.args.mode == 'farsight':
                threading.Thread(target=self.play_activity, args=(send,), daemon=True).start()
            elif code == INPUT_LOCK_REQUEST and self.args.mode == 'farsight':
                lock = recv_exact(sock, 1)[0] != 0
                entry['lock'] = lock
                if self.args.lock_reply == 'confirm':
                    send(struct.pack('>IBB', INPUT_LOCK_STATE, 1 if lock else 0, LOCK_ANSWER),
                         'INPUT_LOCK_STATE %d' % (1 if lock else 0))
                elif self.args.lock_reply == 'refuse':
                    send(struct.pack('>IBB', INPUT_LOCK_STATE, 0, LOCK_REFUSED), 'INPUT_LOCK_STATE 0 refused')
            else:
                session['messages'].append({'code': '0x%X' % code, 'unknown': True})
                raise ValueError('unknown client message 0x%X' % code)
            if entry is not None:
                session['messages'].append(entry)
                print('RECEIVED %s' % entry, flush=True)
                self.write_log()

    def play_activity(self, send):
        start = time.monotonic()
        send(struct.pack('>IB', LOCAL_ACTIVITY_STATE, 0), 'LOCAL_ACTIVITY_STATE 0')
        for at, on in self.activity_steps():
            delay = start + at - time.monotonic()
            if delay > 0:
                time.sleep(delay)
            try:
                send(struct.pack('>IB', LOCAL_ACTIVITY_STATE, 1 if on else 0),
                     'LOCAL_ACTIVITY_STATE %d' % (1 if on else 0))
            except OSError:
                return


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--port', type=int, default=5921, help='TCP port on 127.0.0.1 (default 5921)')
    parser.add_argument('--mode', choices=('tightvnc', 'farsight'), default='tightvnc')
    parser.add_argument('--size', default='1280x720')
    parser.add_argument('--name', default='FAKE-PC')
    parser.add_argument('--activity', default='', help='e.g. "on@1,off@30" (farsight mode)')
    parser.add_argument('--lock-reply', choices=('confirm', 'refuse', 'none'), default='confirm')
    parser.add_argument('--duration', type=float, default=120, help='seconds before the server exits')
    parser.add_argument('--log', default=None, help='JSON log of what the viewer sent')
    args = parser.parse_args()
    if args.port in (5800, 5900):
        sys.exit('ports 5800 and 5900 belong to the TightVNC server')
    Server(args).serve()


if __name__ == '__main__':
    main()
