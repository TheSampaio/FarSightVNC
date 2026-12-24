// Copyright (C) 2026 FarSightVNC contributors. GPL-2.0-or-later.
//
// This file is part of FarSightVNC, a modified version of TightVNC.
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License along
// with this program; if not, write to the Free Software Foundation, Inc.,
// 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
//
// Added for FarSightVNC on 2026-12-24: the viewer side of the input control
// (viewer-core/InputControlCapability) against a fake RFB server, with no
// socket and no window. A real RemoteViewerCore runs its protocol thread
// against two in-memory pipes; the test thread plays the server: it speaks
// the TightVNC handshake with the capability list of the scenario, records
// every byte the viewer writes, and sends the server messages.
//
// The harness is a cut-down copy of the one of
// tests/viewer-clipboard-files/ClipboardFilesSessionTest.cpp (pipes,
// handshake), so that each test program stays self-contained.
//

#include <string.h>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "rfb/AuthDefs.h"
#include "rfb/MsgDefs.h"
#include "rfb/VendorDefs.h"
#include "viewer-core/AuthHandler.h"
#include "viewer-core/CoreEventsAdapter.h"
#include "viewer-core/InputControlCapability.h"
#include "viewer-core/RemoteViewerCore.h"

#include "io/InputStream.h"
#include "io/OutputStream.h"
#include "network/RfbInputGate.h"
#include "network/RfbOutputGate.h"
#include "util/Exception.h"

namespace {

void (*g_check)(bool, const char *) = 0;

const int WAIT_MS = 5000;   // a step that must happen
const int QUIET_MS = 300;   // a step that must NOT happen

class Pipe
{
public:
  Pipe() : m_closed(false) {}

  void push(const void *data, size_t length)
  {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_data.append(static_cast<const char *>(data), length);
    m_cv.notify_all();
  }

  size_t pop(void *buffer, size_t length, int timeoutMs, bool *ended)
  {
    std::unique_lock<std::mutex> lock(m_mutex);
    auto ready = [this] { return !m_data.empty() || m_closed; };
    if (timeoutMs < 0) {
      m_cv.wait(lock, ready);
    } else {
      m_cv.wait_for(lock, std::chrono::milliseconds(timeoutMs), ready);
    }
    *ended = m_data.empty() && m_closed;
    size_t count = length < m_data.size() ? length : m_data.size();
    memcpy(buffer, m_data.data(), count);
    m_data.erase(0, count);
    return count;
  }

  size_t pending()
  {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_data.size();
  }

