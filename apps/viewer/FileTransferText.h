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
// Added for FarSightVNC on 2026-12-29: the texts and the path arithmetic of
// the file transfer window (FileTransferWindow).
//

#ifndef _FILE_TRANSFER_TEXT_H_
#define _FILE_TRANSFER_TEXT_H_

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

// Pure helpers of the file transfer window, without any window type so that
// they can be tested (FileTransferTextTest.cpp): sizes, speeds and remaining
// times as the user reads them, the transfer rate, and the folders of both
// computers as the TightVNC file transfer names them.
//
// Paths are never changed on their way to the protocol: a local folder is a
// Windows path ("" is the list of drives, "C:" a drive, "C:\Users" a folder,
// as FolderListener lists them) and a remote folder is the path of the
// TightVNC protocol ("/" is the list of drives of a Windows server, "/C:" a
// drive, "/C:/Users" a folder, never with a slash at the end).
namespace fsv::ft {

namespace text_detail {

inline std::wstring decimal(double value, int digits, bool comma)
{
  wchar_t buffer[48];
  swprintf(buffer, sizeof(buffer) / sizeof(buffer[0]), L"%.*f", digits, value);
  std::wstring result(buffer);
  if (comma) {
    for (wchar_t &c : result) {
      if (c == L'.') {
        c = L',';
      }
    }
  }
  return result;
}

} // namespace text_detail

// A size in bytes as Explorer shows it: "0 B", "999 B", "1.0 KB", "12.4 MB",
// "1.25 GB" (1024 based, three significant digits from KB on; a comma for the
// decimals in Portuguese).
inline std::wstring formatSize(std::uint64_t bytes, bool comma)
{
  if (bytes < 1024) {
    return std::to_wstring(bytes) + L" B";
  }
  static const wchar_t *const units[] = { L"KB", L"MB", L"GB", L"TB", L"PB" };
  double value = static_cast<double>(bytes) / 1024.0;
  size_t unit = 0;
  while (value >= 1024.0 && unit + 1 < sizeof(units) / sizeof(units[0])) {
    value /= 1024.0;
    unit++;
  }
  // Three significant digits; rounding up may reach the next unit (1023.996
  // KB reads "1.00 MB").
  int digits = value < 9.995 ? 2 : (value < 99.95 ? 1 : 0);
  if (value >= 1023.5 && unit + 1 < sizeof(units) / sizeof(units[0])) {
    value /= 1024.0;
    unit++;
    digits = 2;
  }
  return text_detail::decimal(value, digits, comma) + L" " + units[unit];
}

// A transfer speed: the size of one second, "2.40 MB/s".
inline std::wstring formatSpeed(double bytesPerSecond, bool comma)
{
  if (bytesPerSecond < 0.0) {
    bytesPerSecond = 0.0;
  }
  return formatSize(static_cast<std::uint64_t>(bytesPerSecond + 0.5), comma) + L"/s";
}

// A remaining time: "45 s", "3 min 05 s", "2 h 07 min"; "" when it is not
// known (no speed yet).
inline std::wstring formatDuration(double seconds)
{
  if (!(seconds >= 0.0) || seconds > 359999.0) {
    return std::wstring();
  }
  std::uint64_t total = static_cast<std::uint64_t>(seconds + 0.5);
  wchar_t buffer[48];
  if (total < 60) {
    swprintf(buffer, sizeof(buffer) / sizeof(buffer[0]), L"%u s", static_cast<unsigned>(total));
  } else if (total < 3600) {
    swprintf(buffer, sizeof(buffer) / sizeof(buffer[0]), L"%u min %02u s",
             static_cast<unsigned>(total / 60), static_cast<unsigned>(total % 60));
  } else {
    swprintf(buffer, sizeof(buffer) / sizeof(buffer[0]), L"%u h %02u min",
             static_cast<unsigned>(total / 3600), static_cast<unsigned>((total % 3600) / 60));
  }
  return buffer;
}

// Percentage of a transfer, 0 to 100, never 100 before the end.
inline int percentOf(std::uint64_t done, std::uint64_t total)
{
  if (total == 0) {
    return 0;
  }
  if (done >= total) {
    return 100;
  }
  int percent = static_cast<int>((done * 100.0) / total);
  return percent > 99 ? 99 : percent;
}

// The speed of a transfer, smoothed so that the text does not jump with
// every chunk: samples of the bytes done so far at a time in milliseconds.
class TransferRate
{
public:
  TransferRate() : m_started(false), m_lastTime(0), m_lastBytes(0), m_rate(0.0), m_known(false) {}

