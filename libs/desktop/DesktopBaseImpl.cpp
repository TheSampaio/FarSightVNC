// Copyright (C) 2011,2012 GlavSoft LLC.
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

// Modified for FarSightVNC on 2026-11-16: clipboard file paste.
// Modified for FarSightVNC on 2026-12-24: input control (local user activity
// and the "Block user input" locks of the viewers).

#include "DesktopBaseImpl.h"
#include "util/BrokenHandleException.h"
// Modified for FarSightVNC on 2026-12-30: chat with the user of this machine.
#include "thread/AutoLock.h"
#include "rfb/MsgDefs.h"
#include <algorithm>

DesktopBaseImpl::DesktopBaseImpl(ClipboardListener *extClipListener,
                       UpdateSendingListener *extUpdSendingListener,
                       AbnormDeskTermListener *extDeskTermListener,
                       LogWriter *log)
: m_extUpdSendingListener(extUpdSendingListener),
  m_extDeskTermListener(extDeskTermListener),
  m_extClipListener(extClipListener),
  m_userInput(0),
  m_updateHandler(0),
  m_log(log)
{
}

DesktopBaseImpl::~DesktopBaseImpl()
{
}

void DesktopBaseImpl::getCurrentUserInfo(StringStorage *desktopName,
                                    StringStorage *userName)
{
  _ASSERT(m_userInput != 0);
  _ASSERT(m_extDeskTermListener != 0);
  m_log->info(_T("get current user information"));
  try {
    m_userInput->getCurrentUserInfo(desktopName, userName);
  } catch (Exception &e) {
	m_log->error(_T("Exception in DesktopBaseImpl::getCurrentUserInfo: %s"), e.getMessage());
    m_extDeskTermListener->onAbnormalDesktopTerminate();
  }
}

void DesktopBaseImpl::getFrameBufferProperties(Dimension *dim, PixelFormat *pf)
{
  _ASSERT(m_updateHandler != 0);
  _ASSERT(m_extDeskTermListener != 0);
  m_log->debug(_T("get frame buffer properties"));
  try {
    m_updateHandler->getFrameBufferProp(dim, pf);
  } catch (Exception &e) {
	m_log->error(_T("Exception in DesktopBaseImpl::getFrameBufferProperties: %s"), e.getMessage());
    m_extDeskTermListener->onAbnormalDesktopTerminate();
  }
}

void DesktopBaseImpl::getPrimaryDesktopCoords(Rect *rect)
{
  _ASSERT(m_userInput != 0);
  _ASSERT(m_extDeskTermListener != 0);
  m_log->info(_T("get primary desktop coordinates"));
  try {
    m_userInput->getPrimaryDisplayCoords(rect);
  } catch (Exception &e) {
	m_log->error(_T("Exception in DesktopBaseImpl::getPrimaryDesktopCoords: %s"), e.getMessage());
    m_extDeskTermListener->onAbnormalDesktopTerminate();
  }
}

void DesktopBaseImpl::getDisplayNumberCoords(Rect *rect,
                                        unsigned char dispNumber)
{
  _ASSERT(m_userInput != 0);
  _ASSERT(m_extDeskTermListener != 0);
  m_log->info(_T("get the %u display coordinates"), (unsigned int) dispNumber);
  try {
    m_userInput->getDisplayNumberCoords(rect, dispNumber);
  } catch (Exception &e) {
  	m_log->error(_T("Exception in DesktopBaseImpl::getDisplayNumberCoords: %s"), e.getMessage());
    m_extDeskTermListener->onAbnormalDesktopTerminate();
  }
}

std::vector<Rect> DesktopBaseImpl::getDisplaysCoords()
{
  _ASSERT(m_userInput != 0);
  _ASSERT(m_extDeskTermListener != 0);
  m_log->info(_T("get the displays coordinates"));
  try {
    return m_userInput->getDisplaysCoords();
  }
  catch (Exception &e) {
    m_log->error(_T("Exception in DesktopBaseImpl::getDisplayCoords: %s"), e.getMessage());
    m_extDeskTermListener->onAbnormalDesktopTerminate();
  }
  return std::vector<Rect>();
}


void DesktopBaseImpl::getNormalizedRect(Rect *rect)
{
  _ASSERT(m_userInput != 0);
  _ASSERT(m_extDeskTermListener != 0);
  m_log->info(_T("normilize a rect to frame buffer coordinates"));
  try {
    m_userInput->getNormalizedRect(rect);
  } catch (Exception &e) {
	m_log->error(_T("Exception in DesktopBaseImpl::getNormalizedRect: %s"), e.getMessage());
    m_extDeskTermListener->onAbnormalDesktopTerminate();
  }
}