  void close()
  {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_closed = true;
    m_cv.notify_all();
  }

private:
  std::mutex m_mutex;
  std::condition_variable m_cv;
  std::string m_data;
  bool m_closed;
};

class PipeInput : public InputStream
{
public:
  PipeInput(Pipe *pipe) : m_pipe(pipe) {}
  virtual size_t read(void *buffer, size_t length)
  {
    bool ended = false;
    size_t count = m_pipe->pop(buffer, length, -1, &ended);
    if (ended) {
      throw Exception(_T("pipe closed"));
    }
    return count;
  }
  virtual size_t available() { return m_pipe->pending(); }

private:
  Pipe *m_pipe;
};

class PipeOutput : public OutputStream
{
public:
  PipeOutput(Pipe *pipe) : m_pipe(pipe) {}
  virtual size_t write(const void *buffer, size_t length)
  {
    m_pipe->push(buffer, length);
    return length;
  }

private:
  Pipe *m_pipe;
};

class NoAuth : public AuthHandler
{
public:
  NoAuth() : AuthHandler(AuthDefs::NONE) {}
  virtual void authenticate(DataInputStream *, DataOutputStream *) {}
  virtual void addAuthCapability(CapabilitiesManager *manager)
  {
    manager->addAuthCapability(this, AuthDefs::NONE, VendorDefs::STANDARD,
                               AuthDefs::SIG_NONE);
  }
};

enum Advertise {
  ADV_TIGHTVNC,       // a stock TightVNC server: its own UTF-8 clipboard caps only
  ADV_FARSIGHT,       // both input control capabilities
  ADV_ACTIVITY_ONLY,  // only the local activity capability
  ADV_NO_STATE,       // the client messages without the server messages
  ADV_WRONG_VENDOR    // the right codes and names under the TightVNC vendor
};

void put16(std::string *out, unsigned value)
{
  *out += static_cast<char>((value >> 8) & 0xff);
  *out += static_cast<char>(value & 0xff);
}

void put32(std::string *out, UINT32 value)
{
  for (int shift = 24; shift >= 0; shift -= 8) {
    *out += static_cast<char>((value >> shift) & 0xff);
  }
}

void putCap(std::string *out, UINT32 code, const char *vendor, const char *name)
{
  put32(out, code);
  out->append(vendor, 4);
  out->append(name, 8);
}

class Session : public CoreEventsAdapter, public InputControlListener
{
public:
  // withCapability: the viewer registers InputControlCapability (every
  // FarSightVNC viewer does); false is the viewer before this version.
  Session(Advertise advertise, bool withCapability)
  : m_input(&m_toViewer),
    m_output(&m_toServer),
    m_inGate(&m_input),
    m_outGate(&m_output),
    m_withCapability(withCapability),
    m_connected(false),
    m_serverOk(false),
    m_activityEvents(0),
    m_blocked(false),
    m_lockEvents(0),
    m_locked(false),
    m_lockReason(0xff)
  {
    if (m_withCapability) {
      m_capability.addCapabilities(&m_core);
      m_capability.setListener(this);
    }
    m_noAuth.addAuthCapability(&m_core);
    m_core.start(&m_inGate, &m_outGate, this, true);
    m_serverOk = serveHandshake(advertise);
    if (m_serverOk) {
      std::unique_lock<std::mutex> lock(m_mutex);
      m_cv.wait_for(lock, std::chrono::milliseconds(WAIT_MS), [this] { return m_connected; });
    }
  }

  ~Session()
  {
    m_capability.setListener(0);
    m_core.stop();
    m_toViewer.close();
    m_toServer.close();
    m_core.waitTermination();
  }

  bool ready() const { return m_serverOk && m_connected; }
  InputControlCapability &capability() { return m_capability; }
  const std::string &handshakeBytes() const { return m_handshake; }

  // Everything the viewer wrote after the handshake, collected for timeoutMs.
  std::string drain(int timeoutMs)
  {
    std::string all;
    for (;;) {
      char buffer[512];
      bool ended = false;
      size_t got = m_toServer.pop(buffer, sizeof(buffer), timeoutMs, &ended);
      if (got == 0) {
        return all;
      }
      all.append(buffer, got);
    }
  }

  void sendActivity(bool blocked)
  {
    std::string message;
    put32(&message, ServerMsgDefs::LOCAL_ACTIVITY_STATE);
    message += static_cast<char>(blocked ? 1 : 0);
    m_toViewer.push(message.data(), message.size());
  }

  void sendLock(bool locked, unsigned char reason)
  {
    std::string message;
    put32(&message, ServerMsgDefs::INPUT_LOCK_STATE);
    message += static_cast<char>(locked ? 1 : 0);
    message += static_cast<char>(reason);
    m_toViewer.push(message.data(), message.size());
  }

  bool waitActivity(int count, int timeoutMs)
  {
    std::unique_lock<std::mutex> lock(m_mutex);
    return m_cv.wait_for(lock, std::chrono::milliseconds(timeoutMs),
                         [&] { return m_activityEvents >= count; });
  }
  bool waitLock(int count, int timeoutMs)
  {
    std::unique_lock<std::mutex> lock(m_mutex);
    return m_cv.wait_for(lock, std::chrono::milliseconds(timeoutMs),
                         [&] { return m_lockEvents >= count; });
  }
  bool blocked() { std::lock_guard<std::mutex> lock(m_mutex); return m_blocked; }
  bool locked() { std::lock_guard<std::mutex> lock(m_mutex); return m_locked; }
  unsigned char lockReason() { std::lock_guard<std::mutex> lock(m_mutex); return m_lockReason; }

