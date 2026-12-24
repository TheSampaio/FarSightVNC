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
// Added for FarSightVNC on 2026-12-24: the server side of the input control,
// InputControlSession against a fake desktop and connection, and the counted
// lock of the shared desktop (LocalInputLockCount). The fake records what
// the real InputControlExchange would do: lock or release the physical input
// and send the two server messages.
//

#include "desktop/LocalInputLockCount.h"
#include "rfb-sconn/InputControlSession.h"

#include <string>
#include <vector>

namespace {

// The desktop shared by the sessions (the lock count of DesktopBaseImpl) and
// the messages sent to one viewer.
struct FakeDesktop
{
  FakeDesktop() : localUserActive(false), locked(false), lockChanges(0) {}

  void setLock(bool acquire)
  {
    bool change = acquire ? count.acquire() : count.release();
    if (change) {
      locked = acquire;
      lockChanges++;
    }
  }

  bool localUserActive;
  LocalInputLockCount count;
  bool locked;
  int lockChanges;
};

class FakePort : public InputControlPort
{
public:
  explicit FakePort(FakeDesktop *desktop) : m_desktop(desktop), acquires(0), releases(0) {}

  virtual bool isRemoteInputBlockedByLocalUser() { return m_desktop->localUserActive; }
  virtual void setLocalInputLock(bool acquire)
  {
    (acquire ? acquires : releases)++;
    m_desktop->setLock(acquire);
  }
  virtual void sendLocalActivityState(bool blocked)
  {
    sent.push_back(blocked ? "activity:1" : "activity:0");
  }
  virtual void sendInputLockState(bool locked, unsigned char reason)
  {
    std::string message = locked ? "lock:1:" : "lock:0:";
    message += static_cast<char>('0' + reason);
    sent.push_back(message);
  }

  std::string last() const { return sent.empty() ? std::string() : sent.back(); }

  std::vector<std::string> sent;
  int acquires;
  int releases;

private:
  FakeDesktop *m_desktop;
};

const unsigned long long LEASE = InputControlDefs::INPUT_LOCK_LEASE_MS;
const unsigned long long RENEW = InputControlDefs::INPUT_LOCK_RENEW_MS;

}

