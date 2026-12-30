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

#include "rfb/MsgDefs.h"

const char *const Utf8CutTextDefs::CLIENT_CUT_TEXT_UTF8_SIG = "UTF8CUTC";
const char *const Utf8CutTextDefs::SERVER_CUT_TEXT_UTF8_SIG = "UTF8CUTS";
const char *const Utf8CutTextDefs::ENABLE_CUT_TEXT_UTF8_SIG = "UTF8CUTE";

const char *const EchoExtensionDefs::ECHO_REQUEST_SIG = "ECHOCREQ";
const char *const EchoExtensionDefs::ECHO_RESPONSE_SIG = "ECHOSRES";

// Modified for FarSightVNC on 2026-11-16: clipboard file paste.
const char *const ClipboardFilesDefs::CLIPBOARD_FILES_BEGIN_SIG = "FSVCFBEG";
const char *const ClipboardFilesDefs::CLIPBOARD_FILES_SET_SIG = "FSVCFSET";
const char *const ClipboardFilesDefs::CLIPBOARD_FILES_REPLY_SIG = "FSVCFREP";

// Modified for FarSightVNC on 2026-12-24: input control.
const char *const InputControlDefs::LOCAL_ACTIVITY_ENABLE_SIG = "FSVCLAEN";
const char *const InputControlDefs::LOCAL_ACTIVITY_STATE_SIG = "FSVCLAST";
const char *const InputControlDefs::INPUT_LOCK_REQUEST_SIG = "FSVCILRQ";
const char *const InputControlDefs::INPUT_LOCK_STATE_SIG = "FSVCILST";

// Modified for FarSightVNC on 2026-12-30: chat.
const char *const ChatDefs::CHAT_MESSAGE_CLIENT_SIG = "FSVCCHTC";
const char *const ChatDefs::CHAT_MESSAGE_SERVER_SIG = "FSVCCHTS";

// Modified for FarSightVNC on 2026-12-30: privacy mode.
const char *const PrivacyDefs::PRIVACY_REQUEST_SIG = "FSVCPRRQ";
const char *const PrivacyDefs::PRIVACY_STATE_SIG = "FSVCPRST";
