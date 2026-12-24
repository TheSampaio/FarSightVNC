// Copyright (C) 2009,2010,2011,2012 GlavSoft LLC.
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

#ifndef __DESKTOPCONFIGLOCAL_H__
#define __DESKTOPCONFIGLOCAL_H__

#include "InputBlocker.h"
#include "log-writer/LogWriter.h"
#include "thread/LocalMutex.h"

class DesktopConfigLocal
{
public:
  DesktopConfigLocal(LogWriter *log);
  virtual ~DesktopConfigLocal();

  virtual void updateByNewSettings();
  // Modified for FarSightVNC on 2026-12-24: the physical keyboard and mouse
  // are locked while a viewer holds a lock ("Block user input"), on top of
  // the "block local input" setting; either one locks them.
  virtual void setViewerLock(bool locked);

  virtual bool isRemoteInputAllowed();
  virtual DateTime getLastInputTime() const;
  virtual void correctLastTime(DateTime newTime);

private:
  // Applies the hard blocking: the setting or a lock of a viewer.
  void applyHardBlocking();

  InputBlocker *m_inputBlocker;
  LocalMutex m_hardBlockingMutex;
  bool m_settingBlocksInput;
  bool m_viewerLock;
};

#endif // __DESKTOPCONFIGLOCAL_H__
