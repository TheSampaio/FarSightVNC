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
// Added for FarSightVNC on 2026-12-30: privacy mode of one viewer session.
//

#ifndef __PRIVACYSESSION_H__
#define __PRIVACYSESSION_H__

#include "rfb/MsgDefs.h"

// What the privacy mode of a session needs from the server: the desktop (the
// black screen, the lock of the physical input) and the connection.
// PrivacyExchange implements it; the tests use a fake.
class PrivacyPort
{
public:
  // Desktop::setPrivacyMode(): PrivacyDefs::PRIVACY_ANSWER or a refusal.
  virtual unsigned char setPrivacyMode(bool acquire) = 0;
  // Desktop::setLocalInputLock().
  virtual void setLocalInputLock(bool acquire) = 0;
  virtual void sendPrivacyState(bool on, unsigned char reason) = 0;

protected:
  ~PrivacyPort() {}
};

// The decisions of the privacy mode of one session (wire format in
// rfb/MsgDefs.h, PrivacyDefs), with no thread, socket or window of its own
// so that they can be tested. The caller serializes the calls.
//
// The rules that keep a TightVNC viewer and the user of the machine safe:
//  - nothing is sent before the viewer asked: PRIVACY_STATE only in answer
//    to (or after) a PRIVACY_REQUEST;
//  - while a session holds privacy mode it also holds a lock of the physical
//    keyboard and mouse: nobody acts blindly on a black screen;
//  - a session holds it at most once, and gives it back with the session
//    (close()), with a request to end it, when it is not renewed for
//    PRIVACY_LEASE_MS, and when the session becomes view-only.
class PrivacySession
{
public:
  enum Outcome
  {
    PRIVACY_TAKEN,      // the screen is black for this session
    PRIVACY_RENEWED,    // a request to blank while already blank
    PRIVACY_RELEASED,   // the session ended its privacy mode
    PRIVACY_NOT_HELD,   // a request to end without privacy mode: nothing to do
    PRIVACY_VIEW_ONLY,  // a request from a view-only session: refused
    PRIVACY_REFUSED,    // the desktop refused (lastRefusal() tells why)
    PRIVACY_EXPIRED,    // tick(): the server ended it by itself
    PRIVACY_UNCHANGED   // tick(): nothing happened
  };

  explicit PrivacySession(PrivacyPort *port)
  : m_port(port),
    m_held(false),
    m_lastRenewal(0),
    m_lastRefusal(PrivacyDefs::PRIVACY_ANSWER)
  {
  }

  bool holds() const { return m_held; }
  unsigned char lastRefusal() const { return m_lastRefusal; }

  // PRIVACY_REQUEST. Every request is answered with the state.
  Outcome request(bool on, bool viewOnly, unsigned long long nowMs)
  {
    if (on) {
      if (viewOnly) {
        if (m_held) {
          release();
        }
        m_port->sendPrivacyState(false, PrivacyDefs::PRIVACY_REFUSED);
        return PRIVACY_VIEW_ONLY;
      }
      if (m_held) {
        m_lastRenewal = nowMs;
        m_port->sendPrivacyState(true, PrivacyDefs::PRIVACY_ANSWER);
        return PRIVACY_RENEWED;
      }
      unsigned char result = m_port->setPrivacyMode(true);
      if (result != PrivacyDefs::PRIVACY_ANSWER) {
        m_lastRefusal = result;
        m_port->sendPrivacyState(false, result);
        return PRIVACY_REFUSED;
      }
      m_held = true;
      m_lastRenewal = nowMs;
      m_port->setLocalInputLock(true);
      m_port->sendPrivacyState(true, PrivacyDefs::PRIVACY_ANSWER);
      return PRIVACY_TAKEN;
    }
    Outcome outcome = PRIVACY_NOT_HELD;
    if (m_held) {
      release();
      outcome = PRIVACY_RELEASED;
    }
    m_port->sendPrivacyState(false, PrivacyDefs::PRIVACY_ANSWER);
    return outcome;
  }

  // Called about twice a second: ends privacy mode when it was not renewed
  // or the session became view-only.
  Outcome tick(bool viewOnly, unsigned long long nowMs)
  {
    if (!m_held) {
      return PRIVACY_UNCHANGED;
    }
    bool expired = nowMs < m_lastRenewal ||
                   nowMs - m_lastRenewal > PrivacyDefs::PRIVACY_LEASE_MS;
    if (!expired && !viewOnly) {
      return PRIVACY_UNCHANGED;
    }
    release();
    m_port->sendPrivacyState(false, PrivacyDefs::PRIVACY_EXPIRED);
    return PRIVACY_EXPIRED;
  }

  // The session ends: privacy mode goes, nothing is sent. True when it was
  // held.
  bool close()
  {
    if (!m_held) {
      return false;
    }
    release();
    return true;
  }

private:
  void release()
  {
    m_held = false;
    // The screen comes back first, then the keyboard and mouse.
    m_port->setPrivacyMode(false);
    m_port->setLocalInputLock(false);
  }

  PrivacyPort *m_port;
  bool m_held;
  unsigned long long m_lastRenewal;
  unsigned char m_lastRefusal;
};

#endif // __PRIVACYSESSION_H__