void DesktopBaseImpl::getWindowCoords(HWND hwnd, Rect *rect)
{
  _ASSERT(m_userInput != 0);
  _ASSERT(m_extDeskTermListener != 0);
  m_log->info(_T("get window coordinates"));
  try {
    m_userInput->getWindowCoords(hwnd, rect);
  } catch (BrokenHandleException &) {
    throw;
  } catch (Exception &e) {
	m_log->error(_T("Exception in DesktopBaseImpl::getWindowCoords: %s"), e.getMessage());
    m_extDeskTermListener->onAbnormalDesktopTerminate();
  }
}

HWND DesktopBaseImpl::getWindowHandleByName(const StringStorage *windowName)
{
  _ASSERT(m_userInput != 0);
  _ASSERT(m_extDeskTermListener != 0);
  m_log->info(_T("get a window handle by a window name"));
  try {
    return m_userInput->getWindowHandleByName(windowName);
  } catch (Exception &e) {
	m_log->error(_T("Exception in DesktopBaseImpl::getWindowHandleByName: %s"), e.getMessage());
    m_extDeskTermListener->onAbnormalDesktopTerminate();
  }
  return 0;
}

void DesktopBaseImpl::getApplicationRegion(unsigned int procId, Region *region)
{
  _ASSERT(m_userInput != 0);
  _ASSERT(m_extDeskTermListener != 0);
  m_log->info(_T("get application region"));
  try {
    m_userInput->getApplicationRegion(procId, region);
  } catch (Exception &e) {
	m_log->error(_T("Exception in DesktopBaseImpl::getApplicationRegion: %s"), e.getMessage());
    m_extDeskTermListener->onAbnormalDesktopTerminate();
  }
}

bool DesktopBaseImpl::isApplicationInFocus(unsigned int procId)
{
  _ASSERT(m_userInput != 0);
  _ASSERT(m_extDeskTermListener != 0);
  m_log->info(_T("checking if application is in focus"));
  try {
    return m_userInput->isApplicationInFocus(procId);
  } catch (Exception &e) {
	m_log->error(_T("Exception in DesktopBaseImpl::isApplicationInFocus %s"), e.getMessage());
    m_extDeskTermListener->onAbnormalDesktopTerminate();
  }
  return false;
}

bool DesktopBaseImpl::isRemoteInputAllowed()
{
  m_log->debug(_T("checking remote input allowing"));

  bool enabled = !Configurator::getInstance()->getServerConfig()->isBlockingRemoteInput();
  enabled = enabled && !isRemoteInputTempBlocked();
  return enabled;
}

void DesktopBaseImpl::setKeyboardEvent(UINT32 keySym, bool down)
{
  _ASSERT(m_userInput != 0);
  _ASSERT(m_extDeskTermListener != 0);

  m_log->info(_T("set keyboard event (keySym = %u, down = %d)"), keySym, (int)down);
  try {
    if (isRemoteInputAllowed()) {
      m_userInput->setKeyboardEvent(keySym, down);
    }
  } catch (Exception &e) {
    m_log->error(_T("setKeyboardEvent() crashed: %s"), e.getMessage());
    m_extDeskTermListener->onAbnormalDesktopTerminate();
  }
}

void DesktopBaseImpl::setMouseEvent(UINT16 x, UINT16 y, UINT8 buttonMask)
{
  _ASSERT(m_userInput != 0);
  _ASSERT(m_extDeskTermListener != 0);

  m_log->info(_T("set mouse event (x = %u, y = %u, mask = %u)"), (UINT32)x, (UINT32)y, (UINT32)buttonMask);
  Point point(x, y);
  try {
    if (isRemoteInputAllowed()) {
      m_userInput->setMouseEvent(point, buttonMask);
    }
  } catch (Exception &e) {
	m_log->error(_T("Exception in DesktopBaseImpl::setMouseEvent %s"), e.getMessage());
    m_extDeskTermListener->onAbnormalDesktopTerminate();
  }
}