  // CoreEventsAdapter: the same wiring as ViewerWindow::onConnected.
  virtual void onConnected(RfbOutputGate *output)
  {
    if (m_withCapability) {
      m_capability.setOutput(output);
      std::vector<UINT32> clientCodes;
      m_core.getEnabledClientMsgCapabilities(&clientCodes);
      std::vector<UINT32> serverCodes;
      m_core.getEnabledServerMsgCapabilities(&serverCodes);
      m_capability.updateSupport(&clientCodes, &serverCodes);
    }
    std::lock_guard<std::mutex> lock(m_mutex);
    m_connected = true;
    m_cv.notify_all();
  }

  // InputControlListener.
  virtual void onLocalActivityChanged(bool blocked)
  {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_blocked = blocked;
    m_activityEvents++;
    m_cv.notify_all();
  }
  virtual void onInputLockChanged(bool locked, unsigned char reason)
  {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_locked = locked;
    m_lockReason = reason;
    m_lockEvents++;
    m_cv.notify_all();
  }

private:
  bool readExact(size_t length, std::string *out, int timeoutMs)
  {
    out->clear();
    while (out->size() < length) {
      char buffer[256];
      size_t want = length - out->size();
      bool ended = false;
      size_t got = m_toServer.pop(buffer, want < sizeof(buffer) ? want : sizeof(buffer),
                                  timeoutMs, &ended);
      if (got == 0) {
        return false;
      }
      out->append(buffer, got);
    }
    m_handshake += *out;
    return true;
  }

  // The handshake of a TightVNC server (security type Tight, no tunnelling,
  // no authentication) with the capability list of the scenario.
  bool serveHandshake(Advertise advertise)
  {
    std::string message, got;
    message = "RFB 003.008\n";
    m_toViewer.push(message.data(), message.size());
    if (!readExact(12, &got, WAIT_MS)) return false;

    message.clear();
    message += static_cast<char>(1);
    message += static_cast<char>(SecurityDefs::TIGHT);
    m_toViewer.push(message.data(), message.size());
    if (!readExact(1, &got, WAIT_MS)) return false;

    message.clear();
    put32(&message, 0);
    put32(&message, 1);
    putCap(&message, AuthDefs::NONE, VendorDefs::STANDARD, AuthDefs::SIG_NONE);
    m_toViewer.push(message.data(), message.size());
    if (!readExact(4, &got, WAIT_MS)) return false;

    message.clear();
    put32(&message, 0);
    m_toViewer.push(message.data(), message.size());
    if (!readExact(1, &got, WAIT_MS)) return false;

    message.clear();
    put16(&message, 16);
    put16(&message, 16);
    message += static_cast<char>(32);
    message += static_cast<char>(24);
    message += static_cast<char>(0);
    message += static_cast<char>(1);
    put16(&message, 255);
    put16(&message, 255);
    put16(&message, 255);
    message += static_cast<char>(16);
    message += static_cast<char>(8);
    message += static_cast<char>(0);
    message.append(3, '\0');
    put32(&message, 4);
    message += "fake";

    std::string serverCaps, clientCaps;
    unsigned serverCount = 0, clientCount = 0;
    // What a TightVNC 2.8 server always advertises in this list.
    putCap(&serverCaps, ServerMsgDefs::SERVER_CUT_TEXT_UTF8, VendorDefs::TIGHTVNC,
           Utf8CutTextDefs::SERVER_CUT_TEXT_UTF8_SIG);
    serverCount++;
    putCap(&clientCaps, ClientMsgDefs::CLIENT_CUT_TEXT_UTF8, VendorDefs::TIGHTVNC,
           Utf8CutTextDefs::CLIENT_CUT_TEXT_UTF8_SIG);
    putCap(&clientCaps, ClientMsgDefs::ENABLE_CUT_TEXT_UTF8, VendorDefs::TIGHTVNC,
           Utf8CutTextDefs::ENABLE_CUT_TEXT_UTF8_SIG);
    clientCount += 2;
    if (advertise != ADV_TIGHTVNC) {
      const char *vendor = advertise == ADV_WRONG_VENDOR ? VendorDefs::TIGHTVNC
                                                         : VendorDefs::FARSIGHT;
      putCap(&clientCaps, ClientMsgDefs::LOCAL_ACTIVITY_ENABLE, vendor,
             InputControlDefs::LOCAL_ACTIVITY_ENABLE_SIG);
      clientCount++;
      if (advertise != ADV_NO_STATE) {
        putCap(&serverCaps, ServerMsgDefs::LOCAL_ACTIVITY_STATE, vendor,
               InputControlDefs::LOCAL_ACTIVITY_STATE_SIG);
        serverCount++;
      }
      if (advertise != ADV_ACTIVITY_ONLY) {
        putCap(&clientCaps, ClientMsgDefs::INPUT_LOCK_REQUEST, vendor,
               InputControlDefs::INPUT_LOCK_REQUEST_SIG);
        clientCount++;
        if (advertise != ADV_NO_STATE) {
          putCap(&serverCaps, ServerMsgDefs::INPUT_LOCK_STATE, vendor,
                 InputControlDefs::INPUT_LOCK_STATE_SIG);
          serverCount++;
        }
      }
    }
    put16(&message, serverCount);
    put16(&message, clientCount);
    put16(&message, 0);
    put16(&message, 0);
    message += serverCaps;
    message += clientCaps;
    m_toViewer.push(message.data(), message.size());
    return true;
  }

