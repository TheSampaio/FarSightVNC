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

// Tests of the password prompt hand-off between the connection thread and
// the window thread (tvnviewer/PasswordPromptBroker.h): Connect, Cancel, a
// window that is gone, the session view closing while the prompt waits, stale
// notifications, two sessions at once and the wiping of the password. Real
// threads, no window; every wait has a time limit so a broken broker fails
// instead of hanging the run.

#include "viewer-security-test/SecurityTestHarness.h"
#include "tvnviewer/PasswordPromptBroker.h"

#include <atomic>
#include <chrono>
#include <future>
#include <string>
#include <thread>

namespace {

using fsv::PasswordPromptBroker;

const std::chrono::seconds kLimit(5);

// One request on its own thread (the connection thread). The notification is
// what the window thread would receive (the serial of the request).
struct PendingRequest
{
  std::promise<unsigned> notified;
  std::future<PasswordPromptBroker::Result> result;
  std::wstring password;
  std::atomic<int> notifications;

  PendingRequest() : password(L"untouched"), notifications(0) {}

  void start(PasswordPromptBroker *broker, bool deliver = true)
  {
    result = std::async(std::launch::async, [this, broker, deliver]() {
      return broker->request([this, deliver](unsigned serial) {
        notifications++;
        notified.set_value(serial);
        return deliver;
      }, &password);
    });
  }

  // Serial of the notification, or 0 when none came in time.
  unsigned waitNotified()
  {
    std::future<unsigned> serial = notified.get_future();
    if (serial.wait_for(kLimit) != std::future_status::ready) {
      return 0;
    }
    return serial.get();
  }

