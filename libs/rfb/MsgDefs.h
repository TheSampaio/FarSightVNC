// Copyright (C) 2009,2010,2011,2012 GlavSoft LLC.
// All rights reserved.
//
//-------------------------------------------------------------------------
// This file is part of the TightVNC software.  Please visit our Web site:
//
//                       http://www.tightvnc.com/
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
//-------------------------------------------------------------------------
//

#ifndef __RFB_MSG_DEFS_H_INCLUDED__
#define __RFB_MSG_DEFS_H_INCLUDED__

#include "util/inttypes.h"

class ClientMsgDefs
{
public:
  static const UINT32 SET_PIXEL_FORMAT = 0;
  static const UINT32 FIX_COLOR_MAP_ENTRIES = 1;
  static const UINT32 SET_ENCODINGS = 2;
  static const UINT32 FB_UPDATE_REQUEST = 3;
  static const UINT32 KEYBOARD_EVENT = 4;
  static const UINT32 POINTER_EVENT = 5;
  static const UINT32 CLIENT_CUT_TEXT = 6;
  static const UINT32 CLIENT_CUT_TEXT_UTF8 = 0xFC000200;
  static const UINT32 ENABLE_CUT_TEXT_UTF8 = 0xFC000201;
  static const UINT32 ECHO_REQUEST = 0xFC000300;
  // Modified for FarSightVNC on 2026-11-16: clipboard file paste, see
  // ClipboardFilesDefs below for the wire format.
  static const UINT32 CLIPBOARD_FILES_BEGIN = 0xFC000400;
  static const UINT32 CLIPBOARD_FILES_SET = 0xFC000401;
  // Modified for FarSightVNC on 2026-12-24: input control, see
  // InputControlDefs below for the wire format.
  static const UINT32 LOCAL_ACTIVITY_ENABLE = 0xFC000402;
  static const UINT32 INPUT_LOCK_REQUEST = 0xFC000403;
  // Modified for FarSightVNC on 2026-12-30: chat, see ChatDefs below for the
  // wire format.
  static const UINT32 CHAT_MESSAGE = 0xFC000404;
  // Modified for FarSightVNC on 2026-12-30: privacy mode, see PrivacyDefs
  // below for the wire format.
  static const UINT32 PRIVACY_REQUEST = 0xFC000405;
};

class ServerMsgDefs
{
public:
  static const UINT32 FB_UPDATE = 0;
  static const UINT32 SET_COLOR_MAP_ENTRIES = 1;
  static const UINT32 BELL = 2;
  static const UINT32 SERVER_CUT_TEXT = 3;
  static const UINT32 SERVER_CUT_TEXT_UTF8 = 0xFC000200;
  static const UINT32 ECHO_RESPONSE = 0xFC000300;
  // Modified for FarSightVNC on 2026-11-16: clipboard file paste.
  static const UINT32 CLIPBOARD_FILES_REPLY = 0xFC000400;
  // Modified for FarSightVNC on 2026-12-24: input control.
  static const UINT32 LOCAL_ACTIVITY_STATE = 0xFC000401;
  static const UINT32 INPUT_LOCK_STATE = 0xFC000402;
  // Modified for FarSightVNC on 2026-12-30: chat.
  static const UINT32 CHAT_MESSAGE = 0xFC000403;
  // Modified for FarSightVNC on 2026-12-30: privacy mode.
  static const UINT32 PRIVACY_STATE = 0xFC000404;
};

class Utf8CutTextDefs
{
public: 
    static const char *const CLIENT_CUT_TEXT_UTF8_SIG;
    static const char *const SERVER_CUT_TEXT_UTF8_SIG;
    static const char *const ENABLE_CUT_TEXT_UTF8_SIG;
};
class EchoExtensionDefs
{
public:
  static const char *const ECHO_REQUEST_SIG;
  static const char *const ECHO_RESPONSE_SIG;
};