  Pipe m_toViewer;
  Pipe m_toServer;
  PipeInput m_input;
  PipeOutput m_output;
  RfbInputGate m_inGate;
  RfbOutputGate m_outGate;
  NoAuth m_noAuth;
  InputControlCapability m_capability;
  RemoteViewerCore m_core;
  bool m_withCapability;
  std::string m_handshake;

  std::mutex m_mutex;
  std::condition_variable m_cv;
  bool m_connected;
  bool m_serverOk;
  int m_activityEvents;
  bool m_blocked;
  int m_lockEvents;
  bool m_locked;
  unsigned char m_lockReason;
};

std::string code(UINT32 value)
{
  std::string out;
  put32(&out, value);
  return out;
}

bool has(const std::string &bytes, const std::string &needle)
{
  return bytes.find(needle) != std::string::npos;
}

// Any FarSight input control message in what the viewer wrote.
bool hasInputControl(const std::string &bytes)
{
  return has(bytes, code(ClientMsgDefs::LOCAL_ACTIVITY_ENABLE)) ||
         has(bytes, code(ClientMsgDefs::INPUT_LOCK_REQUEST));
}

void testTightVncServer()
{
  // The same server with the viewer of the previous version and with this
  // one: the handshake bytes are identical and nothing of the extension is
  // sent, also when the user clicks the (hidden) button.
  std::string before;
  {
    Session old(ADV_TIGHTVNC, false);
    g_check(old.ready(), "TightVNC server: the old viewer connects");
    before = old.handshakeBytes();
  }
  Session session(ADV_TIGHTVNC, true);
  g_check(session.ready(), "TightVNC server: connects");
  g_check(session.handshakeBytes() == before, "TightVNC server: the handshake is byte for byte the same");
  g_check(!session.capability().isLocalActivitySupported() &&
          !session.capability().isInputLockSupported(), "TightVNC server: nothing supported");
  session.capability().requestInputLock(true);
  std::string written = session.drain(QUIET_MS);
  g_check(!hasInputControl(written), "TightVNC server: no input control message is ever sent");
  g_check(!has(written, std::string("\xFC\x00\x04", 3)),
          "TightVNC server: no FarSight 0xFC0004xx message at all");
}

void testFarSightServer()
{
  Session session(ADV_FARSIGHT, true);
  g_check(session.ready(), "FarSight server: connects");
  g_check(session.capability().isLocalActivitySupported() &&
          session.capability().isInputLockSupported(), "FarSight server: both supported");
  std::string written = session.drain(QUIET_MS);
  g_check(has(written, code(ClientMsgDefs::LOCAL_ACTIVITY_ENABLE)),
          "FarSight server: the viewer asks for the local activity reports at once");
  g_check(!has(written, code(ClientMsgDefs::INPUT_LOCK_REQUEST)),
          "FarSight server: no lock is asked for by itself");

  session.sendActivity(true);
  g_check(session.waitActivity(1, WAIT_MS) && session.blocked(), "the local user is active: notice on");
  session.sendActivity(false);
  g_check(session.waitActivity(2, WAIT_MS) && !session.blocked(), "the local user stopped: notice off");

  session.capability().requestInputLock(true);
  written = session.drain(QUIET_MS);
  std::string lockOn = code(ClientMsgDefs::INPUT_LOCK_REQUEST) + std::string("\x01", 1);
  g_check(written == lockOn, "the lock request is the code and UINT8 1");
  g_check(!session.locked(), "the button state waits for the server");
  session.sendLock(true, InputControlDefs::LOCK_ANSWER);
  g_check(session.waitLock(1, WAIT_MS) && session.locked() &&
          session.lockReason() == InputControlDefs::LOCK_ANSWER, "the server confirms the lock");
  session.capability().requestInputLock(false);
  written = session.drain(QUIET_MS);
  g_check(written == code(ClientMsgDefs::INPUT_LOCK_REQUEST) + std::string("\x00", 1),
          "the release request is the code and UINT8 0");
  session.sendLock(false, InputControlDefs::LOCK_EXPIRED);
  g_check(session.waitLock(2, WAIT_MS) && !session.locked() &&
          session.lockReason() == InputControlDefs::LOCK_EXPIRED, "a release by the server arrives");
  // The stream stays in step after both messages: one more of each.
  session.sendActivity(true);
  session.sendLock(true, InputControlDefs::LOCK_ANSWER);
  g_check(session.waitActivity(3, WAIT_MS) && session.waitLock(3, WAIT_MS),
          "the messages are read in full");
}

void testPartialServers()
{
  {
    Session session(ADV_ACTIVITY_ONLY, true);
    g_check(session.ready(), "activity only: connects");
    g_check(session.capability().isLocalActivitySupported() &&
            !session.capability().isInputLockSupported(), "activity only: no lock");
    session.capability().requestInputLock(true);
    std::string written = session.drain(QUIET_MS);
    g_check(has(written, code(ClientMsgDefs::LOCAL_ACTIVITY_ENABLE)) &&
            !has(written, code(ClientMsgDefs::INPUT_LOCK_REQUEST)), "activity only: no lock request");
  }
  {
    Session session(ADV_NO_STATE, true);
    g_check(session.ready(), "no server messages: connects");
    g_check(!session.capability().isLocalActivitySupported() &&
            !session.capability().isInputLockSupported(), "no server messages: nothing supported");
    session.capability().requestInputLock(true);
    g_check(!hasInputControl(session.drain(QUIET_MS)), "no server messages: nothing sent");
  }
  {
    Session session(ADV_WRONG_VENDOR, true);
    g_check(session.ready(), "wrong vendor: connects");
    g_check(!session.capability().isLocalActivitySupported() &&
            !session.capability().isInputLockSupported(), "wrong vendor: nothing supported");
    session.capability().requestInputLock(true);
    g_check(!hasInputControl(session.drain(QUIET_MS)), "wrong vendor: nothing sent");
  }
}

}

void testViewerSession(void (*check)(bool, const char *))
{
  g_check = check;
  testTightVncServer();
  testFarSightServer();
  testPartialServers();
}
