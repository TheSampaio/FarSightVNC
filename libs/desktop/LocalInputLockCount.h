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
// Added for FarSightVNC on 2026-12-24: "Block user input" of a viewer.
//

#ifndef __LOCALINPUTLOCKCOUNT_H__
#define __LOCALINPUTLOCKCOUNT_H__

// How many viewer sessions hold a lock of the physical keyboard and mouse of
// this machine. The desktop is shared by every session, so the input stays
// locked while at least one session holds a lock and is released with the
// last one. Not thread safe: the owner serializes the calls. No window or
// system type, so that it can be tested.
class LocalInputLockCount
{
public:
  LocalInputLockCount() : m_count(0) {}

  // One more session holds a lock. True when the input must be locked now
  // (the first lock).
  bool acquire()
  {
    m_count++;
    return m_count == 1;
  }

  // A session gives its lock back. True when the input must be released now
  // (the last lock); false, and nothing changes, when no lock is held.
  bool release()
  {
    if (m_count == 0) {
      return false;
    }
    m_count--;
    return m_count == 0;
  }

  bool isLocked() const { return m_count != 0; }
  unsigned int count() const { return m_count; }

private:
  unsigned int m_count;
};

#endif // __LOCALINPUTLOCKCOUNT_H__
