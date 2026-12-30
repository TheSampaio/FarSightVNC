// Copyright (C) 2012 GlavSoft LLC.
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
// Modified for FarSightVNC on 2026-11-03: a reconnection attempt shows its window while connecting.
// Modified for FarSightVNC on 2026-11-11: the session window is a child of the given frame (SessionHost).
// Modified for FarSightVNC on 2026-11-11: a session started in a frame that is already shown (reconnection) shows the "connecting" state.
// Modified for FarSightVNC on 2026-11-17: the file transfer policy of the connection decides whether file transfer is announced to the server.
// Modified for FarSightVNC on 2026-12-05: the session window asks for the password (panel of the tab); stopping the session cancels a waiting prompt.
//

#include "ViewerInstance.h"

#include "viewer-core/RemoteViewerCore.h"
#include "viewer-core/FileTransferCapability.h"

namespace {

FileTransferCapability::Policy toFileTransferPolicy(int policy)
{
  switch (policy) {
  case ConnectionConfig::FILE_TRANSFER_ALLOW:
    return FileTransferCapability::POLICY_ALLOW;
  case ConnectionConfig::FILE_TRANSFER_NEVER:
    return FileTransferCapability::POLICY_NEVER;
  }
  return FileTransferCapability::POLICY_ASK;
}

} // namespace

ViewerInstance::ViewerInstance(WindowsApplication *application,
                               ConnectionData *condata,
                               const ConnectionConfig *conConf,
                               SessionHost *host)
: m_conConf(*conConf),
  m_condata(*condata),
  m_socket(0),
  m_viewerWnd(application,
              &m_condata,
              &m_conConf,
              host,
              ViewerConfig::getInstance()->getLogger()),
  m_vncAuthHandler(&m_condata, &m_viewerWnd),
  m_viewerCore(ViewerConfig::getInstance()->getLogger())
{
}

ViewerInstance::ViewerInstance(WindowsApplication *application,
                               ConnectionData *condata,
                               const ConnectionConfig *conConf,
                               SessionHost *host,
                               SocketIPv4 *socket)
: m_conConf(*conConf),
  m_condata(*condata),
  m_socket(socket),
  m_viewerWnd(application,
              &m_condata,
              &m_conConf,
              host,
              ViewerConfig::getInstance()->getLogger()),
  m_vncAuthHandler(&m_condata, &m_viewerWnd),
  m_viewerCore(ViewerConfig::getInstance()->getLogger())
{
}


ViewerInstance::~ViewerInstance()
{
  // Modified for FarSightVNC on 2026-11-02: let the core drain input before
  // it shuts down outbound or accepted reverse sockets.
  // A core thread waiting for the password panel gets Cancel first, or
  // waitTermination() would wait for an answer that never comes.
  m_viewerWnd.cancelPasswordPrompt();
  m_viewerCore.stop();
  m_viewerCore.waitTermination();

  if (m_socket != 0) {
    delete m_socket;
    m_socket = NULL;
  }
}

void ViewerInstance::waitViewer()
{
  m_viewerCore.waitTermination();
}

ViewerWindow *ViewerInstance::getViewerWindow()
{
  return &m_viewerWnd;
}

bool ViewerInstance::requiresReconnect() const
{
  return m_viewerWnd.requiresReconnect();
}

bool ViewerInstance::isStopped() const
{
  return m_viewerWnd.isStopped();
}

void ViewerInstance::stop()
{
  // Thread safe: the caller may wait for the core next (destroyAllInstances).
  m_viewerWnd.cancelPasswordPrompt();
  m_viewerWnd.postMessage(ViewerWindow::WM_USER_STOP);
}

void ViewerInstance::start()
{
  Logger *logger = ViewerConfig::getInstance()->getLogger();
  m_viewerWnd.setRemoteViewerCore(&m_viewerCore);


  m_viewerWnd.setFileTransfer(&m_fileTransfer);
  m_viewerWnd.setClipboardFiles(&m_clipboardFiles);
  m_viewerWnd.setInputControl(&m_inputControl);
  m_viewerWnd.setChat(&m_chat);
  m_viewerWnd.setPrivacy(&m_privacy);

  m_vncAuthHandler.addAuthCapability(&m_viewerCore);

  // The policy must be set before the capabilities are announced: with
  // "never" nothing about file transfer is announced (FileTransferCapability),
  // and the clipboard file paste, which needs file transfer to stage the
  // files, is not announced either. The connection is otherwise unchanged.
  FileTransferCapability::Policy policy =
    toFileTransferPolicy(m_conConf.getFileTransferPolicy());
  m_fileTransfer.setPolicy(policy);
  m_fileTransfer.addCapabilities(&m_viewerCore);
  if (policy != FileTransferCapability::POLICY_NEVER) {
    m_clipboardFiles.addCapabilities(&m_viewerCore);
  }
  // Modified for FarSightVNC on 2026-12-24: the input control capabilities
  // of the FarSight server (local activity, "Block user input"). Only used
  // when the server announces them.
  m_inputControl.addCapabilities(&m_viewerCore);
  // Modified for FarSightVNC on 2026-12-30: the chat of the FarSight server.
  m_chat.addCapabilities(&m_viewerCore);
  // Modified for FarSightVNC on 2026-12-30: privacy mode of the FarSight server.
  m_privacy.addCapabilities(&m_viewerCore);

  if (m_socket) {
    m_viewerCore.start(m_socket,
                       &m_viewerWnd, m_conConf.getSharedFlag());
  } else {
    StringStorage strHost;
    m_condata.getReducedHost(&strHost);
    UINT16 portVal = m_condata.getPort();
    // The window of a reconnection attempt (or any session started in a
    // frame that is already shown) shows the "connecting" state; an ordinary
    // connection keeps it hidden until the session is established.
    if (m_condata.getReconnectAttempt() > 0 || m_viewerWnd.isFrameShown()) {
      m_viewerWnd.showConnecting();
    }
    m_viewerCore.start(strHost.getString(), portVal,
                       &m_viewerWnd, m_conConf.getSharedFlag());
  }
}