void DesktopBaseImpl::setNewClipText(const StringStorage *newClipboard)
{
  _ASSERT(m_userInput != 0);
  _ASSERT(m_extDeskTermListener != 0);

  m_log->debug(_T("set new clipboard text, length: %d"), newClipboard->getLength());

  {
    AutoLock al(&m_storedClipCritSec);
    m_receivedClip = *newClipboard;
  }
  try {
    m_userInput->setNewClipboard(newClipboard);
  } catch (Exception &e) {
	  m_log->error(_T("Exception in DesktopBaseImpl::setNewClipText %s"), e.getMessage());
    m_extDeskTermListener->onAbnormalDesktopTerminate();
  }
}

void DesktopBaseImpl::getClipboardStagingRoot(StringStorage *root)
{
  _ASSERT(m_userInput != 0);

  root->setString(_T(""));
  try {
    m_userInput->getClipboardStagingRoot(root);
  } catch (Exception &e) {
    m_log->error(_T("Exception in DesktopBaseImpl::getClipboardStagingRoot %s"),
                 e.getMessage());
    root->setString(_T(""));
  }
}

void DesktopBaseImpl::setNewClipFiles(const StringStorage *root,
                                      const std::vector<StringStorage> *files)
{
  _ASSERT(m_userInput != 0);
  _ASSERT(m_extDeskTermListener != 0);

  m_log->debug(_T("set new clipboard file list of %d entries"),
               (int)files->size());

  try {
    m_userInput->setNewClipboardFiles(root, files);
  } catch (Exception &e) {
    m_log->error(_T("Exception in DesktopBaseImpl::setNewClipFiles %s"),
                 e.getMessage());
    m_extDeskTermListener->onAbnormalDesktopTerminate();
  }
}

bool DesktopBaseImpl::isRemoteInputBlockedByLocalUser()
{
  try {
    return isRemoteInputTempBlocked();
  } catch (Exception &e) {
    m_log->error(_T("Exception in DesktopBaseImpl::isRemoteInputBlockedByLocalUser %s"),
                 e.getMessage());
  }
  return false;
}

// Modified for FarSightVNC on 2026-12-30: chat of the viewers with the user
// of this machine.
void DesktopBaseImpl::addChatListener(LocalChatListener *listener)
{
  AutoLock al(&m_chatListenersMutex);
  if (std::find(m_chatListeners.begin(), m_chatListeners.end(), listener) == m_chatListeners.end()) {
    m_chatListeners.push_back(listener);
  }
  m_log->info(_T("Chat sessions: %u"), (unsigned int)m_chatListeners.size());
}

void DesktopBaseImpl::removeChatListener(LocalChatListener *listener)
{
  AutoLock al(&m_chatListenersMutex);
  std::vector<LocalChatListener *>::iterator it =
    std::find(m_chatListeners.begin(), m_chatListeners.end(), listener);
  if (it == m_chatListeners.end()) {
    return;
  }
  m_chatListeners.erase(it);
  m_log->info(_T("Chat sessions: %u"), (unsigned int)m_chatListeners.size());
  if (m_chatListeners.empty()) {
    // Nothing is kept once the last chat session has ended.
    try {
      applyChatReset();
    } catch (Exception &e) {
      m_log->error(_T("Exception in DesktopBaseImpl::removeChatListener %s"), e.getMessage());
    }
  }
}

void DesktopBaseImpl::showChatToLocalUser(const StringStorage *text)
{
  try {
    applyChatShow(text);
  } catch (Exception &e) {
    m_log->error(_T("Exception in DesktopBaseImpl::showChatToLocalUser %s"), e.getMessage());
  }
}

void DesktopBaseImpl::onLocalChatMessage(const StringStorage *text)
{
  AutoLock al(&m_chatListenersMutex);
  m_log->info(_T("The local user sent a chat message to %u session(s)"),
              (unsigned int)m_chatListeners.size());
  for (size_t i = 0; i < m_chatListeners.size(); i++) {
    m_chatListeners[i]->onLocalChatMessage(text);
  }
}

