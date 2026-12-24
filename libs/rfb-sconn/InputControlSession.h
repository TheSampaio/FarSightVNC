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
// Added for FarSightVNC on 2026-12-24: input control (local activity notice
// and "Block user input") of one viewer session.
//

#ifndef __INPUTCONTROLSESSION_H__
#define __INPUTCONTROLSESSION_H__

#include "rfb/MsgDefs.h"

// What the input control of a session needs from the server: the desktop
// (local activity, the lock of the physical input) and the connection (the
// two server messages). InputControlExchange implements it; the tests use a
// fake.
class InputControlPort
{
public:
  virtual bool isRemoteInputBlockedByLocalUser() = 0;
  // Takes (true) or gives back (false) one lock of the physical keyboard and
  // mouse (Desktop::setLocalInputLock()).
  virtual void setLocalInputLock(bool acquire) = 0;
  virtual void sendLocalActivityState(bool blocked) = 0;
  virtual void sendInputLockState(bool locked, unsigned char reason) = 0;

protected:
  ~InputControlPort() {}
};

// The decisions of the input control of one session, with no thread, socket
// or desktop of its own so that they can be tested (the wire format is in
// rfb/MsgDefs.h, InputControlDefs). The caller serializes the calls.
//
// The two rules that keep a TightVNC viewer and the owner's machine safe:
//  - nothing is sent before the viewer asked: LOCAL_ACTIVITY_STATE only after
//    LOCAL_ACTIVITY_ENABLE, INPUT_LOCK_STATE only in answer to (or after) an
//    INPUT_LOCK_REQUEST;
//  - a session holds at most one lock, which goes away with the session
//    (close()), with a request to release, when it is not renewed for
//    INPUT_LOCK_LEASE_MS, and when the session becomes view-only.
class InputControlSession
{
public:
  enum LockOutcome
  {
    LOCK_TAKEN,        // the session took its lock
    LOCK_RENEWED,      // a request to lock while already locked
    LOCK_RELEASED,     // the session gave its lock back
    LOCK_NOT_HELD,     // a request to release without a lock: nothing to do
    LOCK_REFUSED,      // a request to lock from a view-only session
    LOCK_EXPIRED,      // tick(): the server released the lock by itself
    LOCK_UNCHANGED     // tick(): nothing happened
  };

  explicit InputControlSession(InputControlPort *port)
  : m_port(port),
    m_localActivityEnabled(false),
    m_localActivityBlocked(false),
    m_lockHeld(false),
    m_lastRenewal(0)
  {
  }

  bool isLocalActivityEnabled() const { return m_localActivityEnabled; }
  bool holdsLock() const { return m_lockHeld; }

  // LOCAL_ACTIVITY_ENABLE: the current state goes out at once.
  void enableLocalActivity()
  {
    m_localActivityEnabled = true;
    m_localActivityBlocked = m_port->isRemoteInputBlockedByLocalUser();
    m_port->sendLocalActivityState(m_localActivityBlocked);
  }

  // INPUT_LOCK_REQUEST. Every request is answered with the state of the lock.
  LockOutcome requestLock(bool lock, bool viewOnly, unsigned long long nowMs)
  {
    if (lock) {
      if (viewOnly) {
        // A view-only session may not lock anything; it may still give back
        // a lock it took before it became view-only, which goes now.
        if (m_lockHeld) {
          releaseLock();
        }
        m_port->sendInputLockState(false, InputControlDefs::LOCK_REFUSED);
        return LOCK_REFUSED;
      }
      m_lastRenewal = nowMs;
      LockOutcome outcome = LOCK_RENEWED;
      if (!m_lockHeld) {
        m_lockHeld = true;
        m_port->setLocalInputLock(true);
        outcome = LOCK_TAKEN;
      }
      m_port->sendInputLockState(true, InputControlDefs::LOCK_ANSWER);
      return outcome;
    }
    LockOutcome outcome = LOCK_NOT_HELD;
    if (m_lockHeld) {
      releaseLock();
      outcome = LOCK_RELEASED;
    }
    m_port->sendInputLockState(false, InputControlDefs::LOCK_ANSWER);
    return outcome;
  }

  // Called about twice a second: follows the local activity and lets a lock
  // go that was not renewed or whose session became view-only.
  LockOutcome tick(bool viewOnly, unsigned long long nowMs)
  {
    if (m_localActivityEnabled) {
      bool blocked = m_port->isRemoteInputBlockedByLocalUser();
      if (blocked != m_localActivityBlocked) {
        m_localActivityBlocked = blocked;
        m_port->sendLocalActivityState(blocked);
      }
    }
    if (!m_lockHeld) {
      return LOCK_UNCHANGED;
    }
    bool expired = nowMs < m_lastRenewal ||
                   nowMs - m_lastRenewal > InputControlDefs::INPUT_LOCK_LEASE_MS;
    if (!expired && !viewOnly) {
      return LOCK_UNCHANGED;
    }
    releaseLock();
    m_port->sendInputLockState(false, InputControlDefs::LOCK_EXPIRED);
    return LOCK_EXPIRED;
  }

  // The session ends: its lock goes, nothing is sent. True when a lock was
  // released.
  bool close()
  {
    m_localActivityEnabled = false;
    if (!m_lockHeld) {
      return false;
    }
    releaseLock();
    return true;
  }

private:
  void releaseLock()
  {
    m_lockHeld = false;
    m_port->setLocalInputLock(false);
  }

  InputControlPort *m_port;
  bool m_localActivityEnabled;
  bool m_localActivityBlocked;
  bool m_lockHeld;
  unsigned long long m_lastRenewal;
};

#endif // __INPUTCONTROLSESSION_H__
