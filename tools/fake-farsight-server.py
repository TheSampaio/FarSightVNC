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
                  InputControlDefs): local activity reports and the input lock,
                  the chat (ChatDefs) and the privacy mode (PrivacyDefs).

--ft DIR          also advertises the TightVNC file transfer (vendor TGHT, the
                  same capabilities and messages as a TightVNC 2.8 server,
                  libs/ft-server/FileTransferRequestHandler.cpp) and serves
                  DIR as the drive "C:" of a Windows server: "/" lists "C:",
                  "/C:/a" is DIR/a. Nothing outside DIR is ever read or
                  written. --ft-delay slows every data chunk down (to watch
                  the progress), --ft-fail makes any request whose path
                  contains the text fail with LAST_REQUEST_FAILED_REPLY.

In farsight mode the server answers LOCAL_ACTIVITY_ENABLE with the state
given by --activity (a list of "on@SECONDS" / "off@SECONDS" steps counted
from the request) and answers each INPUT_LOCK_REQUEST as --lock-reply says
(confirm, refuse or none), and each PRIVACY_REQUEST as --privacy-reply says
(confirm, or one of the refusals view-only, os, capture, failed). It never
locks or blanks anything: it is a fake.

In farsight mode every CHAT_MESSAGE of the viewer is logged with its kind and
text; after the first one the server sends the messages of --chat (a list of
"text@SECONDS" separated by "|", counted from that message) as messages of the
remote user.

Every message of the viewer is recorded; the JSON log (--log) lists the bytes
the viewer sent during the handshake and the code of each later message, so a
test can prove that a viewer sent no FarSight message to a TightVNC server.

Examples:
  python tools/fake-farsight-server.py --port 5921 --mode farsight --activity on@1 --duration 120
  python tools/fake-farsight-server.py --port 5922 --mode tightvnc --log build-logs/tight.json
  python tools/fake-farsight-server.py --port 5923 --ft %TEMP%\fsv-ft-sandbox\remote --ft-delay 0.05
