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

#ifndef _PASSWORD_PROMPT_BROKER_H_
#define _PASSWORD_PROMPT_BROKER_H_

#include <condition_variable>
#include <mutex>
#include <string>

namespace fsv {

// Overwrites the characters of text before clearing it, so the password does
// not stay in the freed buffer (volatile: the stores are not optimized away).
inline void wipeText(std::wstring *text)
{
  if (text->empty()) {
    return;
  }
  volatile wchar_t *chars = &(*text)[0];
  for (size_t i = 0; i < text->size(); i++) {
    chars[i] = L'\0';
  }
  text->clear();
}

// Hands a password request of the connection thread to the window thread and
// the answer back, without any window type (so it can be tested).
//
// The connection thread (RemoteViewerCore, through the VNC authentication
// handler) calls request(): it registers the request, lets the window thread
// know (notify, typically a PostMessage) and blocks until the window thread
// calls answer() or cancel(), or until close(). The window thread never
// blocks: it shows its prompt when it gets the notification and answers
// later from its own message loop.
//
// close() is for the end of the session view (tab or window closed, session
// ended, application exit): it cancels the request that is waiting and every
// later one at once, so the connection thread can never wait for a window
// that is gone. A cancel has the same result as the Cancel button.
class PasswordPromptBroker
{
public:
  enum Result
  {
    ACCEPTED,
    CANCELED
  };

  PasswordPromptBroker() : m_state(IDLE), m_serial(0), m_closed(false) {}
  ~PasswordPromptBroker() { wipeText(&m_password); }

  // Connection thread. notify(serial) tells the window thread that request
  // serial waits (it returns false when it could not, e.g. the window is
  // gone: the request is then canceled). Returns ACCEPTED with the password in
  // *password, or CANCELED (password untouched).
  template <class Notify>
  Result request(Notify notify, std::wstring *password)
  {
    std::unique_lock<std::mutex> lock(m_mutex);
    if (m_closed) {
      return CANCELED;
    }
    m_state = PENDING;
    unsigned serial = ++m_serial;
    lock.unlock();
    bool delivered = notify(serial);
    lock.lock();
    if (!delivered && m_state == PENDING && m_serial == serial) {
      m_state = CANCELED_STATE;
    }
    m_condition.wait(lock, [this] { return m_state != PENDING; });
    Result result = CANCELED;
    if (m_state == ANSWERED) {
      *password = m_password;
      wipeText(&m_password);
      result = ACCEPTED;
    }
    m_state = IDLE;
    return result;
  }

  // Window thread: true when request serial still waits for an answer (a
  // notification of a request already canceled is ignored).
  bool isPending(unsigned serial) const
  {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_state == PENDING && m_serial == serial;
  }

  // True when any request waits for an answer.
  bool isPending() const
  {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_state == PENDING;
  }

  // Window thread: answers the waiting request with password (Connect).
  // Returns false, keeping nothing, when no request waits.
  bool answer(const std::wstring &password)
  {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_state != PENDING) {
      return false;
    }
    m_password = password;
    m_state = ANSWERED;
    m_condition.notify_all();
    return true;
  }

  // Window thread: cancels the waiting request (Cancel, Esc). Returns false
  // when no request waits.
  bool cancel()
  {
    std::lock_guard<std::mutex> lock(m_mutex);
    return cancelLocked();
  }

  // The prompt can no longer be shown: cancels the waiting request and every
  // later one. Safe to call more than once and from any thread.
  void close()
  {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_closed = true;
    cancelLocked();
  }

  bool isClosed() const
  {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_closed;
  }

private:
  PasswordPromptBroker(const PasswordPromptBroker &);
  PasswordPromptBroker &operator=(const PasswordPromptBroker &);

  enum State
  {
    IDLE,
    PENDING,
    ANSWERED,
    CANCELED_STATE
  };

  bool cancelLocked()
  {
    if (m_state != PENDING) {
      return false;
    }
    m_state = CANCELED_STATE;
    m_condition.notify_all();
    return true;
  }

  mutable std::mutex m_mutex;
  std::condition_variable m_condition;
  State m_state;
  unsigned m_serial;
  bool m_closed;
  std::wstring m_password;
};

}

#endif
