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
// Added for FarSightVNC on 2026-12-30: the text rules of the chat between a
// FarSight viewer and the FarSight server (wire format in rfb/MsgDefs.h,
// ChatDefs).
//

#ifndef __RFB_CHAT_TEXT_H_INCLUDED__
#define __RFB_CHAT_TEXT_H_INCLUDED__

#include <string>

// The same rules on both sides of the chat, so that what one side shows is
// what the other side sent. No window or system type, so that it can be
// tested.
//
// A chat text is plain text: it is never interpreted (no HTML, no markup, no
// links, no "&" mnemonics), only shown. clean() keeps it on screen as typed
// and takes out what could change how other text is shown.
namespace ChatText
{
  // Largest UTF-8 text of one chat message on the wire, in bytes.
  const size_t MAX_BYTES = 4096;
  // Largest text the input box of either side takes, in UTF-16 units; its
  // UTF-8 form always fits MAX_BYTES (3 bytes per unit at most).
  const size_t MAX_INPUT_CHARS = 1000;

  // The text as it is shown and sent: "\r\n" and a lone "\r" become "\n", a
  // tab becomes a space, the other control characters (C0, DEL, C1), the
  // bidirectional embeddings, overrides and isolates (U+202A-U+202E,
  // U+2066-U+2069), the byte order mark and unpaired surrogates are removed,
  // and the blanks at both ends are trimmed. An empty result is not sent.
  std::wstring clean(const std::wstring &text);

  // UTF-8 of text for the wire, cut on a code point boundary so that it
  // never exceeds MAX_BYTES.
  std::string toUtf8(const std::wstring &text);

  // Decodes UTF-8 from the wire. Returns false (and leaves text empty) when
  // the bytes are not valid UTF-8: an overlong form, a surrogate, a value
  // above U+10FFFF or a truncated sequence.
  bool fromUtf8(const std::string &bytes, std::wstring *text);
}

#endif // __RFB_CHAT_TEXT_H_INCLUDED__