// Modified for FarSightVNC on 2026-11-16: clipboard file paste.
//
// FarSightVNC clipboard file paste, local viewer machine -> remote server
// machine only (there is no remote -> local direction).
//
// Three messages in the free 0xFC0004xx range. They are advertised with the
// FarSight vendor signature (VendorDefs::FARSIGHT, "FSVC"), never with
// "TGHT": a capability is only enabled when the code AND the vendor AND the
// name signature match, so a stock TightVNC viewer or server can never
// mistake these messages for one of its own.
//
// Strings are length-prefixed UTF-8 (UINT32 size in bytes followed by the
// bytes, as DataOutputStream::writeUTF8 writes them and as the file transfer
// extension does, see ft-common/FTMessage.h). Lists are preceded by their
// UINT32 element count, so fields can be appended to a message later without
// breaking a peer that only knows the fields before them.
//
// CLIPBOARD_FILES_BEGIN (client -> server, 0xFC000400)
//   no body.
//   The server creates a per-paste staging folder in the temp area of the
//   interactive user and answers with CLIPBOARD_FILES_REPLY, kind REPLY_ROOT.
//
// CLIPBOARD_FILES_SET (client -> server, 0xFC000401)
//   StringUTF8 stagingRoot        absolute Windows path of the staging folder
//                                 the server handed out in REPLY_ROOT.
//   UINT32     pathCount          number of staged entries.
//   StringUTF8 path[pathCount]    absolute Windows path of each staged entry;
//                                 every path must be stagingRoot, a backslash
//                                 and exactly one name component.
//   The server validates the list (see ClipboardFilesMessage::checkPaths),
//   puts a CF_HDROP holding it on the clipboard of the interactive user and
//   answers CLIPBOARD_FILES_REPLY, kind REPLY_SET.
//
// CLIPBOARD_FILES_REPLY (server -> client, 0xFC000400)
//   UINT8      kind               1 = REPLY_ROOT, 2 = REPLY_SET.
//   UINT8      status             0 = ok, 1 = failed.
//   StringUTF8 text               the staging folder when kind is REPLY_ROOT
//                                 and status is 0, otherwise the description
//                                 of the failure (may be empty).
class ClipboardFilesDefs
{
public:
  static const char *const CLIPBOARD_FILES_BEGIN_SIG;
  static const char *const CLIPBOARD_FILES_SET_SIG;
  static const char *const CLIPBOARD_FILES_REPLY_SIG;
};

// Modified for FarSightVNC on 2026-12-24: input control between a FarSight
// viewer and the FarSight server.
//
// Two independent capabilities, each a client message and a server message,
// all advertised with the FarSight vendor signature (VendorDefs::FARSIGHT,
// "FSVC") like the clipboard file paste. A capability is used only when both
// of its messages were matched; the server never sends one of these messages
// before the viewer has sent the client message of the same capability, so a
// stock TightVNC viewer (which never sends them) never receives one, and a
// FarSight viewer connected to a TightVNC server (which announces none) never
// sends one. The server advertises both only to a session that is not
// view-only.
//
// Local activity (the user of the server machine has priority):
//
// LOCAL_ACTIVITY_ENABLE (client -> server, 0xFC000402)
//   no body.
//   The viewer asks to be told when its input is ignored because of local
//   input priority. The server answers at once with LOCAL_ACTIVITY_STATE and
//   sends it again whenever the state changes.
//
// LOCAL_ACTIVITY_STATE (server -> client, 0xFC000401)
//   UINT8 blocked   1 = the user of the server machine is using it and the
//                   input of the viewers is ignored; 0 = it is accepted again.
//
// Input lock ("Block user input": the viewer locks the physical keyboard and
// mouse of the server machine; the input of the viewers still passes):
//
// INPUT_LOCK_REQUEST (client -> server, 0xFC000403)
//   UINT8 lock      1 = lock, 0 = release. While locked the viewer repeats
//                   the request with lock = 1 at least every
//                   INPUT_LOCK_RENEW_MS; the server releases a lock that was
//                   not renewed for INPUT_LOCK_LEASE_MS, and every lock of a
//                   session when the session ends.
//
// INPUT_LOCK_STATE (server -> client, 0xFC000402)
//   UINT8 locked    1 = the physical input is locked for this session.
//   UINT8 reason    LOCK_ANSWER (0): the answer to a request;
//                   LOCK_REFUSED (1): the request to lock was refused (the
//                   session is view-only);
//                   LOCK_EXPIRED (2): the server released the lock by itself
//                   (no renewal, or the session became view-only).
class InputControlDefs
{
public:
  static const char *const LOCAL_ACTIVITY_ENABLE_SIG;
  static const char *const LOCAL_ACTIVITY_STATE_SIG;
  static const char *const INPUT_LOCK_REQUEST_SIG;
  static const char *const INPUT_LOCK_STATE_SIG;

  static const unsigned char LOCK_ANSWER = 0;
  static const unsigned char LOCK_REFUSED = 1;
  static const unsigned char LOCK_EXPIRED = 2;

  static const unsigned int INPUT_LOCK_RENEW_MS = 5000;
  static const unsigned int INPUT_LOCK_LEASE_MS = 15000;
};

