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
// Added for FarSightVNC on 2026-12-30: the decisions of the privacy mode of a
// server session (rfb-sconn/PrivacySession.h) against a fake desktop, and the
// counted holds of the desktop (desktop/LocalInputLockCount.h).
//

#include "desktop/LocalInputLockCount.h"
#include "rfb-sconn/PrivacySession.h"

#include <string>
#include <vector>

namespace {

class FakePort : public PrivacyPort
{
public:
  FakePort() : privacy(0), locks(0), answer(PrivacyDefs::PRIVACY_ANSWER), sent(0) {}

  virtual unsigned char setPrivacyMode(bool acquire)
  {
    if (acquire) {
      if (answer != PrivacyDefs::PRIVACY_ANSWER) {
        return answer;
      }
      privacy++;
    } else {
      privacy--;
    }
    events += acquire ? "P" : "p";
    return PrivacyDefs::PRIVACY_ANSWER;
  }
  virtual void setLocalInputLock(bool acquire)
  {
    locks += acquire ? 1 : -1;
    events += acquire ? "L" : "l";
  }
  virtual void sendPrivacyState(bool on, unsigned char reason)
  {
    lastOn = on;
    lastReason = reason;
    sent++;
  }

  int privacy;
  int locks;
  unsigned char answer;
  int sent;
  bool lastOn = false;
  unsigned char lastReason = 0xFF;
  std::string events;
};

}

void testPrivacySession(void (*check)(bool, const char *))
{
  {
    FakePort port;
    PrivacySession session(&port);
    check(session.tick(false, 1000) == PrivacySession::PRIVACY_UNCHANGED && port.sent == 0,
          "privacy: nothing is sent before a request");
    check(!session.close() && port.privacy == 0, "privacy: close() without a hold does nothing");
  }
  {
    FakePort port;
    PrivacySession session(&port);
    check(session.request(true, false, 1000) == PrivacySession::PRIVACY_TAKEN,
          "privacy: a request blanks the screen");
    check(port.privacy == 1 && port.locks == 1 && port.events == "PL",
          "privacy: the black screen comes first, then the local input lock");
    check(port.lastOn && port.lastReason == PrivacyDefs::PRIVACY_ANSWER, "privacy: the state answers");
    check(session.request(true, false, 5000) == PrivacySession::PRIVACY_RENEWED &&
          port.privacy == 1 && port.locks == 1, "privacy: a renewal holds once");
    check(session.tick(false, 5000 + PrivacyDefs::PRIVACY_LEASE_MS) ==
          PrivacySession::PRIVACY_UNCHANGED, "privacy: within the lease nothing changes");
    check(session.tick(false, 5001 + PrivacyDefs::PRIVACY_LEASE_MS) ==
          PrivacySession::PRIVACY_EXPIRED, "privacy: without renewal the lease expires");
    check(port.privacy == 0 && port.locks == 0 && port.events == "PLpl",
          "privacy: expiry shows the screen, then unlocks the input");
    check(!port.lastOn && port.lastReason == PrivacyDefs::PRIVACY_EXPIRED,
          "privacy: the viewer is told it expired");
  }
  {
    FakePort port;
    PrivacySession session(&port);
    session.request(true, false, 0);
    check(session.request(false, false, 10) == PrivacySession::PRIVACY_RELEASED &&
          port.privacy == 0 && port.locks == 0, "privacy: a request to end releases both");
    check(session.request(false, false, 20) == PrivacySession::PRIVACY_NOT_HELD &&
          port.privacy == 0 && !port.lastOn, "privacy: ending without a hold only answers");
  }
  {
    FakePort port;
    PrivacySession session(&port);
    check(session.request(true, true, 0) == PrivacySession::PRIVACY_VIEW_ONLY &&
          port.privacy == 0 && port.locks == 0 && port.lastReason == PrivacyDefs::PRIVACY_REFUSED,
          "privacy: a view-only session is refused");
    session.request(true, false, 0);
    check(session.tick(true, 10) == PrivacySession::PRIVACY_EXPIRED && port.privacy == 0 &&
          port.locks == 0, "privacy: a session that becomes view-only loses it");
  }
  {
    FakePort port;
    port.answer = PrivacyDefs::PRIVACY_UNSUPPORTED_OS;
    PrivacySession session(&port);
    check(session.request(true, false, 0) == PrivacySession::PRIVACY_REFUSED &&
          session.lastRefusal() == PrivacyDefs::PRIVACY_UNSUPPORTED_OS,
          "privacy: a refusal of the desktop is reported");
    check(!port.lastOn && port.lastReason == PrivacyDefs::PRIVACY_UNSUPPORTED_OS &&
          port.locks == 0 && !session.holds(), "privacy: a refused request locks nothing");
    port.answer = PrivacyDefs::PRIVACY_UNSUPPORTED_CAPTURE;
    session.request(true, false, 0);
    check(port.lastReason == PrivacyDefs::PRIVACY_UNSUPPORTED_CAPTURE,
          "privacy: the capture path refusal is reported");
  }
  {
    FakePort port;
    PrivacySession session(&port);
    session.request(true, false, 0);
    int sent = port.sent;
    check(session.close() && port.privacy == 0 && port.locks == 0 && port.sent == sent,
          "privacy: the end of the session releases both and sends nothing");
  }
  {
    // Two sessions share the desktop: the screen stays black until the last
    // one lets go.
    LocalInputLockCount holds;
    check(holds.acquire() && !holds.acquire() && holds.count() == 2, "holds: counted");
    check(!holds.release() && holds.release() && !holds.isLocked(), "holds: the last one releases");
    check(!holds.release(), "holds: an extra release changes nothing");
  }
}
