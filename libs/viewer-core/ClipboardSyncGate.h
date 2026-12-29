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
// Added for FarSightVNC on 2026-12-28: when a session sends the local
// clipboard to its server (ClientCutText), hidden tabs included.
//

#ifndef _CLIPBOARD_SYNC_GATE_H_
#define _CLIPBOARD_SYNC_GATE_H_

// Decides when a session reads the local clipboard and sends it to its
// server, from the clipboard sequence number (GetClipboardSequenceNumber()).
// No Win32 here, so that it can be tested.
//
// A session in a hidden tab does not send the clipboard when it changes (the
// TightVNC behaviour for a window that is not visible), but it must not miss
// the change either: when its tab is shown again it sends the clipboard if it
// changed meanwhile. Before this, a text copied while another tab (or the Home
// page) was active never reached the session, so Ctrl+V in it pasted an old
// text on the remote computer.
class ClipboardSyncGate
{
public:
  // seq: the clipboard of now, which the session does not send (a session
  // only sends the changes made after it started).
  explicit ClipboardSyncGate(unsigned long seq = 0) : m_handled(seq) {}

  void reset(unsigned long seq) { m_handled = seq; }

  // The local clipboard changed to seq. True: read it and send it now.
  // Hidden, the change stays pending for onShown(). With the clipboard
  // disabled for the session the change is dropped: enabling the clipboard
  // later does not send an old text.
  bool onChange(unsigned long seq, bool shown, bool enabled)
  {
    if (!enabled) {
      m_handled = seq;
      return false;
    }
    if (!shown) {
      return false;
    }
    m_handled = seq;
    return true;
  }

  // The session is shown again and the clipboard is now seq. True: it changed
  // while the session was hidden; read it and send it now.
  bool onShown(unsigned long seq, bool enabled)
  {
    if (seq == m_handled) {
      return false;
    }
    m_handled = seq;
    return enabled;
  }

private:
  unsigned long m_handled;
};

#endif
