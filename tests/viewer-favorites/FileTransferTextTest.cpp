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

// Deterministic test of the helpers of the file transfer window
// (viewer/FileTransferText.h): sizes, speeds, remaining times, the transfer
// rate and the path arithmetic of both computers, which must keep the paths
// of the TightVNC file transfer protocol exactly as the old dialog built
// them. No window is created.

#include "viewer/FileTransferText.h"

using namespace fsv::ft;

// Called by main() of FavoritesTest.cpp with its check().
void testFileTransferText(void (*check)(bool, const char *))
{
  check(formatSize(0, false) == L"0 B", "0 bytes");
  check(formatSize(1023, false) == L"1023 B", "under a kilobyte, in bytes");
  check(formatSize(1024, false) == L"1.00 KB", "one kilobyte");
  check(formatSize(1536, false) == L"1.50 KB", "a kilobyte and a half");
  check(formatSize(1536, true) == L"1,50 KB", "Portuguese decimals take a comma");
  check(formatSize(10 * 1024, false) == L"10.0 KB", "three significant digits");
  check(formatSize(500 * 1024, false) == L"500 KB", "no decimals over 100");
  check(formatSize(1024 * 1024 - 1, false) == L"1.00 MB", "rounding reaches the next unit");
  check(formatSize(5ull * 1024 * 1024 * 1024 / 2, false) == L"2.50 GB", "gigabytes");
  check(formatSpeed(2.5 * 1024 * 1024, false) == L"2.50 MB/s", "a speed is a size per second");
  check(formatSpeed(-3.0, false) == L"0 B/s", "a negative speed reads 0");

  check(formatDuration(-1.0).empty(), "an unknown time is empty");
  check(formatDuration(0.0) == L"0 s", "0 seconds");
  check(formatDuration(44.6) == L"45 s", "seconds round");
  check(formatDuration(185.0) == L"3 min 05 s", "minutes and seconds");
  check(formatDuration(7620.0) == L"2 h 07 min", "hours and minutes");
  check(formatDuration(1e9).empty(), "absurd times are not shown");

  check(percentOf(0, 0) == 0, "nothing to copy is 0%");
  check(percentOf(50, 100) == 50, "half");
  check(percentOf(999, 1000) == 99, "never 100% before the end");
  check(percentOf(1000, 1000) == 100, "100% at the end");

  TransferRate rate;
  check(!rate.known() && rate.secondsLeft(100) < 0.0, "no speed before two samples");
  rate.sample(0, 1000);
  rate.sample(1000, 1100);
  check(!rate.known(), "samples closer than 250 ms wait for the next one");
  rate.sample(1024 * 1024, 2000);
  check(rate.known() && rate.rate() > 1000000.0 && rate.rate() < 1100000.0,
        "one megabyte in one second");
  check(rate.secondsLeft(1024 * 1024) > 0.9 && rate.secondsLeft(1024 * 1024) < 1.1,
        "the time left follows the speed");
  rate.sample(1024 * 1024, 3000);
  check(rate.rate() < 1024.0 * 1024.0, "a stall slows the speed down, smoothed");

  // The local paths of FolderListener: "" is the drives.
  check(localChild(L"", L"C:") == L"C:", "a drive from the drives");
  check(localChild(L"C:", L"Users") == L"C:\\Users", "a folder of a drive");
  check(localChild(L"C:\\", L"Users") == L"C:\\Users", "no double backslash");
  check(localParent(L"C:\\Users\\a") == L"C:\\Users", "parent of a folder");
  check(localParent(L"C:\\Users") == L"C:", "parent of a top folder is the drive");
  check(localParent(L"C:") == L"", "parent of a drive is the drives");
  check(localParent(L"C:\\") == L"", "parent of a drive root is the drives");
  check(localParent(L"") == L"", "the drives have no parent");

  // The remote paths of the TightVNC protocol: "/" is the drives of a
  // Windows server, never a trailing slash.
  check(remoteChild(L"/", L"C:") == L"/C:", "a remote drive");
  check(remoteChild(L"/C:", L"Users") == L"/C:/Users", "a remote folder");
  check(remoteChild(L"", L"C:") == L"/C:", "an empty remote folder is the root");
  check(remoteParent(L"/C:/Users") == L"/C:", "remote parent");
  check(remoteParent(L"/C:") == L"/", "remote parent of a drive");
  check(remoteParent(L"/") == L"/", "the remote root has no parent");
  check(remoteParent(L"/etc/") == L"/", "a Unix server folder");

  std::vector<Crumb> local = localCrumbs(L"C:\\Users\\a");
  check(local.size() == 3 && local[0].label == L"C:" && local[0].folder == L"C:" &&
        local[1].folder == L"C:\\Users" && local[2].label == L"a" &&
        local[2].folder == L"C:\\Users\\a", "local path bar");
  check(localCrumbs(L"").empty(), "the drives have no crumbs");
  std::vector<Crumb> remote = remoteCrumbs(L"/C:/Users");
  check(remote.size() == 2 && remote[0].folder == L"/C:" && remote[1].label == L"Users" &&
        remote[1].folder == L"/C:/Users", "remote path bar");
  check(remoteCrumbs(L"/").empty(), "the remote root has no crumbs");

  check(normalizeRemoteInput(L"C:\\Temp\\") == L"/C:/Temp", "a typed Windows path");
  check(normalizeRemoteInput(L"") == L"/", "an empty remote path is the root");
  check(normalizeRemoteInput(L" /C://x/ ") == L"/C:/x", "repeated and trailing slashes go");
  check(normalizeLocalInput(L"\"C:/Temp/\"") == L"C:\\Temp", "a typed local path");
  check(normalizeLocalInput(L"C:\\") == L"C:", "a typed drive root");
  check(remoteDisplayPath(L"/C:/Users/a.txt") == L"C:\\Users\\a.txt", "copy path of a Windows server");
  check(remoteDisplayPath(L"/C:") == L"C:\\", "copy path of a remote drive");
  check(remoteDisplayPath(L"/etc/hosts") == L"/etc/hosts", "copy path of a Unix server");
}