  void reset()
  {
    *this = TransferRate();
  }

  // bytes done at time (milliseconds of a steady clock). Samples closer than
  // a quarter of a second to the last one count with the next one.
  void sample(std::uint64_t bytes, std::uint64_t time)
  {
    if (!m_started) {
      m_started = true;
      m_lastTime = time;
      m_lastBytes = bytes;
      return;
    }
    if (bytes < m_lastBytes) {
      // A new transfer of the same job (an append, a retried file).
      m_lastBytes = bytes;
      m_lastTime = time;
      return;
    }
    std::uint64_t elapsed = time - m_lastTime;
    if (elapsed < 250) {
      return;
    }
    double instant = (bytes - m_lastBytes) * 1000.0 / elapsed;
    m_rate = m_known ? m_rate * 0.7 + instant * 0.3 : instant;
    m_known = true;
    m_lastTime = time;
    m_lastBytes = bytes;
  }

  bool known() const { return m_known; }
  // Bytes per second.
  double rate() const { return m_rate; }
  // Seconds left for remaining bytes, negative when the speed is not known.
  double secondsLeft(std::uint64_t remaining) const
  {
    if (!m_known || m_rate < 1.0) {
      return -1.0;
    }
    return remaining / m_rate;
  }

private:
  bool m_started;
  std::uint64_t m_lastTime;
  std::uint64_t m_lastBytes;
  double m_rate;
  bool m_known;
};

// Local folders.

// The folder of name in folder: "" (the drives) and "C:" give "C:";
// "C:" and "Users" give "C:\Users".
inline std::wstring localChild(const std::wstring &folder, const std::wstring &name)
{
  if (folder.empty()) {
    return name;
  }
  if (folder.back() == L'\\') {
    return folder + name;
  }
  return folder + L"\\" + name;
}

// The parent of a local folder: "C:\Users\a" gives "C:\Users", "C:\Users"
// gives "C:", and a drive gives "" (the drives).
inline std::wstring localParent(const std::wstring &folder)
{
  std::wstring path = folder;
  while (path.size() > 1 && path.back() == L'\\') {
    path.pop_back();
  }
  size_t slash = path.rfind(L'\\');
  if (slash == std::wstring::npos) {
    return std::wstring();
  }
  return path.substr(0, slash);
}

// Remote folders.

// The folder of name in folder: "/" and "C:" give "/C:", "/C:" and "Users"
// give "/C:/Users".
inline std::wstring remoteChild(const std::wstring &folder, const std::wstring &name)
{
  if (folder.empty() || folder == L"/") {
    return L"/" + name;
  }
  if (folder.back() == L'/') {
    return folder + name;
  }
  return folder + L"/" + name;
}

// The parent of a remote folder: "/C:/Users" gives "/C:", "/C:" gives "/".
inline std::wstring remoteParent(const std::wstring &folder)
{
  std::wstring path = folder;
  while (path.size() > 1 && path.back() == L'/') {
    path.pop_back();
  }
  size_t slash = path.rfind(L'/');
  if (slash == std::wstring::npos || slash == 0) {
    return L"/";
  }
  return path.substr(0, slash);
}

// One part of the path bar: its label and the folder a click opens.
struct Crumb
{
  std::wstring label;
  std::wstring folder;
};

// The parts of a local folder after the root: "C:\Users\a" gives "C:" (C:),
// "Users" (C:\Users) and "a" (C:\Users\a). The caller puts "This PC" ("")
// first.
inline std::vector<Crumb> localCrumbs(const std::wstring &folder)
{
  std::vector<Crumb> crumbs;
  std::wstring current;
  size_t start = 0;
  while (start < folder.size()) {
    size_t end = folder.find(L'\\', start);
    if (end == std::wstring::npos) {
      end = folder.size();
    }
    if (end > start) {
      std::wstring part = folder.substr(start, end - start);
      current = localChild(current, part);
      crumbs.push_back(Crumb{ part, current });
    }
    start = end + 1;
  }
  return crumbs;
}

// The parts of a remote folder after "/": "/C:/Users" gives "C:" (/C:) and
// "Users" (/C:/Users). The caller puts the remote root ("/") first.
inline std::vector<Crumb> remoteCrumbs(const std::wstring &folder)
{
  std::vector<Crumb> crumbs;
  std::wstring current = L"/";
  size_t start = 0;
  while (start < folder.size()) {
    size_t end = folder.find(L'/', start);
    if (end == std::wstring::npos) {
      end = folder.size();
    }
    if (end > start) {
      std::wstring part = folder.substr(start, end - start);
      current = remoteChild(current, part);
      crumbs.push_back(Crumb{ part, current });
    }
    start = end + 1;
  }
  return crumbs;
}

// A folder the user typed in the path bar, in the form of the protocol: a
// remote path takes "/" separators and a leading "/" ("C:\Temp" gives
// "/C:/Temp"), loses its trailing slashes, and "" is "/".
inline std::wstring normalizeRemoteInput(const std::wstring &input)
{
  std::wstring path;
  for (wchar_t c : input) {
    path.push_back(c == L'\\' ? L'/' : c);
  }
  while (!path.empty() && (path.front() == L' ')) {
    path.erase(path.begin());
  }
  while (!path.empty() && (path.back() == L' ')) {
    path.pop_back();
  }
  if (path.empty() || path.front() != L'/') {
    path.insert(path.begin(), L'/');
  }
  while (path.size() > 1 && path.back() == L'/') {
    path.pop_back();
  }
  std::wstring single;
  for (wchar_t c : path) {
    if (c == L'/' && !single.empty() && single.back() == L'/') {
      continue;
    }
    single.push_back(c);
  }
  return single;
}

// A local folder the user typed: "/" separators become "\", trailing ones go
// ("C:\Temp\" gives "C:\Temp", "C:\" gives "C:"), blanks around it go.
inline std::wstring normalizeLocalInput(const std::wstring &input)
{
  std::wstring path;
  for (wchar_t c : input) {
    path.push_back(c == L'/' ? L'\\' : c);
  }
  while (!path.empty() && (path.front() == L' ' || path.front() == L'"')) {
    path.erase(path.begin());
  }
  while (!path.empty() && (path.back() == L' ' || path.back() == L'"')) {
    path.pop_back();
  }
  while (path.size() > 1 && path.back() == L'\\') {
    path.pop_back();
  }
  return path;
}

// The text of "Copy path" for a remote item: the folder as Windows names it
// when the server is Windows ("/C:/Users/a.txt" gives "C:\Users\a.txt"), the
// protocol path otherwise.
inline std::wstring remoteDisplayPath(const std::wstring &path)
{
  if (path.size() >= 3 && path[0] == L'/' && path[2] == L':' &&
      ((path[1] >= L'A' && path[1] <= L'Z') || (path[1] >= L'a' && path[1] <= L'z'))) {
    std::wstring result = path.substr(1);
    for (wchar_t &c : result) {
      if (c == L'/') {
        c = L'\\';
      }
    }
    if (result.size() == 2) {
      result += L"\\";
    }
    return result;
  }
  return path;
}

} // namespace fsv::ft

#endif
