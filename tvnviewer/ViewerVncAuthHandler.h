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
// Modified for FarSightVNC on 2026-12-05: the password is asked by a PasswordPrompter (the panel of the session tab) when there is one.
//

#ifndef __VIEWERVNCAUTHHANDLER_H__
#define __VIEWERVNCAUTHHANDLER_H__

#include "viewer-core/VncAuthenticationHandler.h"
#include "ConnectionData.h"
#include "PasswordPrompter.h"

class ViewerVncAuthHandler : public VncAuthenticationHandler
{
public:
  // prompter (optional) asks for the password; without it, or when it
  // cannot show its prompt, the classic modal dialog does.
  ViewerVncAuthHandler(ConnectionData *connectionData, PasswordPrompter *prompter = 0);
  virtual ~ViewerVncAuthHandler();

private:
  virtual void getPassword(StringStorage *passString);

  ConnectionData *m_connectionData;
  PasswordPrompter *m_prompter;
};

#endif // __VIEWERVNCAUTHHANDLER_H__
