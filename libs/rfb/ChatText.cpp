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
// Added for FarSightVNC on 2026-12-30: the text rules of the chat.
//

#include "rfb/ChatText.h"

namespace {

bool isHighSurrogate(unsigned int unit) { return unit >= 0xD800 && unit <= 0xDBFF; }
bool isLowSurrogate(unsigned int unit) { return unit >= 0xDC00 && unit <= 0xDFFF; }

// A character that changes how the text around it is shown, or that a plain
// text view shows as a box: never kept.
bool isRemoved(unsigned int unit)
{
  if (unit < 0x20 || unit == 0x7F || (unit >= 0x80 && unit <= 0x9F)) {
    return true;
  }
  if ((unit >= 0x202A && unit <= 0x202E) || (unit >= 0x2066 && unit <= 0x2069)) {
    return true;
  }
  return unit == 0xFEFF;
}

bool isBlank(wchar_t unit)
{
  return unit == L' ' || unit == L'\n';
}

void appendUtf8(std::string *out, unsigned int cp)
{
  if (cp < 0x80) {
    *out += static_cast<char>(cp);
  } else if (cp < 0x800) {
    *out += static_cast<char>(0xC0 | (cp >> 6));
    *out += static_cast<char>(0x80 | (cp & 0x3F));
  } else if (cp < 0x10000) {
    *out += static_cast<char>(0xE0 | (cp >> 12));
    *out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
    *out += static_cast<char>(0x80 | (cp & 0x3F));
  } else {
    *out += static_cast<char>(0xF0 | (cp >> 18));
    *out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
    *out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
    *out += static_cast<char>(0x80 | (cp & 0x3F));
  }
}

}

std::wstring ChatText::clean(const std::wstring &text)
{
  std::wstring out;
  out.reserve(text.size());
  for (size_t i = 0; i < text.size(); i++) {
    unsigned int unit = static_cast<unsigned int>(text[i]) & 0xFFFF;
    if (unit == L'\r') {
      out += L'\n';
      if (i + 1 < text.size() && text[i + 1] == L'\n') {
        i++;
      }
      continue;
    }
    if (unit == L'\n') {
      out += L'\n';
      continue;
    }
    if (unit == L'\t') {
      out += L' ';
      continue;
    }
    if (isHighSurrogate(unit)) {
      if (i + 1 < text.size() && isLowSurrogate(static_cast<unsigned int>(text[i + 1]) & 0xFFFF)) {
        out += text[i];
        out += text[i + 1];
        i++;
      }
      continue;
    }
    if (isLowSurrogate(unit) || isRemoved(unit)) {
      continue;
    }
    out += text[i];
  }
  size_t begin = 0;
  while (begin < out.size() && isBlank(out[begin])) {
    begin++;
  }
  size_t end = out.size();
  while (end > begin && isBlank(out[end - 1])) {
    end--;
  }
  return out.substr(begin, end - begin);
}

std::string ChatText::toUtf8(const std::wstring &text)
{
  std::string out;
  for (size_t i = 0; i < text.size(); i++) {
    unsigned int cp = static_cast<unsigned int>(text[i]) & 0xFFFF;
    if (isHighSurrogate(cp) && i + 1 < text.size() &&
        isLowSurrogate(static_cast<unsigned int>(text[i + 1]) & 0xFFFF)) {
      cp = 0x10000 + ((cp - 0xD800) << 10) +
           ((static_cast<unsigned int>(text[i + 1]) & 0xFFFF) - 0xDC00);
      i++;
    } else if (isHighSurrogate(cp) || isLowSurrogate(cp)) {
      // Unpaired: clean() removes it; never put an invalid sequence on the wire.
      continue;
    }
    std::string one;
    appendUtf8(&one, cp);
    if (out.size() + one.size() > MAX_BYTES) {
      break;
    }
    out += one;
  }
  return out;
}

bool ChatText::fromUtf8(const std::string &bytes, std::wstring *text)
{
  text->clear();
  std::wstring out;
  out.reserve(bytes.size());
  size_t i = 0;
  while (i < bytes.size()) {
    unsigned int b0 = static_cast<unsigned char>(bytes[i]);
    unsigned int cp;
    size_t length;
    unsigned int minimum;
    if (b0 < 0x80) {
      cp = b0;
      length = 1;
      minimum = 0;
    } else if ((b0 & 0xE0) == 0xC0) {
      cp = b0 & 0x1F;
      length = 2;
      minimum = 0x80;
    } else if ((b0 & 0xF0) == 0xE0) {
      cp = b0 & 0x0F;
      length = 3;
      minimum = 0x800;
    } else if ((b0 & 0xF8) == 0xF0) {
      cp = b0 & 0x07;
      length = 4;
      minimum = 0x10000;
    } else {
      return false;
    }
    if (i + length > bytes.size()) {
      return false;
    }
    for (size_t k = 1; k < length; k++) {
      unsigned int b = static_cast<unsigned char>(bytes[i + k]);
      if ((b & 0xC0) != 0x80) {
        return false;
      }
      cp = (cp << 6) | (b & 0x3F);
    }
    if (cp < minimum || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) {
      return false;
    }
    if (cp >= 0x10000) {
      cp -= 0x10000;
      out += static_cast<wchar_t>(0xD800 + (cp >> 10));
      out += static_cast<wchar_t>(0xDC00 + (cp & 0x3FF));
    } else {
      out += static_cast<wchar_t>(cp);
    }
    i += length;
  }
  *text = out;
  return true;
}
