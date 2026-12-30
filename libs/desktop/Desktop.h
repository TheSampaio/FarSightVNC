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

#ifndef __DESKTOP_H__
#define __DESKTOP_H__

#include "util/StringStorage.h"
#include "region/Dimension.h"
#include "region/Region.h"
#include "rfb/PixelFormat.h"
#include "rfb/FrameBuffer.h"
#include "fb-update-sender/UpdateRequestListener.h"
// Modified for FarSightVNC on 2026-12-30: chat with the user of this machine.
#include "desktop/LocalChatListener.h"
#include <vector>

// This class is a public interface to a desktop.
class Desktop : public UpdateRequestListener
{
public:
  virtual ~Desktop() {}

  // Puts a current desktop name from working session to the
  // desktopName argument and an user name to userMame.
  virtual void getCurrentUserInfo(StringStorage *desktopName,
                                  StringStorage *userName) = 0;
  // Puts the current frame buffer dimension and pixel format to
  // the dim and pf function arguments.
  virtual void getFrameBufferProperties(Dimension *dim, PixelFormat *pf) = 0;

  virtual void getPrimaryDesktopCoords(Rect *rect) = 0;
  // Returns a rect that is normilized from "virtual desktop" to frame buffer coordinates.
  virtual void getNormalizedRect(Rect *rect) = 0;
  virtual void getDisplayNumberCoords(Rect *rect,
                                      unsigned char dispNumber) = 0;
  virtual std::vector<Rect> getDisplaysCoords() = 0;
  virtual void getWindowCoords(HWND hwnd, Rect *rect) = 0;
  virtual HWND getWindowHandleByName(const StringStorage *windowName) = 0;

  virtual void getApplicationRegion(unsigned int procId, Region *region) = 0;
  virtual bool isApplicationInFocus(unsigned int procId) = 0;

  virtual void setKeyboardEvent(UINT32 keySym, bool down) = 0;
  virtual void setMouseEvent(UINT16 x, UINT16 y, UINT8 buttonMask) = 0;
  virtual void setNewClipText(const StringStorage *newClipboard) = 0;
  // Modified for FarSightVNC on 2026-11-16: clipboard file paste (local
  // viewer machine -> remote server machine).
  // Creates a staging folder for one paste in the temp area of the
  // interactive user; 'root' is left empty on failure.
  virtual void getClipboardStagingRoot(StringStorage *root) = 0;
  // Puts a CF_HDROP holding the already validated 'files' on the clipboard of
  // the interactive user.
  virtual void setNewClipFiles(const StringStorage *root,
                               const std::vector<StringStorage> *files) = 0;

  // Modified for FarSightVNC on 2026-12-24: input control of the FarSight
  // viewers (rfb-sconn/InputControlExchange.h).
  // True while the input of the viewers is ignored because the user of this
  // machine used its keyboard or mouse within the local input priority
  // timeout. Always false when local input priority is off.
  virtual bool isRemoteInputBlockedByLocalUser() = 0;
  // A viewer session takes (true) or gives back (false) a lock of the
  // physical keyboard and mouse of this machine. The input of the viewers is
  // injected and still passes. The locks are counted: the input stays locked
  // while any session holds one. Every acquire must be matched by a release.
  virtual void setLocalInputLock(bool acquire) = 0;

  // Modified for FarSightVNC on 2026-12-30: chat of the FarSight viewers
  // with the user of this machine (rfb-sconn/ChatExchange.h).
  // A session that enabled the chat receives what the user types in the
  // chat window of this machine until it is removed. When the last session
  // is removed the chat window is cleared and hidden.
  virtual void addChatListener(LocalChatListener *listener) = 0;
  virtual void removeChatListener(LocalChatListener *listener) = 0;
  // Shows a message of a technician (already cleaned, rfb/ChatText.h) in the
  // chat window of the interactive user; an empty text only shows the
  // window.
  virtual void showChatToLocalUser(const StringStorage *text) = 0;

  // Modified for FarSightVNC on 2026-12-30: privacy mode of the FarSight
  // viewers (rfb-sconn/PrivacyExchange.h). A session takes (true) or gives
  // back (false) a hold of the black screen on the monitors of this machine,
  // excluded from capture. The holds are counted: the screen stays black
  // while any session holds one. Returns PrivacyDefs::PRIVACY_ANSWER, or the
  // reason why a first hold was refused (rfb/MsgDefs.h), in which case
  // nothing is held. Every successful acquire must be matched by a release.
  virtual unsigned char setPrivacyMode(bool acquire) = 0;

  // Updates external frame buffer pixels only for the region from view port
  // located at the place in a central frame buffer.
  // If view port is out of central frame buffer bounds the function will return false.
  virtual bool updateExternalFrameBuffer(FrameBuffer *fb, const Region *region,
                                         const Rect *viewPort) = 0;
};

#endif // __DESKTOP_H__
