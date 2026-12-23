// Copyright (C) 2013 GlavSoft LLC.
// All rights reserved.
//
//-------------------------------------------------------------------------
// This file is part of the TightVNC software.  Please visit our Web site:
//
//                       http://www.tightvnc.com/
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
//-------------------------------------------------------------------------
//
// Modified for FarSightVNC on 2026-12-05: the password panel of the session tab (PasswordPrompter) replaces the modal dialog when it can be shown; same results.
// Modified for FarSightVNC on 2026-12-05: the password dialog shows the address as "host:port".
//

#include "ViewerVncAuthHandler.h"
#include "AuthenticationDialog.h"

ViewerVncAuthHandler::ViewerVncAuthHandler(ConnectionData *connectionData,
                                           PasswordPrompter *prompter)
: m_connectionData(connectionData),
  m_prompter(prompter)
{
}

ViewerVncAuthHandler::~ViewerVncAuthHandler()
{
}

void ViewerVncAuthHandler::getPassword(StringStorage *passString)
{
  // get password from ConnectionData or User Interface
  if (!m_connectionData->isSetPassword()) {
    // The panel of the session tab when it can be shown (this thread waits
    // for the answer of the window thread), else the classic modal dialog.
    // Connect and Cancel mean the same either way.
    PasswordPrompter::Answer answer = PasswordPrompter::PROMPT_UNAVAILABLE;
    if (m_prompter != 0) {
      StringStorage password;
      answer = m_prompter->promptPassword(&password);
      if (answer == PasswordPrompter::PROMPT_ACCEPTED) {
        m_connectionData->setPlainPassword(&password);
      }
    }
    if (answer == PasswordPrompter::PROMPT_CANCELED) {
      throw AuthCanceledException();
    }
    if (answer == PasswordPrompter::PROMPT_UNAVAILABLE) {
      AuthenticationDialog authDialog;
      StringStorage hostname = m_connectionData->getDisplayHost();
      authDialog.setHostName(&hostname);
      if (authDialog.showModal()) {
        m_connectionData->setPlainPassword(authDialog.getPassword());
      } else {
        throw AuthCanceledException();
      }
    }
  }
  *passString = m_connectionData->getPlainPassword();
}
