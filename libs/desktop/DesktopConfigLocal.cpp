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

#include "DesktopConfigLocal.h"
#include "server-config/Configurator.h"
#include "desktop/WindowsInputBlocker.h"
#include "thread/AutoLock.h"

// Modified for FarSightVNC on 2026-12-24: the locks of the viewers ("Block
// user input") join the "block local input" setting.

DesktopConfigLocal::DesktopConfigLocal(LogWriter *log)
: m_settingBlocksInput(false),
  m_viewerLock(false)
{
  m_inputBlocker = new WindowsInputBlocker(log);
}

DesktopConfigLocal::~DesktopConfigLocal()
{
  delete m_inputBlocker;
}

void DesktopConfigLocal::updateByNewSettings()
{
  ServerConfig *srvConf = Configurator::getInstance()->getServerConfig();
  {
    AutoLock al(&m_hardBlockingMutex);
    m_settingBlocksInput = srvConf->isBlockingLocalInput();
    applyHardBlocking();
  }

  bool softBlocking = srvConf->isLocalInputPriorityEnabled();
  unsigned int interval = srvConf->getLocalInputPriorityTimeout() * 1000;
  m_inputBlocker->setSoftKeyboardBlocking(softBlocking, interval);
  m_inputBlocker->setSoftMouseBlocking(softBlocking, interval);
}

void DesktopConfigLocal::setViewerLock(bool locked)
{
  AutoLock al(&m_hardBlockingMutex);
  m_viewerLock = locked;
  applyHardBlocking();
}

void DesktopConfigLocal::applyHardBlocking()
{
  bool hardBlocking = m_settingBlocksInput || m_viewerLock;
  m_inputBlocker->setKeyboardBlocking(hardBlocking);
  m_inputBlocker->setMouseBlocking(hardBlocking);
}

bool DesktopConfigLocal::isRemoteInputAllowed()
{
  return m_inputBlocker->isRemoteInputAllowed();
}

DateTime DesktopConfigLocal::getLastInputTime() const
{
  return m_inputBlocker->getLastInputTime();
}

void DesktopConfigLocal::correctLastTime(DateTime newTime)
{
  m_inputBlocker->correctLastTime(newTime);
}