// Modified for FarSightVNC on 2026-12-30: privacy mode.
unsigned char DesktopBaseImpl::setPrivacyMode(bool acquire)
{
  AutoLock al(&m_privacyMutex);
  if (acquire) {
    if (!m_privacyHolds.isLocked()) {
      unsigned char result = PrivacyDefs::PRIVACY_FAILED;
      try {
        result = applyPrivacy(true);
      } catch (Exception &e) {
        m_log->error(_T("Exception in DesktopBaseImpl::setPrivacyMode %s"), e.getMessage());
      }
      if (result != PrivacyDefs::PRIVACY_ANSWER) {
        return result;
      }
    }
    m_privacyHolds.acquire();
    m_log->info(_T("Privacy mode holds: %u"), m_privacyHolds.count());
    return PrivacyDefs::PRIVACY_ANSWER;
  }
  if (m_privacyHolds.release()) {
    try {
      applyPrivacy(false);
    } catch (Exception &e) {
      m_log->error(_T("Exception in DesktopBaseImpl::setPrivacyMode %s"), e.getMessage());
    }
  }
  m_log->info(_T("Privacy mode holds: %u"), m_privacyHolds.count());
  return PrivacyDefs::PRIVACY_ANSWER;
}

void DesktopBaseImpl::setLocalInputLock(bool acquire)
{
  AutoLock al(&m_localInputLocksMutex);
  bool change = acquire ? m_localInputLocks.acquire() : m_localInputLocks.release();
  m_log->info(_T("Local input locks held by viewers: %u"), m_localInputLocks.count());
  if (!change) {
    return;
  }
  m_log->message(_T("The local keyboard and mouse are %s for the viewers"),
                 acquire ? _T("locked") : _T("released"));
  try {
    applyLocalInputLock(acquire);
  } catch (Exception &e) {
    m_log->error(_T("Exception in DesktopBaseImpl::setLocalInputLock %s"), e.getMessage());
  }
}

void DesktopBaseImpl::sendUpdate()
{
  _ASSERT(m_updateHandler != 0);
  _ASSERT(m_extDeskTermListener != 0);
  _ASSERT(m_extUpdSendingListener != 0);

  if (!m_extUpdSendingListener->isReadyToSend()) {
    m_log->detail(_T("nobody is ready for updates"));
    return;
  }
  UpdateContainer updCont;
  try {
    if (!m_fullReqRegion.isEmpty()) {
      m_log->detail(_T("set full update request to UpdateHandler"));
      m_updateHandler->setFullUpdateRequested(&m_fullReqRegion);
    }

    m_log->detail(_T("extracting updates from UpdateHandler"));
    m_updateHandler->extract(&updCont);
  } catch (Exception &e) {
    m_log->info(_T("WinDesktop::sendUpdate() failed with error:%s"),
               e.getMessage());
    m_extDeskTermListener->onAbnormalDesktopTerminate();
  }

  if (!updCont.isEmpty() || !m_fullReqRegion.isEmpty()) {
    m_log->debug(_T("UpdateContainer is not empty.")
              _T(" Updates will be given to all."));
    m_extUpdSendingListener->onSendUpdate(&updCont,
                                          m_updateHandler->getCursorShape());
    AutoLock al(&m_reqRegMutex);
    m_fullReqRegion.clear();
  } else {
    m_log->info(_T("UpdateContainer is empty"));
  }
}

void DesktopBaseImpl::onUpdate()
{
  m_log->detail(_T("update detected"));
  m_newUpdateEvent.notify();
}

void DesktopBaseImpl::onUpdateRequest(const Rect *rectRequested, bool incremental)
{
  m_log->debug(_T("DesktopBaseImpl::onUpdateRequest: update requested"));

  AutoLock al(&m_reqRegMutex);
  if (!incremental) {
    m_fullReqRegion.addRect(rectRequested);
  }
  m_newUpdateEvent.notify();
}

void DesktopBaseImpl::onClipboardUpdate(const StringStorage *newClipboard)
{
  _ASSERT(m_extClipListener != 0);

  m_log->detail(_T("clipboard update detected, length: %d"), newClipboard->getLength());
  bool isEqual;
  {
    AutoLock al(&m_storedClipCritSec);
    isEqual = m_receivedClip.isEqualTo(newClipboard);
  }
  if (!isEqual) {
    {
      AutoLock al(&m_storedClipCritSec);
      m_receivedClip = _T("");
    }
    // Send new clipboard text, even if it is empty.
    m_log->debug(_T("Send new clipboard content"));
    m_extClipListener->onClipboardUpdate(newClipboard);
  }
  else {
    m_log->debug(_T("do not send new clipboard content"));
  }
}

void DesktopBaseImpl::onConfigReload(ServerConfig *serverConfig)
{
  applyNewConfiguration();
}

bool DesktopBaseImpl::updateExternalFrameBuffer(FrameBuffer *fb, const Region *region,
                                           const Rect *viewPort)
{
  return m_updateHandler->updateExternalFrameBuffer(fb, region, viewPort);
}
