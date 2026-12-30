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
// Added for FarSightVNC on 2026-12-30: the text rules of the chat
// (rfb/ChatText).
//

#include "rfb/ChatText.h"

#include <string>

void testChatText(void (*check)(bool, const char *))
{
  using ChatText::clean;

  check(clean(L"hello") == L"hello", "plain text is kept");
  check(clean(L"  \n hi there \n ") == L"hi there", "blanks at both ends are trimmed");
  check(clean(L"a\r\nb\rc\nd") == L"a\nb\nc\nd", "line ends become \n");
  check(clean(L"a\tb") == L"a b", "a tab becomes a space");
  check(clean(std::wstring(L"a\x0001\x001B[31mb\x007F\x0085", 10)) == L"a[31mb",
        "C0, ESC, DEL and C1 controls are removed");
  check(clean(L"x\x202Ey\x2066z\x2069\xFEFF") == L"xyz",
        "bidi overrides, isolates and the BOM are removed");
  check(clean(L"<b>bold</b> & <script>") == L"<b>bold</b> & <script>",
        "markup is kept as plain text, never interpreted");
  check(clean(L"\xD83D\xDE00 ok") == L"\xD83D\xDE00 ok", "a surrogate pair is kept");
  check(clean(L"a\xD83D" L"b\xDE00" L"c") == L"abc", "unpaired surrogates are removed");
  check(clean(L" \t\r\n\x0007 ").empty(), "only blanks and controls: empty");
  check(clean(L"Ol\x00E1, a\x00E7\x00E3o") == L"Ol\x00E1, a\x00E7\x00E3o", "accents are kept");

  std::wstring text;
  check(ChatText::fromUtf8("Ol\xC3\xA1", &text) && text == L"Ol\x00E1", "valid UTF-8 decodes");
  check(ChatText::fromUtf8("\xF0\x9F\x98\x80", &text) && text == L"\xD83D\xDE00",
        "a 4-byte sequence decodes to a surrogate pair");
  check(ChatText::fromUtf8("", &text) && text.empty(), "empty is valid");
  check(!ChatText::fromUtf8("\xC0\xAF", &text) && text.empty(), "an overlong form is refused");
  check(!ChatText::fromUtf8("\xED\xA0\x80", &text), "an encoded surrogate is refused");
  check(!ChatText::fromUtf8("\xF4\x90\x80\x80", &text), "a value above U+10FFFF is refused");
  check(!ChatText::fromUtf8("ab\xE2\x82", &text), "a truncated sequence is refused");
  check(!ChatText::fromUtf8("\x80", &text), "a lone continuation byte is refused");
  check(!ChatText::fromUtf8("\xFF", &text), "an invalid lead byte is refused");

  check(ChatText::toUtf8(L"Ol\x00E1 \xD83D\xDE00") == "Ol\xC3\xA1 \xF0\x9F\x98\x80",
        "toUtf8 encodes 2- and 4-byte sequences");
  std::wstring big(5000, L'\x00E9');
  std::string wire = ChatText::toUtf8(big);
  check(wire.size() == 4096, "toUtf8 cuts at MAX_BYTES");
  std::wstring back;
  check(ChatText::fromUtf8(wire, &back) && back.size() == 2048,
        "the cut falls on a code point boundary");
  std::wstring euro(ChatText::MAX_INPUT_CHARS, L'\x20AC');
  check(ChatText::toUtf8(euro).size() <= ChatText::MAX_BYTES,
        "a full input box always fits one message");
  std::wstring roundTrip;
  check(ChatText::fromUtf8(ChatText::toUtf8(L"a\nb \x00E7"), &roundTrip) &&
        roundTrip == L"a\nb \x00E7", "text survives the round trip");
}