"""
import argparse
import json
import os
import shutil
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
CHAT_MESSAGE_CLIENT = 0xFC000404
CHAT_MESSAGE_SERVER = 0xFC000403
CHAT_TEXT = 2
PRIVACY_REQUEST = 0xFC000405
PRIVACY_STATE = 0xFC000404
PRIVACY_REFUSALS = {'view-only': 1, 'os': 3, 'capture': 4, 'failed': 5}

# TightVNC file transfer (libs/ft-common/FTMessage.h): request, reply, name.
FT_CAPS = [
    (0xFC000100, 0xFC000101, b'FTCCSRST', b'FTSCSRLY'),  # compression support
    (0xFC000102, 0xFC000103, b'FTCFLRST', b'FTSFLRLY'),  # file list
    (0xFC000104, 0xFC000105, b'FTCM5RST', b'FTSM5RLY'),  # md5
    (0xFC000106, 0xFC000107, b'FTCFURST', b'FTSFURLY'),  # upload start
    (0xFC000108, 0xFC000109, b'FTCUDRST', b'FTSUDRLY'),  # upload data
    (0xFC00010A, 0xFC00010B, b'FTCUERST', b'FTSUERLY'),  # upload end
    (0xFC00010C, 0xFC00010D, b'FTCFDRST', b'FTSFDRLY'),  # download start
    (0xFC00010E, 0xFC00010F, b'FTCDDRST', b'FTSDDRLY'),  # download data
    (None, 0xFC000110, None, b'FTSDERLY'),               # download end
    (0xFC000111, 0xFC000112, b'FTCMDRST', b'FTSMDRLY'),  # mkdir
    (0xFC000113, 0xFC000114, b'FTCFRRST', b'FTSFTRLY'),  # remove
    (0xFC000115, 0xFC000116, b'FTCFMRST', b'FTSFMRLY'),  # rename
    (0xFC000117, 0xFC000118, b'FTCDSRST', b'FTSDSRLY'),  # dirsize
    (None, 0xFC000119, None, b'FTLRFRLY'),               # last request failed
]
FT_REQUESTS = {c[0] for c in FT_CAPS if c[0] is not None}
FT_FAILED = 0xFC000119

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


class FileTransfer:
    """The TightVNC file transfer requests, answered over a sandbox folder."""

    def __init__(self, root, delay, fail):
        self.root = os.path.abspath(root)
        self.delay = delay
        self.fail = fail
        self.upload = None
        self.download = None
        os.makedirs(self.root, exist_ok=True)

    @staticmethod
    def utf8(data):
        # As DataOutputStream::writeUTF8() of TightVNC: the size counts the
        # terminating NUL, which is sent too.
        raw = data.encode('utf-8') + b'\x00'
        return struct.pack('>I', len(raw)) + raw

    @staticmethod
    def read_utf8(sock):
        length = struct.unpack('>I', recv_exact(sock, 4))[0]
        if length > 65536:
            raise ValueError('file transfer string too long')
        return recv_exact(sock, length).decode('utf-8').rstrip('\x00')

    def local(self, path):
        """The sandbox path of a protocol path, or None outside of it."""
        parts = [p for p in path.split('/') if p]
        if not parts or parts[0].upper() != 'C:':
            return None
        rest = parts[1:]
        if any(p in ('.', '..') or '\\' in p or ':' in p for p in rest):
            return None
        target = os.path.abspath(os.path.join(self.root, *rest))
        if target != self.root and not target.startswith(self.root + os.sep):
            return None
        return target

    def failed(self, message):
        return struct.pack('>I', FT_FAILED) + self.utf8(message)

    def check(self, path):
        if self.fail and self.fail in path:
            raise OSError('Access denied (--ft-fail %s)' % self.fail)

    def listing(self, path):
        entries = []
        if path.strip('/') == '':
            entries.append((0, 0, 1, 'C:'))
        else:
            folder = self.local(path)
            if folder is None or not os.path.isdir(folder):
                raise OSError('Cannot list "%s"' % path)
            for name in sorted(os.listdir(folder)):
                full = os.path.join(folder, name)
                stat = os.stat(full)
                directory = os.path.isdir(full)
                entries.append((0 if directory else stat.st_size, int(stat.st_mtime * 1000),
                                1 if directory else 0, name))
        body = struct.pack('>I', len(entries))
        for size, mtime, flags, name in entries:
            body += struct.pack('>QQH', size, mtime, flags) + self.utf8(name)
        return struct.pack('>IBII', 0xFC000103, 0, len(body), len(body)) + body

    def handle(self, code, sock, send, entry):
        """Reads the body of request code and answers it."""
        try:
            self.answer(code, sock, send, entry)
        except OSError as error:
            entry['failed'] = str(error)
            send(self.failed(str(error)), 'FT LAST_REQUEST_FAILED %s' % error)

    def answer(self, code, sock, send, entry):
        if code == 0xFC000100:
            send(struct.pack('>IB', 0xFC000101, 0), 'FT COMPRESSION_SUPPORT 0')
        elif code == 0xFC000102:
            recv_exact(sock, 1)
            path = self.read_utf8(sock)
            entry['path'] = path
            self.check(path)
            send(self.listing(path), 'FT FILE_LIST %s' % path)
        elif code == 0xFC000104:
            path = self.read_utf8(sock)
            recv_exact(sock, 16)
            raise OSError('MD5 is not supported by the fake server (%s)' % path)
        elif code == 0xFC000106:
            path = self.read_utf8(sock)
            flags, offset = struct.unpack('>BQ', recv_exact(sock, 9))
            entry.update(path=path, flags=flags, offset=offset)
            self.check(path)
            target = self.local(path)
            if target is None:
                raise OSError('Cannot write "%s"' % path)
            self.upload = open(target, 'r+b' if offset and os.path.exists(target) else 'wb')
            if offset:
                self.upload.seek(offset)
            send(struct.pack('>I', 0xFC000107), 'FT UPLOAD_START %s' % path)
        elif code == 0xFC000108:
            level, csize, usize = struct.unpack('>BII', recv_exact(sock, 9))
            data = recv_exact(sock, csize)
            entry['size'] = usize
            if self.upload is None:
                raise OSError('No upload in progress')
            if level:
                raise OSError('Compressed uploads are not supported by the fake server')
            self.upload.write(data)
            if self.delay:
                time.sleep(self.delay)
            send(struct.pack('>I', 0xFC000109))
        elif code == 0xFC00010A:
            flags, mtime = struct.unpack('>HQ', recv_exact(sock, 10))
            if self.upload is not None:
                name = self.upload.name
                self.upload.close()
                self.upload = None
                if mtime:
                    os.utime(name, (mtime / 1000.0, mtime / 1000.0))
            send(struct.pack('>I', 0xFC00010B), 'FT UPLOAD_END')
        elif code == 0xFC00010C:
            path = self.read_utf8(sock)
            offset = struct.unpack('>Q', recv_exact(sock, 8))[0]
            entry.update(path=path, offset=offset)
            self.check(path)
            source = self.local(path)
            if source is None or not os.path.isfile(source):
                raise OSError('Cannot read "%s"' % path)
            self.download = open(source, 'rb')
            self.download.seek(offset)
            send(struct.pack('>I', 0xFC00010D), 'FT DOWNLOAD_START %s' % path)
        elif code == 0xFC00010E:
            level, size = struct.unpack('>BI', recv_exact(sock, 5))
            if self.download is None:
                raise OSError('No active download at the moment')
            data = self.download.read(size)
            if self.delay:
                time.sleep(self.delay)
            if data:
                send(struct.pack('>IBII', 0xFC00010F, 0, len(data), len(data)) + data)
            else:
                mtime = int(os.stat(self.download.name).st_mtime * 1000)
                self.download.close()
                self.download = None
                send(struct.pack('>IBQ', 0xFC000110, 0, mtime), 'FT DOWNLOAD_END')
        elif code == 0xFC000111:
            path = self.read_utf8(sock)
            entry['path'] = path
            self.check(path)
            target = self.local(path)
            if target is None:
                raise OSError('Cannot create "%s"' % path)
            os.mkdir(target)
            send(struct.pack('>I', 0xFC000112), 'FT MKDIR %s' % path)
        elif code == 0xFC000113:
            path = self.read_utf8(sock)
            entry['path'] = path
            self.check(path)
            target = self.local(path)
            if target is None or target == self.root:
                raise OSError('Cannot remove "%s"' % path)
            if os.path.isdir(target):
                os.rmdir(target)
            else:
                os.remove(target)
            send(struct.pack('>I', 0xFC000114), 'FT REMOVE %s' % path)
        elif code == 0xFC000115:
            old = self.read_utf8(sock)
            new = self.read_utf8(sock)
            entry.update(path=old, to=new)
            self.check(old)
            source, target = self.local(old), self.local(new)
            if source is None or target is None:
                raise OSError('Cannot rename "%s"' % old)
            os.rename(source, target)
            send(struct.pack('>I', 0xFC000116), 'FT RENAME %s' % old)
        elif code == 0xFC000117:
            path = self.read_utf8(sock)
            entry['path'] = path
            self.check(path)
            target = self.local(path)
            if target is None:
                raise OSError('Cannot size "%s"' % path)
            total = 0
            if os.path.isfile(target):
                total = os.path.getsize(target)
            else:
                for folder, _, files in os.walk(target):
                    total += sum(os.path.getsize(os.path.join(folder, f)) for f in files)
            send(struct.pack('>IQ', 0xFC000118, total), 'FT DIRSIZE %s %d' % (path, total))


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
        self.ft_root = args.ft

    def caps(self):
        server_caps = [cap(SERVER_CUT_TEXT_UTF8, b'TGHT', b'UTF8CUTS')]
        client_caps = [cap(CLIENT_CUT_TEXT_UTF8, b'TGHT', b'UTF8CUTC'),
                       cap(ENABLE_CUT_TEXT_UTF8, b'TGHT', b'UTF8CUTE')]
        if self.args.mode == 'farsight':
            server_caps += [cap(LOCAL_ACTIVITY_STATE, b'FSVC', b'FSVCLAST'),
                            cap(INPUT_LOCK_STATE, b'FSVC', b'FSVCILST'),
                            cap(CHAT_MESSAGE_SERVER, b'FSVC', b'FSVCCHTS'),
                            cap(PRIVACY_STATE, b'FSVC', b'FSVCPRST')]
            client_caps += [cap(LOCAL_ACTIVITY_ENABLE, b'FSVC', b'FSVCLAEN'),
                            cap(INPUT_LOCK_REQUEST, b'FSVC', b'FSVCILRQ'),
                            cap(CHAT_MESSAGE_CLIENT, b'FSVC', b'FSVCCHTC'),
                            cap(PRIVACY_REQUEST, b'FSVC', b'FSVCPRRQ')]
        if self.args.ft:
            server_caps += [cap(reply, b'TGHT', name) for _, reply, _, name in FT_CAPS]
            client_caps += [cap(request, b'TGHT', name) for request, _, name, _ in FT_CAPS
                            if request is not None]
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
        ft = FileTransfer(self.args.ft, self.args.ft_delay, self.args.ft_fail) if self.args.ft else None
        chat_started = False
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
            elif ft is not None and code in FT_REQUESTS:
                ft.handle(code, sock, send, entry)
                if code in (0xFC000108, 0xFC00010E):
                    entry = None
            elif code == ENABLE_CUT_TEXT_UTF8:
                pass
            elif code == CLIENT_CUT_TEXT_UTF8:
                length = struct.unpack('>I', recv_exact(sock, 4))[0]
                recv_exact(sock, length)
            elif code == LOCAL_ACTIVITY_ENABLE and self.args.mode == 'farsight':
                threading.Thread(target=self.play_activity, args=(send,), daemon=True).start()
            elif code == CHAT_MESSAGE_CLIENT and self.args.mode == 'farsight':
                kind = recv_exact(sock, 1)[0]
                length = struct.unpack('>I', recv_exact(sock, 4))[0]
                if length > 4096:
                    raise ValueError('chat message too long')
                entry['kind'] = kind
                entry['text'] = recv_exact(sock, length).decode('utf-8', 'replace')
                if not chat_started:
                    chat_started = True
                    threading.Thread(target=self.play_chat, args=(send,), daemon=True).start()
            elif code == PRIVACY_REQUEST and self.args.mode == 'farsight':
                on = recv_exact(sock, 1)[0] != 0
                entry['on'] = on
                if not on or self.args.privacy_reply == 'confirm':
                    send(struct.pack('>IBB', PRIVACY_STATE, 1 if on else 0, 0),
                         'PRIVACY_STATE %d' % (1 if on else 0))
                else:
                    reason = PRIVACY_REFUSALS[self.args.privacy_reply]
                    send(struct.pack('>IBB', PRIVACY_STATE, 0, reason), 'PRIVACY_STATE 0 reason %d' % reason)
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

    def play_chat(self, send):
        start = time.monotonic()
        steps = []
        for item in filter(None, self.args.chat.split('|')):
            text, _, at = item.rpartition('@')
            steps.append((float(at or 0), text))
        for at, text in sorted(steps):
            delay = start + at - time.monotonic()
            if delay > 0:
                time.sleep(delay)
            data = text.encode('utf-8')
            try:
                send(struct.pack('>IBI', CHAT_MESSAGE_SERVER, CHAT_TEXT, len(data)) + data,
                     'CHAT_MESSAGE %s' % text)
            except OSError:
                return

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
    parser.add_argument('--chat', default='', help='e.g. "Hi@1|Thanks, bye@5" (farsight mode)')
    parser.add_argument('--privacy-reply', choices=('confirm', 'view-only', 'os', 'capture', 'failed'),
                        default='confirm')
    parser.add_argument('--lock-reply', choices=('confirm', 'refuse', 'none'), default='confirm')
    parser.add_argument('--duration', type=float, default=120, help='seconds before the server exits')
    parser.add_argument('--log', default=None, help='JSON log of what the viewer sent')
    parser.add_argument('--ft', default=None, help='sandbox folder served as the drive C: (file transfer)')
    parser.add_argument('--ft-delay', type=float, default=0.0, help='seconds of delay per file transfer data chunk')
    parser.add_argument('--ft-fail', default='', help='requests whose path contains this text fail')
    args = parser.parse_args()
    # The log lines carry chat text: never let the console code page end a session.
    sys.stdout.reconfigure(encoding='utf-8', errors='replace')
    if args.port in (5800, 5900):
        sys.exit('ports 5800 and 5900 belong to the TightVNC server')
    if args.ft and os.path.abspath(args.ft) in (os.path.abspath(os.sep), os.path.expanduser('~')):
        sys.exit('--ft must be a sandbox folder, not a drive root or the home folder')
    Server(args).serve()


if __name__ == '__main__':
    main()