void testServerSession(void (*check)(bool, const char *))
{
  check(InputControlDefs::INPUT_LOCK_RENEW_MS * 2 < InputControlDefs::INPUT_LOCK_LEASE_MS,
        "a lock is renewed at least twice within its lease");

  // The lock count of the shared desktop.
  {
    LocalInputLockCount count;
    check(!count.isLocked() && !count.release(), "no lock: releasing does nothing");
    check(count.acquire() && count.isLocked(), "the first lock locks");
    check(!count.acquire() && count.count() == 2, "a second session adds a lock, no change");
    check(!count.release() && count.isLocked(), "one session gives back: still locked");
    check(count.release() && !count.isLocked(), "the last one releases");
    check(!count.release() && count.count() == 0, "a stray release never goes below zero");
  }

  // A session that never asks gets nothing: a stock TightVNC viewer sees no
  // message of the extension, whatever the local user does.
  {
    FakeDesktop desktop;
    FakePort port(&desktop);
    InputControlSession session(&port);
    session.tick(false, 1000);
    desktop.localUserActive = true;
    session.tick(false, 1500);
    desktop.localUserActive = false;
    session.tick(false, 2000);
    check(port.sent.empty(), "no message before the viewer asked");
    check(!session.close() && port.acquires == 0, "closing a session that asked nothing locks nothing");
  }

  // Local activity: the current state at once, then each change once.
  {
    FakeDesktop desktop;
    FakePort port(&desktop);
    InputControlSession session(&port);
    session.enableLocalActivity();
    check(port.sent.size() == 1 && port.last() == "activity:0", "enabling sends the current state");
    session.tick(false, 1000);
    check(port.sent.size() == 1, "no change, no message");
    desktop.localUserActive = true;
    session.tick(false, 1500);
    check(port.sent.size() == 2 && port.last() == "activity:1", "the local user starts: blocked");
    session.tick(false, 2000);
    check(port.sent.size() == 2, "still blocked: sent once");
    desktop.localUserActive = false;
    session.tick(false, 2500);
    check(port.sent.size() == 3 && port.last() == "activity:0", "released when the timeout passes");
    check(port.acquires == 0, "the notice never locks anything");

    FakeDesktop busy;
    busy.localUserActive = true;
    FakePort busyPort(&busy);
    InputControlSession late(&busyPort);
    late.enableLocalActivity();
    check(busyPort.last() == "activity:1", "a viewer that asks while the user is active is told at once");
  }

  // Lock and release on request.
  {
    FakeDesktop desktop;
    FakePort port(&desktop);
    InputControlSession session(&port);
    check(session.requestLock(true, false, 1000) == InputControlSession::LOCK_TAKEN,
          "a request locks");
    check(desktop.locked && port.last() == "lock:1:0", "the input is locked and the answer says so");
    check(session.requestLock(true, false, 1000 + RENEW) == InputControlSession::LOCK_RENEWED,
          "a renewal");
    check(port.acquires == 1 && desktop.count.count() == 1, "a renewal takes no second lock");
    check(session.tick(false, 1000 + RENEW + LEASE - 1) == InputControlSession::LOCK_UNCHANGED,
          "a renewed lock holds through its lease");
    check(session.requestLock(false, false, 30000) == InputControlSession::LOCK_RELEASED,
          "a request releases");
    check(!desktop.locked && port.last() == "lock:0:0", "released and answered");
    check(session.requestLock(false, false, 31000) == InputControlSession::LOCK_NOT_HELD &&
          port.releases == 1, "releasing twice releases once");
    check(port.last() == "lock:0:0", "a release without a lock is still answered");
    check(!session.close(), "nothing to release at the end");
  }

  // The lease: a viewer that stops renewing (gone without closing the
  // connection, frozen) loses its lock.
  {
    FakeDesktop desktop;
    FakePort port(&desktop);
    InputControlSession session(&port);
    session.requestLock(true, false, 1000);
    check(session.tick(false, 1000 + LEASE) == InputControlSession::LOCK_UNCHANGED,
          "within the lease the lock holds");
    check(session.tick(false, 1000 + LEASE + 1) == InputControlSession::LOCK_EXPIRED,
          "past the lease the lock goes");
    check(!desktop.locked && port.last() == "lock:0:2", "released by the server, and told so");
    check(session.tick(false, 99999) == InputControlSession::LOCK_UNCHANGED && port.releases == 1,
          "an expired lock is released once");

    // A clock that goes back never keeps a lock.
    InputControlSession back(&port);
    back.requestLock(true, false, 50000);
    check(back.tick(false, 40000) == InputControlSession::LOCK_EXPIRED && !desktop.locked,
          "a clock set back releases the lock");
  }

  // The session ends: the lock goes with it, nothing is sent any more.
  {
    FakeDesktop desktop;
    FakePort port(&desktop);
    InputControlSession session(&port);
    session.enableLocalActivity();
    session.requestLock(true, false, 1000);
    size_t sent = port.sent.size();
    check(session.close() && !desktop.locked, "a disconnect releases the lock");
    check(port.sent.size() == sent, "nothing is sent to a closed session");
    desktop.localUserActive = true;
    session.tick(false, 2000);
    check(port.sent.size() == sent, "no local activity report after the end");
    check(!session.close() && port.releases == 1, "closing twice releases once");
  }

  // View-only: a request to lock is refused; a session that becomes view-only
  // loses its lock.
  {
    FakeDesktop desktop;
    FakePort port(&desktop);
    InputControlSession session(&port);
    check(session.requestLock(true, true, 1000) == InputControlSession::LOCK_REFUSED,
          "a view-only session may not lock");
    check(!desktop.locked && port.acquires == 0 && port.last() == "lock:0:1", "refused and told so");
    session.requestLock(true, false, 2000);
    check(session.tick(true, 2500) == InputControlSession::LOCK_EXPIRED && !desktop.locked,
          "a session that turns view-only loses its lock");
    check(port.last() == "lock:0:2", "and is told so");
    session.requestLock(true, false, 3000);
    check(session.requestLock(true, true, 3500) == InputControlSession::LOCK_REFUSED &&
          !desktop.locked, "a request from a now view-only session releases its lock");
  }

  // Two sessions on one desktop: the input stays locked until both let go,
  // and each session releases only its own lock.
  {
    FakeDesktop desktop;
    FakePort first(&desktop);
    FakePort second(&desktop);
    InputControlSession a(&first);
    InputControlSession b(&second);
    a.requestLock(true, false, 1000);
    b.requestLock(true, false, 1000);
    check(desktop.locked && desktop.lockChanges == 1, "two locks lock once");
    a.close();
    check(desktop.locked, "the other session still holds the input");
    b.requestLock(false, false, 2000);
    check(!desktop.locked && desktop.lockChanges == 2, "the last release unlocks");
    a.requestLock(false, false, 3000);
    check(desktop.count.count() == 0 && !desktop.locked, "a stray release does not unbalance the count");
  }
}
