// Copyright (C) 2026 FarSightVNC contributors.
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
// Added for FarSightVNC on 2026-12-30: the viewer side of the chat and of
// the privacy mode (viewer-core/ChatCapability, PrivacyCapability) against a
// fake RFB server in memory, with no socket and no window. A real
// RemoteViewerCore runs its protocol thread against two in-memory pipes; the
// test thread plays the server. The harness is a copy of the one of
// tests/input-control/ViewerSessionTest.cpp, so that each test program
// stays self-contained.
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
#include "viewer-core/ChatCapability.h"
#include "viewer-core/InputControlCapability.h"
#include "viewer-core/PrivacyCapability.h"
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

// What the fake server advertises.
enum Advertise {
  ADV_TIGHTVNC,      // a stock TightVNC server: its own UTF-8 clipboard caps only
  ADV_FARSIGHT,      // the chat and the privacy mode of the FarSight server
  ADV_NO_SERVER_MSG, // the chat client message without the server message
  ADV_WRONG_VENDOR   // the right codes and names under the TightVNC vendor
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

// A chat message on the wire: code, kind, length, text.
std::string chatMessage(UINT32 messageCode, unsigned char kind, const std::string &utf8)
{
  std::string out = code(messageCode);
  out += static_cast<char>(kind);
  put32(&out, static_cast<UINT32>(utf8.size()));
  out += utf8;
  return out;
}

class Session : public CoreEventsAdapter, public ChatListener, public PrivacyListener
{
public:
  // current: the viewer of this version (input control, chat and privacy
  // mode); false is the viewer of v1.13 (input control only).
  Session(Advertise advertise, bool current)
  : m_input(&m_toViewer),
    m_output(&m_toServer),
    m_inGate(&m_input),
    m_outGate(&m_output),
    m_current(current),
    m_connected(false),
    m_serverOk(false),
    m_chatEvents(0),
    m_privacyEvents(0),
    m_privacyOn(false),
    m_privacyReason(0xFF)
  {
    m_inputControl.addCapabilities(&m_core);
    if (m_current) {
      m_chat.addCapabilities(&m_core);
      m_chat.setListener(this);
      m_privacy.addCapabilities(&m_core);
      m_privacy.setListener(this);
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
    m_chat.setListener(0);
    m_privacy.setListener(0);
    m_core.stop();
    m_toViewer.close();
    m_toServer.close();
    m_core.waitTermination();
  }

  bool ready() const { return m_serverOk && m_connected; }
  ChatCapability &chat() { return m_chat; }
  PrivacyCapability &privacy() { return m_privacy; }
  const std::string &handshakeBytes() const { return m_handshake; }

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

  void sendToViewer(const std::string &bytes) { m_toViewer.push(bytes.data(), bytes.size()); }

  bool waitChat(int count, int timeoutMs)
  {
    std::unique_lock<std::mutex> lock(m_mutex);
    return m_cv.wait_for(lock, std::chrono::milliseconds(timeoutMs),
                         [&] { return m_chatEvents >= count; });
  }
  int chatEvents() { std::lock_guard<std::mutex> lock(m_mutex); return m_chatEvents; }
  std::wstring lastChat() { std::lock_guard<std::mutex> lock(m_mutex); return m_lastChat; }
  bool waitPrivacy(int count, int timeoutMs)
  {
    std::unique_lock<std::mutex> lock(m_mutex);
    return m_cv.wait_for(lock, std::chrono::milliseconds(timeoutMs),
                         [&] { return m_privacyEvents >= count; });
  }
  bool privacyOn() { std::lock_guard<std::mutex> lock(m_mutex); return m_privacyOn; }
  unsigned char privacyReason() { std::lock_guard<std::mutex> lock(m_mutex); return m_privacyReason; }

  // CoreEventsAdapter: the same wiring as ViewerWindow::onConnected.
  virtual void onConnected(RfbOutputGate *output)
  {
    std::vector<UINT32> clientCodes;
    m_core.getEnabledClientMsgCapabilities(&clientCodes);
    std::vector<UINT32> serverCodes;
    m_core.getEnabledServerMsgCapabilities(&serverCodes);
    m_inputControl.setOutput(output);
    m_inputControl.updateSupport(&clientCodes, &serverCodes);
    if (m_current) {
      m_chat.setOutput(output);
      m_chat.updateSupport(&clientCodes, &serverCodes);
      m_privacy.setOutput(output);
      m_privacy.updateSupport(&clientCodes, &serverCodes);
    }
    std::lock_guard<std::mutex> lock(m_mutex);
    m_connected = true;
    m_cv.notify_all();
  }

  // ChatListener.
  virtual void onChatMessage(const std::wstring &text)
  {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_lastChat = text;
    m_chatEvents++;
    m_cv.notify_all();
  }

  // PrivacyListener.
  virtual void onPrivacyChanged(bool on, unsigned char reason)
  {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_privacyOn = on;
    m_privacyReason = reason;
    m_privacyEvents++;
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
      putCap(&clientCaps, ClientMsgDefs::CHAT_MESSAGE, vendor, ChatDefs::CHAT_MESSAGE_CLIENT_SIG);
      putCap(&clientCaps, ClientMsgDefs::PRIVACY_REQUEST, vendor, PrivacyDefs::PRIVACY_REQUEST_SIG);
      clientCount += 2;
      if (advertise != ADV_NO_SERVER_MSG) {
        putCap(&serverCaps, ServerMsgDefs::CHAT_MESSAGE, vendor, ChatDefs::CHAT_MESSAGE_SERVER_SIG);
        putCap(&serverCaps, ServerMsgDefs::PRIVACY_STATE, vendor, PrivacyDefs::PRIVACY_STATE_SIG);
        serverCount += 2;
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
  InputControlCapability m_inputControl;
  ChatCapability m_chat;
  PrivacyCapability m_privacy;
  RemoteViewerCore m_core;
  bool m_current;
  std::string m_handshake;

  std::mutex m_mutex;
  std::condition_variable m_cv;
  bool m_connected;
  bool m_serverOk;
  int m_chatEvents;
  std::wstring m_lastChat;
  int m_privacyEvents;
  bool m_privacyOn;
  unsigned char m_privacyReason;
};

void testTightVncServer()
{
  std::string before;
  {
    Session old(ADV_TIGHTVNC, false);
    g_check(old.ready(), "TightVNC server: the v1.13 viewer connects");
    before = old.handshakeBytes();
  }
  Session session(ADV_TIGHTVNC, true);
  g_check(session.ready(), "TightVNC server: connects");
  g_check(session.handshakeBytes() == before,
          "TightVNC server: the handshake is byte for byte the one of v1.13");
  g_check(!session.chat().isSupported(), "TightVNC server: no chat");
  g_check(!session.privacy().isSupported(), "TightVNC server: no privacy mode");
  session.privacy().requestPrivacy(true);
  session.chat().openChat();
  g_check(session.chat().sendText(L"hello").empty(), "TightVNC server: a message is not sent");
  std::string written = session.drain(QUIET_MS);
  g_check(!has(written, code(ClientMsgDefs::CHAT_MESSAGE)), "TightVNC server: no chat message");
  g_check(!has(written, code(ClientMsgDefs::PRIVACY_REQUEST)), "TightVNC server: no privacy request");
  g_check(!has(written, std::string("\xFC\x00\x04", 3)),
          "TightVNC server: no FarSight 0xFC0004xx message at all");
}

void testFarSightServer()
{
  Session session(ADV_FARSIGHT, true);
  g_check(session.ready(), "FarSight server: connects");
  g_check(session.chat().isSupported(), "FarSight server: chat supported");
  std::string written = session.drain(QUIET_MS);
  g_check(has(written, chatMessage(ClientMsgDefs::CHAT_MESSAGE, ChatDefs::CHAT_ENABLE, "")),
          "the viewer enables the chat at once");
  g_check(!has(written, chatMessage(ClientMsgDefs::CHAT_MESSAGE, ChatDefs::CHAT_OPEN, "")),
          "the chat window is not opened by itself");

  session.chat().openChat();
  g_check(session.drain(QUIET_MS) ==
          chatMessage(ClientMsgDefs::CHAT_MESSAGE, ChatDefs::CHAT_OPEN, ""),
          "openChat() sends CHAT_OPEN with no text");
  std::wstring sent = session.chat().sendText(L"  Ol\x00E1\r\nmundo \x001B ");
  g_check(sent == L"Ol\x00E1\nmundo", "sendText() returns the cleaned text");
  g_check(session.drain(QUIET_MS) ==
          chatMessage(ClientMsgDefs::CHAT_MESSAGE, ChatDefs::CHAT_TEXT, "Ol\xC3\xA1\nmundo"),
          "CHAT_TEXT carries the cleaned UTF-8");
  g_check(session.chat().sendText(L" \t ").empty() && session.drain(QUIET_MS).empty(),
          "a blank message is not sent");
  std::wstring big(3000, L'\x20AC');
  sent = session.chat().sendText(big);
  std::string bigWire = session.drain(QUIET_MS);
  g_check(sent.size() == 1365 && bigWire.size() == 9 + 4095,
          "a long message is cut to the protocol limit on a code point boundary");

  session.sendToViewer(chatMessage(ServerMsgDefs::CHAT_MESSAGE, ChatDefs::CHAT_TEXT,
                                   "Oi \xE2\x80\xAE<i>t\xC3\xA9" "cnico</i>"));
  g_check(session.waitChat(1, WAIT_MS) && session.lastChat() == L"Oi <i>t\x00E9" L"cnico</i>",
          "a message of the user arrives cleaned, markup kept as text");
  session.sendToViewer(chatMessage(ServerMsgDefs::CHAT_MESSAGE, ChatDefs::CHAT_TEXT, "\xC0\xAF"));
  session.sendToViewer(chatMessage(ServerMsgDefs::CHAT_MESSAGE, 9, "unknown kind"));
  session.sendToViewer(chatMessage(ServerMsgDefs::CHAT_MESSAGE, ChatDefs::CHAT_TEXT, "\r\n"));
  session.sendToViewer(chatMessage(ServerMsgDefs::CHAT_MESSAGE, ChatDefs::CHAT_TEXT, "next"));
  g_check(session.waitChat(2, WAIT_MS) && session.lastChat() == L"next",
          "invalid, unknown and blank messages are dropped and the stream stays in step");
  g_check(session.chatEvents() == 2, "only the valid messages reach the panel");

  // Privacy mode.
  g_check(session.privacy().isSupported(), "FarSight server: privacy mode supported");
  g_check(!has(written, code(ClientMsgDefs::PRIVACY_REQUEST)), "no privacy request by itself");
  session.privacy().requestPrivacy(true);
  g_check(session.drain(QUIET_MS) == code(ClientMsgDefs::PRIVACY_REQUEST) + std::string("\x01", 1),
          "the privacy request is the code and UINT8 1");
  std::string state = code(ServerMsgDefs::PRIVACY_STATE);
  session.sendToViewer(state + std::string("\x01\x00", 2));
  g_check(session.waitPrivacy(1, WAIT_MS) && session.privacyOn() &&
          session.privacyReason() == PrivacyDefs::PRIVACY_ANSWER, "the server confirms privacy mode");
  session.privacy().requestPrivacy(false);
  g_check(session.drain(QUIET_MS) == code(ClientMsgDefs::PRIVACY_REQUEST) + std::string("\x00", 1),
          "the end request is the code and UINT8 0");
  session.sendToViewer(state + std::string("\x00\x03", 2));
  g_check(session.waitPrivacy(2, WAIT_MS) && !session.privacyOn() &&
          session.privacyReason() == PrivacyDefs::PRIVACY_UNSUPPORTED_OS,
          "a refusal arrives with its reason");
  session.sendToViewer(state + std::string("\x00\x63", 2));
  session.sendToViewer(chatMessage(ServerMsgDefs::CHAT_MESSAGE, ChatDefs::CHAT_TEXT, "after"));
  g_check(session.waitPrivacy(3, WAIT_MS) && session.privacyReason() == 0x63 &&
          session.waitChat(3, WAIT_MS) && session.lastChat() == L"after",
          "an unknown reason arrives as is and the stream stays in step");
}

void testPartialServers()
{
  {
    Session session(ADV_NO_SERVER_MSG, true);
    g_check(session.ready(), "no server message: connects");
    g_check(!session.chat().isSupported(), "no server message: no chat");
    session.chat().openChat();
    session.chat().sendText(L"x");
    g_check(!has(session.drain(QUIET_MS), code(ClientMsgDefs::CHAT_MESSAGE)),
            "no server message: nothing sent");
  }
  {
    Session session(ADV_WRONG_VENDOR, true);
    g_check(session.ready(), "wrong vendor: connects");
    g_check(!session.chat().isSupported(), "wrong vendor: no chat");
    g_check(!session.privacy().isSupported(), "wrong vendor: no privacy mode");
    session.privacy().requestPrivacy(true);
    g_check(!has(session.drain(QUIET_MS), code(ClientMsgDefs::PRIVACY_REQUEST)),
            "wrong vendor: no privacy request");
    session.chat().openChat();
    session.chat().sendText(L"x");
    g_check(!has(session.drain(QUIET_MS), code(ClientMsgDefs::CHAT_MESSAGE)),
            "wrong vendor: nothing sent");
  }
}

}

void testViewerAssist(void (*check)(bool, const char *))
{
  g_check = check;
  testTightVncServer();
  testFarSightServer();
  testPartialServers();
}
