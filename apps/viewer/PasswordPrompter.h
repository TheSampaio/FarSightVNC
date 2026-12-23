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

#ifndef _PASSWORD_PROMPTER_H_
#define _PASSWORD_PROMPTER_H_

#include "util/StringStorage.h"

// Asks the user for the VNC password somewhere else than the classic modal
// dialog (the password panel of the session tab, ViewerWindow).
class PasswordPrompter
{
public:
  enum Answer
  {
    // The prompt cannot be shown here: the caller uses the classic dialog.
    PROMPT_UNAVAILABLE,
    PROMPT_ACCEPTED,
    PROMPT_CANCELED
  };

  virtual ~PasswordPrompter() {}

  // Called on the connection thread; blocks until the user answers or the
  // prompt goes away (a cancel). *password receives the password when the
  // answer is PROMPT_ACCEPTED and is untouched otherwise.
  virtual Answer promptPassword(StringStorage *password) = 0;
};

#endif