// Modified for FarSightVNC on 2026-12-30: chat between the technician (a
// FarSight viewer) and the user of the FarSight server machine.
//
// One capability, a client message and a server message with the same
// layout, advertised with the FarSight vendor signature (VendorDefs::FARSIGHT,
// "FSVC") to every session, view-only ones included (talking is not
// controlling). It is used only when both messages were matched, so a
// FarSight viewer connected to a TightVNC server (which announces neither)
// never sends one, and the server never sends CHAT_MESSAGE to a session
// before that session sent one (a stock TightVNC viewer never does).
//
// CHAT_MESSAGE (client -> server, 0xFC000404)
// CHAT_MESSAGE (server -> client, 0xFC000403)
//   UINT8  kind            CHAT_ENABLE (0): the viewer takes chat messages
//                          (sent once, right after the connection; no
//                          effect on the screen of the server machine);
//                          CHAT_OPEN (1): the technician opened the chat:
//                          the server shows its chat window;
//                          CHAT_TEXT (2): a message.
//                          The server sends only CHAT_TEXT. A kind that is
//                          not known is read in full and ignored.
//   UINT32 length          size of text in bytes, at most CHAT_MAX_BYTES
//                          (rfb/ChatText.h, 4096); 0 for the kinds without
//                          text. A larger length is a protocol error and
//                          ends the connection.
//   UINT8  text[length]    UTF-8, no terminator. Plain text: it is never
//                          interpreted as markup. Text that is not valid
//                          UTF-8, or that is empty once cleaned
//                          (ChatText::clean()), is dropped.
//
// The server shows the messages of every session in one chat window on the
// desktop of the interactive user, and sends what the user types there to
// every session that enabled the chat. Nothing is stored: the window is
// cleared when the last of those sessions ends, the viewer clears its panel
// when its connection ends.
class ChatDefs
{
public:
  static const char *const CHAT_MESSAGE_CLIENT_SIG;
  static const char *const CHAT_MESSAGE_SERVER_SIG;

  static const unsigned char CHAT_ENABLE = 0;
  static const unsigned char CHAT_OPEN = 1;
  static const unsigned char CHAT_TEXT = 2;
};

// Modified for FarSightVNC on 2026-12-30: privacy mode ("black screen"): the
// physical monitors of the server machine go black while the technician
// still sees the real desktop.
//
// One capability, a client message and a server message, advertised with the
// FarSight vendor signature (VendorDefs::FARSIGHT, "FSVC") only to a session
// that is not view-only, and used only when both messages were matched. The
// server never sends PRIVACY_STATE before the viewer sent a PRIVACY_REQUEST,
// so a stock TightVNC viewer never receives one, and a FarSight viewer
// connected to a TightVNC server never sends one.
//
// The server covers every monitor of the interactive desktop with a black
// topmost window that is excluded from screen capture
// (SetWindowDisplayAffinity(WDA_EXCLUDEFROMCAPTURE), Windows 10 version 2004
// or later), so its own screen grabber still reads the desktop below it.
// While privacy mode is on the physical keyboard and mouse are locked too
// (as with INPUT_LOCK_REQUEST): a user who cannot see the screen must not
// act on it blindly. The input of the viewers still passes.
//
// PRIVACY_REQUEST (client -> server, 0xFC000405)
//   UINT8 on        1 = blank the screen, 0 = show it again. While it is on
//                   the viewer repeats the request with on = 1 at least
//                   every PRIVACY_RENEW_MS; the server ends privacy mode of
//                   a session that did not renew it for PRIVACY_LEASE_MS,
//                   and when the session ends.
//
// PRIVACY_STATE (server -> client, 0xFC000404)
//   UINT8 on        1 = the screen of the server machine is black for this
//                   session.
//   UINT8 reason    PRIVACY_ANSWER (0): the answer to a request;
//                   PRIVACY_REFUSED (1): refused, the session is view-only;
//                   PRIVACY_EXPIRED (2): the server ended it by itself (no
//                   renewal, or the session became view-only);
//                   PRIVACY_UNSUPPORTED_OS (3): refused, Windows is older
//                   than Windows 10 version 2004 (no exclusion from capture);
//                   PRIVACY_UNSUPPORTED_CAPTURE (4): refused, the server
//                   captures the screen in a way that would show the black
//                   screen to the viewers (mirror driver);
//                   PRIVACY_FAILED (5): refused, the black screen could not
//                   be shown (no interactive desktop, a system error).
//                   A viewer shows an unknown reason as a refusal.
class PrivacyDefs
{
public:
  static const char *const PRIVACY_REQUEST_SIG;
  static const char *const PRIVACY_STATE_SIG;

  static const unsigned char PRIVACY_ANSWER = 0;
  static const unsigned char PRIVACY_REFUSED = 1;
  static const unsigned char PRIVACY_EXPIRED = 2;
  static const unsigned char PRIVACY_UNSUPPORTED_OS = 3;
  static const unsigned char PRIVACY_UNSUPPORTED_CAPTURE = 4;
  static const unsigned char PRIVACY_FAILED = 5;

  static const unsigned int PRIVACY_RENEW_MS = 5000;
  static const unsigned int PRIVACY_LEASE_MS = 15000;
};
#endif // __RFB_MSG_DEFS_H_INCLUDED__
