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

#ifndef __DESKTOPBASEIMPL_H__
#define __DESKTOPBASEIMPL_H__

#include "Desktop.h"
#include "UpdateHandler.h"
#include "server-config/ConfigReloadListener.h"
#include "UserInput.h"
// External listeners
#include "AbnormDeskTermListener.h"
#include "UpdateSendingListener.h"
#include "ClipboardListener.h"
// Modified for FarSightVNC on 2026-12-24: locks of the local input.
#include "LocalInputLockCount.h"
#include "thread/LocalMutex.h"
// Modified for FarSightVNC on 2026-12-30: chat with the user of this machine.
#include "LocalChatListener.h"
#include <vector>

// This class is a base class for different implemetations of desktops
class DesktopBaseImpl : public Desktop,
                   public UpdateListener,
                   public ClipboardListener,
                   public ConfigReloadListener,
                   public LocalChatListener
{
public:
  DesktopBaseImpl(ClipboardListener *extClipListener,
             UpdateSendingListener *extUpdSendingListener,
             AbnormDeskTermListener *extDeskTermListener,
             LogWriter *log);
  virtual ~DesktopBaseImpl();

  // Puts a current desktop name from working session to the
  // desktopName argument and an user name to userMame.
  virtual void getCurrentUserInfo(StringStorage *desktopName,
                                  StringStorage *userName);
  // Puts the current frame buffer dimension and pixel format to
  // the dim and pf function arguments.
  virtual void getFrameBufferProperties(Dimension *dim, PixelFormat *pf);
  virtual void getPrimaryDesktopCoords(Rect *rect);
  virtual void getDisplayNumberCoords(Rect *rect,
                                      unsigned char dispNumber);
  virtual std::vector<Rect> getDisplaysCoords();
  virtual void getNormalizedRect(Rect *rect);
  virtual void getWindowCoords(HWND hwnd, Rect *rect);
  virtual HWND getWindowHandleByName(const StringStorage *windowName);
  virtual void getApplicationRegion(unsigned int procId, Region *region);
  virtual bool isApplicationInFocus(unsigned int procId);

  virtual void setKeyboardEvent(UINT32 keySym, bool down);
  virtual void setMouseEvent(UINT16 x, UINT16 y, UINT8 buttonMask);
  virtual void setNewClipText(const StringStorage *newClipboard);
  // Modified for FarSightVNC on 2026-11-16: clipboard file paste.
  virtual void getClipboardStagingRoot(StringStorage *root);
  virtual void setNewClipFiles(const StringStorage *root,
                               const std::vector<StringStorage> *files);
  // Modified for FarSightVNC on 2026-12-24: input control.
  virtual bool isRemoteInputBlockedByLocalUser();
  virtual void setLocalInputLock(bool acquire);
  // Modified for FarSightVNC on 2026-12-30: chat.
  virtual void addChatListener(LocalChatListener *listener);
  virtual void removeChatListener(LocalChatListener *listener);
  virtual void showChatToLocalUser(const StringStorage *text);
  // Modified for FarSightVNC on 2026-12-30: privacy mode.
  virtual unsigned char setPrivacyMode(bool acquire);
  // LocalChatListener: the user of this machine typed a message; it goes to
  // every session that enabled the chat.
  virtual void onLocalChatMessage(const StringStorage *text);

protected:
  // Calling when at least one update has been detected.
  virtual void onUpdate();
  // Implementation of the UpdateRequestListener interface.
  virtual void onUpdateRequest(const Rect *rectRequested, bool incremental);
  // Calling when a clipbard change detected.
  virtual void onClipboardUpdate(const StringStorage *newClipboard);
  // Calling when a configuration has been reloaded.
  // Uses to update internal settings.
  virtual void onConfigReload(ServerConfig *serverConfig);
  virtual void applyNewConfiguration() = 0;

  // Returns true when a remote input allowed.
  bool isRemoteInputAllowed();
  // This is an auxiliary function which determines that
  virtual bool isRemoteInputTempBlocked() = 0;
  // Modified for FarSightVNC on 2026-12-24: locks (true) or releases (false)
  // the physical keyboard and mouse of this machine for the viewer sessions,
  // on top of the "block local input" setting. Called when the first lock is
  // taken and when the last one is given back.
  virtual void applyLocalInputLock(bool locked) = 0;
  // Modified for FarSightVNC on 2026-12-30: shows a message of a technician
  // in the chat window of the interactive user (empty: only shows it), and
  // clears and hides that window.
  virtual void applyChatShow(const StringStorage *text) = 0;
  virtual void applyChatReset() = 0;
  // Modified for FarSightVNC on 2026-12-30: shows (true) or removes the black
  // screen of privacy mode, with the first hold and the last release. Returns
  // PrivacyDefs::PRIVACY_ANSWER or the reason of a refusal.
  virtual unsigned char applyPrivacy(bool on) = 0;

  virtual bool updateExternalFrameBuffer(FrameBuffer *fb, const Region *region,
                                         const Rect *viewPort);

  void sendUpdate();

  Region m_fullReqRegion;
  LocalMutex m_reqRegMutex;

  UpdateHandler *m_updateHandler;

  // A derived class thread control.
  WindowsEvent m_newUpdateEvent;

  UserInput *m_userInput;

  // Clipboard
  StringStorage m_receivedClip;
  LocalMutex m_storedClipCritSec;

  // Modified for FarSightVNC on 2026-12-24: locks of the local input held by
  // the viewer sessions.
  LocalInputLockCount m_localInputLocks;
  LocalMutex m_localInputLocksMutex;

  // Modified for FarSightVNC on 2026-12-30: the sessions that enabled the chat.
  std::vector<LocalChatListener *> m_chatListeners;
  LocalMutex m_chatListenersMutex;

  // Modified for FarSightVNC on 2026-12-30: the holds of privacy mode (the
  // same counting as the locks of the input).
  LocalInputLockCount m_privacyHolds;
  LocalMutex m_privacyMutex;

  // External listeners
  UpdateSendingListener *m_extUpdSendingListener;
  AbnormDeskTermListener *m_extDeskTermListener;
  ClipboardListener *m_extClipListener;

  LogWriter *m_log;
};

#endif // __DESKTOPBASEIMPL_H__