  bool finished() { return result.wait_for(kLimit) == std::future_status::ready; }
};

void testConnect(SecurityTest::Counters &counters)
{
  PasswordPromptBroker broker;
  PendingRequest request;
  request.start(&broker);
  unsigned serial = request.waitNotified();
  counters.check(serial != 0, "prompt: the window thread is notified of the request");
  counters.check(broker.isPending(serial), "prompt: the notified request waits for an answer");
  counters.check(broker.isPending(), "prompt: a request is pending");
  counters.check(broker.answer(L"s3cr\x00E9t"), "prompt: Connect answers the waiting request");
  bool done = request.finished();
  counters.check(done, "prompt: Connect unblocks the connection thread");
  if (!done) {
    broker.close();
    return;
  }
  counters.check(request.result.get() == PasswordPromptBroker::ACCEPTED, "prompt: Connect is accepted");
  counters.check(request.password == L"s3cr\x00E9t", "prompt: the typed password reaches the connection thread");
  counters.check(!broker.isPending(), "prompt: nothing pending after Connect");
  counters.check(!broker.isPending(serial), "prompt: an answered request is no longer pending");
  counters.check(!broker.answer(L"again"), "prompt: a second Connect has nothing to answer");
  counters.check(!broker.cancel(), "prompt: Cancel after Connect has nothing to cancel");
  counters.check(request.notifications == 1, "prompt: one notification per request");
}

void testCancel(SecurityTest::Counters &counters)
{
  PasswordPromptBroker broker;
  PendingRequest request;
  request.start(&broker);
  unsigned serial = request.waitNotified();
  counters.check(broker.isPending(serial), "cancel: the request waits");
  counters.check(broker.cancel(), "cancel: Cancel cancels the waiting request");
  bool done = request.finished();
  counters.check(done, "cancel: Cancel unblocks the connection thread");
  if (!done) {
    broker.close();
    return;
  }
  counters.check(request.result.get() == PasswordPromptBroker::CANCELED, "cancel: the result is Cancel");
  counters.check(request.password == L"untouched", "cancel: the password is left untouched");
  counters.check(!broker.isPending(serial), "cancel: a stale notification is ignored afterwards");
  counters.check(!broker.answer(L"late"), "cancel: a late Connect answers nothing");
  counters.check(!broker.isClosed(), "cancel: Cancel does not close the broker");

  // The same session asks again (a later request of the connection): a new
  // serial, the old notification stays stale.
  PendingRequest again;
  again.start(&broker);
  unsigned second = again.waitNotified();
  counters.check(second != 0 && second != serial, "cancel: a new request has a new serial");
  counters.check(!broker.isPending(serial) && broker.isPending(second),
                 "cancel: only the new request is pending");
  broker.answer(L"pw");
  counters.check(again.finished() && again.result.get() == PasswordPromptBroker::ACCEPTED,
                 "cancel: the new request is answered normally");
}

void testWindowGone(SecurityTest::Counters &counters)
{
  // The notification cannot be delivered (the window is destroyed): the
  // request is canceled at once instead of waiting forever.
  PasswordPromptBroker broker;
  PendingRequest request;
  request.start(&broker, false);
  request.waitNotified();
  bool done = request.finished();
  counters.check(done, "gone: an undelivered notification never blocks");
  if (!done) {
    broker.close();
    return;
  }
  counters.check(request.result.get() == PasswordPromptBroker::CANCELED,
                 "gone: an undelivered notification is a Cancel");
  counters.check(!broker.isPending(), "gone: nothing stays pending");
}

void testCloseWhileWaiting(SecurityTest::Counters &counters)
{
  // The tab or the window is closed (or the application exits) while the
  // prompt is shown: the connection thread gets Cancel, as with the button.
  PasswordPromptBroker broker;
  PendingRequest request;
  request.start(&broker);
  unsigned serial = request.waitNotified();
  counters.check(broker.isPending(serial), "close: the request waits");
  std::thread closer([&broker]() { broker.close(); });
  closer.join();
  bool done = request.finished();
  counters.check(done, "close: closing the session view unblocks the connection thread");
  if (!done) {
    return;
  }
  counters.check(request.result.get() == PasswordPromptBroker::CANCELED, "close: the result is Cancel");
  counters.check(broker.isClosed(), "close: the broker is closed");
  counters.check(!broker.answer(L"late"), "close: a Connect after close answers nothing");

  // A request after close is canceled without notifying a window that is gone.
  std::wstring password(L"untouched");
  int notifications = 0;
  PasswordPromptBroker::Result result = broker.request([&notifications](unsigned) {
    notifications++;
    return true;
  }, &password);
  counters.check(result == PasswordPromptBroker::CANCELED, "close: a later request is canceled at once");
  counters.check(notifications == 0, "close: a later request notifies nobody");
  counters.check(password == L"untouched", "close: a later request leaves the password untouched");
  broker.close();
  counters.check(broker.isClosed(), "close: closing twice is harmless");
}

void testCloseBeforeNotify(SecurityTest::Counters &counters)
{
  // The window goes away between the request and its notification.
  PasswordPromptBroker broker;
  std::wstring password(L"untouched");
  PasswordPromptBroker::Result result = broker.request([&broker](unsigned) {
    broker.close();
    return true;
  }, &password);
  counters.check(result == PasswordPromptBroker::CANCELED, "race: close before the notification is a Cancel");
  counters.check(password == L"untouched", "race: the password is left untouched");
}

void testTwoSessions(SecurityTest::Counters &counters)
{
  // Two tabs prompt at once: each session has its own broker and answer.
  PasswordPromptBroker first;
  PasswordPromptBroker second;
  PendingRequest a;
  PendingRequest b;
  a.start(&first);
  b.start(&second);
  unsigned serialA = a.waitNotified();
  unsigned serialB = b.waitNotified();
  counters.check(first.isPending(serialA) && second.isPending(serialB), "tabs: both prompts wait");
  counters.check(second.cancel(), "tabs: Cancel in the second tab");
  counters.check(b.finished() && b.result.get() == PasswordPromptBroker::CANCELED,
                 "tabs: the second session is canceled");
  counters.check(first.isPending(serialA), "tabs: the first prompt still waits");
  counters.check(first.answer(L"one"), "tabs: Connect in the first tab");
  counters.check(a.finished() && a.result.get() == PasswordPromptBroker::ACCEPTED && a.password == L"one",
                 "tabs: the first session gets its own password");
}

void testWipe(SecurityTest::Counters &counters)
{
  std::wstring text(L"password");
  const wchar_t *buffer = text.c_str();
  size_t length = text.size();
  fsv::wipeText(&text);
  counters.check(text.empty(), "wipe: the text is cleared");
  bool zeroed = true;
  // clear() keeps the buffer (the capacity), so its old characters can be
  // checked: they must all be overwritten.
  for (size_t i = 0; i < length; i++) {
    if (buffer[i] != L'\0') {
      zeroed = false;
    }
  }
  counters.check(zeroed, "wipe: the old characters are overwritten");
  std::wstring empty;
  fsv::wipeText(&empty);
  counters.check(empty.empty(), "wipe: an empty text stays empty");
}

} // namespace

void runPasswordPromptTests(int *passed, int *failed)
{
  SecurityTest::Counters counters(passed, failed);
  testConnect(counters);
  testCancel(counters);
  testWindowGone(counters);
  testCloseWhileWaiting(counters);
  testCloseBeforeNotify(counters);
  testTwoSessions(counters);
  testWipe(counters);
}
