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
// Modified for FarSightVNC on 2026-11-02: keyboard state kept in sync for hook-posted keys, also in view-only mode.
// Modified for FarSightVNC on 2026-11-02: pointer mapping and drawing use the real server size, not the 4-aligned DIB.
// Modified for FarSightVNC on 2026-11-02: optional Direct3D 11 / Direct2D presentation (GpuPresenter) with GDI as the automatic fallback.
// Modified for FarSightVNC on 2026-11-03: local pointer movement is reported to a listener (full screen toolbar).
// Modified for FarSightVNC on 2026-11-11: the remote screen always fits the window (no scale modes, no scroll bars).
// Modified for FarSightVNC on 2026-11-14: local keys (Settings, Input) are not sent to the server.
// Modified for FarSightVNC on 2026-11-14: the WM_CHAR of a dropped local key-down is dropped too.
// Modified for FarSightVNC on 2026-11-16: Ctrl+V over files on the local clipboard becomes a clipboard file paste.
// Modified for FarSightVNC on 2026-11-16: releaseRemoteKeys() for the keyboard release toggle.
// Modified for FarSightVNC on 2026-12-28: clipboard format listener instead of the clipboard viewer chain; a hidden tab sends the clipboard it missed when shown (syncClipboard()).
//

#include "DesktopWindow.h"
#include "win-system/WinHooks.h"
#include "viewer-core/PasteKeystroke.h"
#include "RenderSettings.h"

// Windows Vista and later; util/winhdr.h targets an older WINVER, which hides
// the declarations of winuser.h.
extern "C" WINUSERAPI BOOL WINAPI AddClipboardFormatListener(HWND hwnd);
extern "C" WINUSERAPI BOOL WINAPI RemoveClipboardFormatListener(HWND hwnd);
#ifndef WM_CLIPBOARDUPDATE
#define WM_CLIPBOARDUPDATE 0x031D
#endif

DesktopWindow::DesktopWindow(LogWriter *logWriter, ConnectionConfig *conConf)
: m_logWriter(logWriter),
  m_clipboard(0),
  m_showVert(false),
  m_showHorz(false),
  m_fbWidth(1),
  m_fbHeight(1),
  m_winResize(false),
  m_conConf(conConf),
  m_brush(RGB(0, 0, 0)),
  m_viewerCore(0),
  m_ctrlDown(false),
  m_altDown(false),
  m_clipboardSent(false),
  m_keyboardReleased(false),
  m_droppedLocalScan(-1),
  m_previousMousePos(-1, -1),
  m_previousMouseState(0),
  m_isBackgroundDirty(false),
  m_pointerListener(0),
  m_filePasteListener(0),
  m_isConnected(false)
{
  m_rfbKeySym = std::unique_ptr<RfbKeySym>(new RfbKeySym(this, m_logWriter));
  // Fit to the window, from the first paint (connecting) on.
  m_scManager.setScale(-1);
  if (RenderSettings::isGpuAllowed()) {
    m_gpu.reset(new GpuPresenter(m_logWriter));
    m_gpu->warmUp();
  }
}

DesktopWindow::~DesktopWindow()
{
}

void DesktopWindow::setConnected()
{
  m_isConnected = true;
}

void DesktopWindow::setViewerCore(RemoteViewerCore *viewerCore)
{
  m_viewerCore = viewerCore;
}

bool DesktopWindow::onCreate(LPCREATESTRUCT pcs)
{
  // Modified for FarSightVNC on 2026-11-01: ordered keyboard translation.
  SetProp(getHWnd(), _T("FarSightVNC.RemoteKeyboard"), (HANDLE)1);
  m_sbar.setWindow(getHWnd());
  m_clipboard.setHWnd(getHWnd());
  // The clipboard format listener replaces the clipboard viewer chain of
  // TightVNC: the window joined the chain without keeping the next viewer
  // (SetClipboardViewer(wParam of WM_CREATE, which is 0)) and never left it,
  // so closing the tab of the newest session emptied the chain and every
  // other session stopped sending the local clipboard to its server.
  m_clipboardGate.reset(GetClipboardSequenceNumber());
  if (!AddClipboardFormatListener(getHWnd())) {
    m_logWriter->error(_T("AddClipboardFormatListener failed (%u)"), GetLastError());
  }
  return true;
}

void DesktopWindow::onPaint(DeviceContext *dc, PAINTSTRUCT *paintStruct)
{
  Rect paintRect(&paintStruct->rcPaint);

  if (paintRect.area() != 0) {
    try {
      AutoLock al(&m_bufferLock);
      m_framebuffer.setTargetDC(paintStruct->hdc);
      if (!m_clientArea.isEmpty()) {
        doDraw(dc);
      }
    } catch (const Exception &ex) {
      m_logWriter->error(_T("Error in onPaint: %s"), ex.getMessage());
    }
  }
}

bool DesktopWindow::onMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
  switch (message) {
    case WM_HSCROLL:
      return onHScroll(wParam, lParam);
    case WM_VSCROLL:
      return onVScroll(wParam, lParam);
    case WM_ERASEBKGND:
      return onEraseBackground(reinterpret_cast<HDC>(wParam));
    case WM_DEADCHAR:
    case WM_SYSDEADCHAR:
      return onDeadChar(wParam, lParam);
    case WM_CLIPBOARDUPDATE:
      onClipboardUpdate();
      return true;
    case WM_CREATE:
      return onCreate(reinterpret_cast<LPCREATESTRUCT>(lParam));
    case WM_SIZE:
      return onSize(wParam, lParam);
    case WM_DESTROY:
      return onDestroy();
    case WM_CHAR:
    case WM_SYSCHAR:
      return onChar(wParam, lParam);
    case WM_KEYDOWN:
    case WM_KEYUP:
    case WM_SYSKEYDOWN:
    case WM_SYSKEYUP:
      return onKey(wParam, lParam);
    case WM_SETFOCUS:
      // A held local key may have been released in a different window.
      for (unsigned key = 1; key < 256; ++key) {
        if (!(GetAsyncKeyState(key) & 0x8000)) m_keysHeldLocally.reset(key);
      }
      m_rfbKeySym->processFocusRestoration();
      return true;
    case WM_KILLFOCUS:
      m_ctrlDown = false;
      m_altDown = false;
      // The key-up of a dropped key-down may go to another window now, so
      // the scan code is forgotten instead of dropping a later WM_CHAR.
      m_droppedLocalScan = -1;
      m_rfbKeySym->processFocusLoss();
      return true;
    case WM_USER_FILE_PASTE:
      sendCtrlV();
      return true;
  }
  return false;
}

bool DesktopWindow::onEraseBackground(HDC hdc) {
  return true;
}

bool DesktopWindow::onHScroll(WPARAM wParam, LPARAM lParam)
{
  switch(LOWORD(wParam)) {
    case SB_THUMBTRACK:
    case SB_THUMBPOSITION:
      m_sbar.setHorzPos(HIWORD(wParam));
      redraw();
      break;
    case SB_LINELEFT:
      m_sbar.moveLeftHorz(ScrollBar::SCROLL_STEP);
      redraw();
      break;
    case SB_PAGELEFT:
      m_sbar.moveLeftHorz();
      redraw();
      break;
    case SB_LINERIGHT:
      m_sbar.moveRightHorz(ScrollBar::SCROLL_STEP);
      redraw();
      break;
    case SB_PAGERIGHT:
      m_sbar.moveRightHorz();
      redraw();
      break;
  }
  return true;
}

bool DesktopWindow::onVScroll(WPARAM wParam, LPARAM lParam)
{
  switch(LOWORD(wParam)) {
    case SB_THUMBTRACK:
    case SB_THUMBPOSITION:
      m_sbar.setVertPos(HIWORD(wParam));
      redraw();
      break;
    case SB_LINEUP:
      m_sbar.moveDownVert(ScrollBar::SCROLL_STEP);
      redraw();
      break;
    case SB_PAGEUP:
      m_sbar.moveDownVert();
      redraw();
      break;
    case SB_LINEDOWN:
      m_sbar.moveUpVert(ScrollBar::SCROLL_STEP);
      redraw();
      break;
    case SB_PAGEDOWN:
      m_sbar.moveUpVert();
      redraw();
      break;
  }
  return true;
}

bool DesktopWindow::onMouse(unsigned char mouseButtons, unsigned short wheelSpeed, POINT position)
{
  // Wheel positions are already client coordinates, but they are not moves.
  if (m_pointerListener != 0 && wheelSpeed == 0) {
    m_pointerListener->onDesktopPointerMove(position);
  }

  // If mode is "view-only", then skip event.
  if (m_conConf->isViewOnly()) {
    return true;
  }

  // If viewer isn't connected with server, then skip event.
  if (!m_isConnected) {
    return true;
  }

  // If swap of mouse button is enabled, then swap button.
  if (m_conConf->isMouseSwapEnabled() && mouseButtons) {
    bool bSecond = !!(mouseButtons & MOUSE_MDOWN);
    bool bThird  = !!(mouseButtons & MOUSE_RDOWN);
    mouseButtons &= ~(MOUSE_MDOWN | MOUSE_RDOWN);
    if (bSecond) {
      mouseButtons |= MOUSE_RDOWN;
    }
    if (bThird) {
      mouseButtons |= MOUSE_MDOWN;
    }
  }

  // Translate coordinates from the Viewer Window to Desktop Window.
  POINTS mousePos = getViewerCoord(position.x, position.y);
  Point pos;
  pos.x = mousePos.x;
  pos.y = mousePos.y;

  // If coordinats of point is invalid, then skip event.
  if (pos.x >= 0 && pos.y >= 0) {
    UINT8 buttons = mouseButtons;

    // If posititon of mouse isn't change, then don't send event to server.
    if (buttons != m_previousMouseState || !pos.isEqualTo(&m_previousMousePos)) {
      int wheelMask = MOUSE_WUP | MOUSE_WDOWN | MOUSE_WLEFT | MOUSE_WRIGHT;

      // Update previously position of mouse.
      m_previousMouseState = buttons & ~wheelMask;
      m_previousMousePos = pos;

      if ((buttons & wheelMask) == 0) {
        // Send position of cursor and state of buttons one time.
        sendPointerEvent(buttons, &pos);
      } else {
        // Send position of cursor and state of buttons wheelSpeed times.
        for (int i = 0; i < wheelSpeed; i++) {
          sendPointerEvent(buttons, &pos);
          sendPointerEvent(buttons & ~wheelMask, &pos);
        }
      } // wheel
    }
  }
  return true;
}

bool DesktopWindow::onKey(WPARAM wParam, LPARAM lParam)
{
  unsigned short virtualKey = static_cast<unsigned short>(wParam);
  unsigned int additionalInfo = static_cast<unsigned int>(lParam);

  if (virtualKey == VK_PROCESSKEY) {
    bool extended = HIWORD(lParam) & KF_EXTENDED;
    UINT scancode = HIWORD(lParam) & 0xFF;
    if (extended) {
      scancode += 0xE000;
    }
    virtualKey = MapVirtualKey(scancode, MAPVK_VSC_TO_VK_EX);
  }

  // Keys posted by the fullscreen hook never reach the thread's own key
  // state, which TranslateMessage and TranslateAccelerator rely on. Keep it
  // current, also in view-only mode (the accelerators must keep working).
  // Only the Ctrl/Alt key events change the toolbar latch flags.
  BYTE keys[256];
  unsigned char key = static_cast<unsigned char>(virtualKey);
  if (GetKeyboardState(keys)) {
    key = WinHooks::applyKeyToStateTable(keys, virtualKey, lParam);
    SetKeyboardState(keys);
    if (!m_keyboardReleased && !m_keysHeldLocally.test(key) &&
        (key == VK_LCONTROL || key == VK_RCONTROL)) {
      m_ctrlDown = (keys[VK_CONTROL] & 0x80) != 0;
    }
    if (!m_keyboardReleased && !m_keysHeldLocally.test(key) &&
        (key == VK_LMENU || key == VK_RMENU)) {
      m_altDown = (keys[VK_MENU] & 0x80) != 0;
    }
  }

  // A local key is for Windows and the local applications, also when the
  // hook is off (window not active, not connected...). Its key-up still goes
  // on: RfbKeySym ignores a key-up it did not press, and releases a key that
  // was pressed before it became local.
  // TranslateMessage still turns the dropped key-down into a WM_CHAR ('-'
  // for Numpad Minus): its scan code is kept so that onChar drops it too,
  // until the key-up.
  bool isDown = (lParam & 0x80000000) == 0;
  if (m_keyboardReleased || m_keysHeldLocally.test(key)) {
    if (!isDown) m_keysHeldLocally.reset(key);
    if (m_keyboardReleased) m_ctrlDown = m_altDown = false;
    return true;
  }
  int scan = static_cast<int>((lParam >> 16) & 0x1ff);
  if (isDown && WinHooks::isLocalKey(virtualKey, (lParam & 0x1000000) != 0)) {
    m_droppedLocalScan = scan;
    return true;
  }
  if (!isDown && scan == m_droppedLocalScan) {
    m_droppedLocalScan = -1;
  }
  // Ctrl+V over files on the local clipboard is not sent now: the files are
  // staged on the remote machine first and the keystroke is synthesized
  // afterwards (WM_USER_FILE_PASTE). Everything else, and every peer that
  // does not offer the extension, is unaffected.
  if (isDown && virtualKey == 'V' && tryStartFilePaste()) {
    m_droppedLocalScan = scan; // TranslateMessage would still make a WM_CHAR
    return true;
  }
  if (!m_conConf->isViewOnly()) {
    m_rfbKeySym->processKeyEvent(virtualKey,
                                 additionalInfo);
  }
  return true;
}

bool DesktopWindow::tryStartFilePaste()
{
  // Only a plain Ctrl+V: Ctrl+Shift+V and Ctrl+Alt+V mean something else in
  // the remote application.
  if (m_filePasteListener == 0 || !m_ctrlDown || m_altDown) {
    return false;
  }
  if ((GetKeyState(VK_SHIFT) & 0x8000) != 0) {
    return false;
  }

  ClipboardFilesCapability::PasteContext context;
  context.capabilityEnabled = m_filePasteListener->isFilePasteSupported();
  context.fileTransferEnabled = m_filePasteListener->isFileTransferSupported();
  context.viewOnly = m_conConf->isViewOnly();
  context.connected = m_isConnected;
  context.clipboardEnabled = m_conConf->isClipboardEnabled();
  context.clipboardHasFiles = m_clipboard.hasFileList();
  context.pasteInProgress = m_filePasteListener->isFilePasteInProgress();
  context.fileTransferBusy = m_filePasteListener->isFileTransferBusy();

  if (!ClipboardFilesCapability::shouldInterceptPaste(context)) {
    return false;
  }

  std::vector<StringStorage> localFiles;
  if (!m_clipboard.getFileList(&localFiles)) {
    return false;
  }
  return m_filePasteListener->startFilePaste(&localFiles);
}

void DesktopWindow::sendCtrlV()
{
  if (m_keyboardReleased || m_conConf->isViewOnly() || m_viewerCore == 0) {
    return;
  }
  PasteKeystroke::send(m_rfbKeySym.get());
}

bool DesktopWindow::onChar(WPARAM wParam, LPARAM lParam)
{
  unsigned scan = static_cast<unsigned>((lParam >> 16) & 0xff);
  if (lParam & 0x1000000) scan |= 0xe000;
  unsigned key = MapVirtualKeyEx(scan, MAPVK_VSC_TO_VK_EX, GetKeyboardLayout(0));
  if (m_keyboardReleased || (key < 256 && m_keysHeldLocally.test(key))) return true;
  // The character of a local key whose key-down was dropped (see onKey).
  if (m_droppedLocalScan >= 0 &&
      static_cast<int>((lParam >> 16) & 0x1ff) == m_droppedLocalScan) {
    return true;
  }
  if (!m_conConf->isViewOnly()) {
    m_rfbKeySym->processCharEvent(static_cast<WCHAR>(wParam),
                                  static_cast<unsigned int>(lParam));
  }
  return true;
}

bool DesktopWindow::onDeadChar(WPARAM wParam, LPARAM lParam)
{
  return true;
}

void DesktopWindow::onClipboardUpdate()
{
  if (m_clipboardGate.onChange(GetClipboardSequenceNumber(), IsWindowVisible(getHWnd()) != FALSE,
                               m_conConf->isClipboardEnabled())) {
    sendLocalClipboard();
  }
}

void DesktopWindow::syncClipboard()
{
  // A hidden tab missed the changes of the local clipboard (onClipboardUpdate).
  if (m_clipboardGate.onShown(GetClipboardSequenceNumber(), m_conConf->isClipboardEnabled())) {
    sendLocalClipboard();
  }
}

void DesktopWindow::sendLocalClipboard()
{
  StringStorage clipboardString;
  if (m_clipboard.getString(&clipboardString)) {

    // if string in clipboard got from server, then don't send him too
    if (clipboardString == m_strClipboard) {
      m_strClipboard = _T("");
      return;
    }
    m_strClipboard = _T("");
    // One copy changes the clipboard several times (one update per format,
    // OLE flushes): the server gets the text once. A text from the server in
    // between (setClipboardData) makes the same text worth sending again.
    if (m_clipboardSent && clipboardString == m_lastSentClipboard) {
      return;
    }
    m_lastSentClipboard = clipboardString;
    m_clipboardSent = true;
    sendCutTextEvent(&clipboardString);
  }
}

void DesktopWindow::setClipboardData(const StringStorage * strText)
{
  if (m_conConf->isClipboardEnabled()) {
    m_clipboard.setString(strText);
    m_strClipboard.setString(strText->getString());
    // The server's clipboard is its own text now.
    m_clipboardSent = false;
  }
}

void DesktopWindow::doDraw(DeviceContext *dc)
{
  AutoLock al(&m_bufferLock);
  int fbWidth  = m_serverDimension.width;
  int fbHeight = m_serverDimension.height;

  if (!fbWidth || !fbHeight) {
    if (m_gpu.get() != 0) {
      // GDI paints the empty desktop: the window must be free of the swap chain.
      m_gpu->shutdown();
    }
    Graphics graphics(dc);

    graphics.fillRect(m_clientArea.left, m_clientArea.top,
                      m_clientArea.right, m_clientArea.bottom, &m_brush);
    return;
  }

  scrollProcessing(fbWidth, fbHeight);

  int iHorzPos = 0;
  int iVertPos = 0;

  if (m_showHorz) {
    iHorzPos = m_sbar.getHorzPos();
  }

  if (m_showVert) {
    iVertPos = m_sbar.getVertPos();
  }

  m_scManager.setStartPoint(iHorzPos, iVertPos);

  Rect src, dst;
  m_scManager.getSourceRect(&src);
  m_scManager.getDestinationRect(&dst);

  // GPU path: the GPU scales the frame buffer into the window. When it can not
  // (disabled, unsupported pixel format, device lost, ...) it returns false and
  // the GDI code below paints the frame.
  if (m_gpu.get() != 0 && !m_gpu->isDisabled()) {
    GpuPresenter::Frame frame;
    Dimension dim = m_framebuffer.getDimension();
    PixelFormat pf = m_framebuffer.getPixelFormat();
    frame.bits = m_framebuffer.getBuffer();
    frame.width = dim.width;
    frame.height = dim.height;
    frame.stride = m_framebuffer.getBytesPerRow();
    frame.bitsPerPixel = pf.bitsPerPixel;
    frame.bigEndian = pf.bigEndian;
    frame.redShift = pf.redShift;
    frame.greenShift = pf.greenShift;
    frame.blueShift = pf.blueShift;
    frame.redMax = pf.redMax;
    frame.greenMax = pf.greenMax;
    frame.blueMax = pf.blueMax;
    if (m_gpu->present(getHWnd(), frame, src, dst)) {
      return;
    }
  }

  int iWidth = m_clientArea.getWidth() - dst.getWidth();
  int iHeight = m_clientArea.getHeight() - dst.getHeight();

  if (iWidth || iHeight) {
    const RECT clientAreaRect = m_clientArea.toWindowsRect();
    const RECT dstRect = dst.toWindowsRect();
    drawBackground(dc, &clientAreaRect, &dstRect);
  }

  const RECT srcRect = src.toWindowsRect();
  const RECT dstRect = dst.toWindowsRect();
  drawImage(&srcRect, &dstRect);
}

void DesktopWindow::applyScrollbarChanges(bool isChanged, bool isVert, bool isHorz, int wndWidth, int wndHeight)
{
  if (m_showVert != isVert) {
    m_showVert = isVert;
    m_sbar.showVertScroll(m_showVert);
    isChanged = true;
  }

  if (m_showHorz != isHorz) {
    m_showHorz = isHorz;
    m_sbar.showHorzScroll(m_showHorz);
    isChanged = true;
  }

  if (isChanged) {
    Rect windowRect(0, 0, wndWidth, wndHeight);
    m_scManager.setWindow(&windowRect);
    if (m_showVert) {
      m_sbar.setVertRange(0, m_scManager.getVertPoints(), wndHeight);
    }
    if (m_showHorz) {
      m_sbar.setHorzRange(0, m_scManager.getHorzPoints(), wndWidth);
    }
    calcClientArea();
  }
}

void DesktopWindow::calculateWndSize(bool isChanged)
{
  long hScroll = 0;
  long vScroll = 0;
  if (m_showVert) {
    vScroll = m_sbar.getVerticalSize();
  }
  if (m_showHorz) {
    hScroll = m_sbar.getHorizontalSize();
  }

  // The image always fits the window: no scroll bar is ever shown (one left
  // from an earlier state is hidden and its room given back to the image).
  int wndWidth  = vScroll + m_clientArea.getWidth();
  int wndHeight = hScroll + m_clientArea.getHeight();
  applyScrollbarChanges(isChanged, false, false, wndWidth, wndHeight);
}

void DesktopWindow::scrollProcessing(int fbWidth, int fbHeight)
{
  bool bChanged = false;

  if (m_winResize) {
    m_winResize = false;
    bChanged = true;
  }

  if (fbWidth != m_fbWidth || fbHeight != m_fbHeight) {
    bChanged = true;
    m_fbWidth = fbWidth;
    m_fbHeight = fbHeight;
    m_scManager.setScreenResolution(fbWidth, fbHeight);
  }

  calculateWndSize(bChanged);
}

void DesktopWindow::drawBackground(DeviceContext *dc, const RECT *rcMain, const RECT *rcImage) {
  Graphics graphics(dc);

  // top rectangle
  graphics.fillRect(rcMain->left, rcMain->top, rcMain->right, rcImage->top, &m_brush);
  // left rectangle
  graphics.fillRect(rcMain->left, rcImage->top, rcImage->left, rcImage->bottom, &m_brush);
  // bottom rectangle
  graphics.fillRect(rcMain->left, rcImage->bottom, rcMain->right, rcMain->bottom, &m_brush);
  // right rectangle
  graphics.fillRect(rcImage->right, rcImage->top, rcMain->right, rcImage->bottom, &m_brush);
}

void DesktopWindow::calcClientArea() {
  if (getHWnd()) {
    RECT rc;

    getClientRect(&rc);
    m_clientArea.fromWindowsRect(&rc);
    m_scManager.setWindow(&m_clientArea);
  }
}

void DesktopWindow::drawImage(const RECT *src, const RECT *dst)
{
  Rect rc_src(src);
  Rect rc_dest(dst);

  AutoLock al(&m_bufferLock);

  if ((src->right - src->left) == (dst->right - dst->left) &&
     (src->bottom - src->top) == (dst->bottom - dst->top) &&
     src->left == dst->left &&
     src->right == dst->right &&
     src->top == dst->top &&
     src->bottom == dst->bottom) {
    m_framebuffer.blitFromDibSection(&rc_dest);
  } else {
    m_framebuffer.stretchFromDibSection(&rc_dest, &rc_src);
  }
}

bool DesktopWindow::onSize(WPARAM wParam, LPARAM lParam)
{
  calcClientArea();
  m_winResize = true;
  return true;
}

bool DesktopWindow::onDestroy()
{
  if (m_gpu.get() != 0) {
    // Release the swap chain while the window still exists.
    m_gpu->shutdown();
  }
  RemoveProp(getHWnd(), _T("FarSightVNC.RemoteKeyboard"));
  RemoveClipboardFormatListener(getHWnd());
  return true;
}

void DesktopWindow::updateFramebuffer(const FrameBuffer *framebuffer,
                                     const Rect *dstRect)
{
  // This code doesn't require blocking of m_framebuffer.
  //
  // If in this moment Windows paint frame buffer to screen,
  // then image on viewer is not valid, but next update fix this
  // It is not critical.
  //
  // Size of framebuffer can not changed, because onFrameBufferUpdate()
  // and onFrameBufferPropChange() may be called only from one thread.

  if (!m_framebuffer.copyFrom(dstRect, framebuffer, dstRect->left, dstRect->top)) {
    m_logWriter->error(_T("Possible invalide region. (%d, %d), (%d, %d)"),
                       dstRect->left, dstRect->top, dstRect->right, dstRect->bottom);
    m_logWriter->interror(_T("Error in updateFramebuffer (ViewerWindow)"));
  } else if (m_gpu.get() != 0) {
    m_gpu->markDirty(dstRect);
  }
  repaint(dstRect);
}

void DesktopWindow::setNewFramebuffer(const FrameBuffer *framebuffer)
{
  Dimension dimension = framebuffer->getDimension();
  // Compare the real server sizes, not the DIB which is aligned to 4.
  Dimension olddimension = m_serverDimension;

  bool isBackgroundDirty = dimension.width < olddimension.width ||
                           dimension.height < olddimension.height;

  m_logWriter->detail(_T("Desktop size: %d, %d"),  dimension.width, dimension.height);
  {
    // FIXME: Nested locks should not be used.
    AutoLock al(&m_bufferLock);

    m_serverDimension = dimension;
    if (m_gpu.get() != 0) {
      m_gpu->invalidateAll();
    }
    if (!dimension.isEmpty()) {
      // the width and height should be aligned to 4
      int alignWidth = (dimension.width + 3) / 4;
      dimension.width = alignWidth * 4;
      int alignHeight = (dimension.height + 3) / 4;
      dimension.height = alignHeight * 4;
      const PixelFormat framebufferPixelFormat = framebuffer->getPixelFormat();
      m_framebuffer.setProperties(&dimension,
                                  &framebufferPixelFormat,
                                  getHWnd());
      m_framebuffer.setColor(0, 0, 0);
      m_scManager.setScreenResolution(m_serverDimension.width, m_serverDimension.height);
    } else {
      // If size of remote frame buffer is (0, 0), then fill viewer.
      // Otherwise user might think that everything hangs.
      m_framebuffer.setColor(0, 0, 0);
    }
  }
  if (dimension.isEmpty()) {
    const Rect dimensionRect = dimension.getRect();
    repaint(&dimensionRect);
  } else {
    m_isBackgroundDirty = isBackgroundDirty;
  }
}

void DesktopWindow::repaint(const Rect *repaintRect)
{
  Rect rect;
  m_scManager.getSourceRect(&rect);
  Rect paint = repaintRect;
  paint.intersection(&rect);

  // checks what we getted a valid rectangle
  if (paint.getWidth() <= 1 || paint.getHeight() <= 1 || m_isBackgroundDirty) {
    m_isBackgroundDirty = false;
    redraw();
    return;
  }
  Rect wnd;
  m_scManager.getWndFromScreen(&paint, &wnd);
  m_scManager.getDestinationRect(&rect);
  if (wnd.left) {
    --wnd.left;
  }
  if (wnd.top) {
    --wnd.top;
  }
  if (wnd.right < rect.right) {
    ++wnd.right;
  }
  if (wnd.bottom < rect.bottom) {
    ++wnd.bottom;
  }
  wnd.intersection(&rect);
  const RECT wndRect = wnd.toWindowsRect();
  redraw(&wndRect);
}

void DesktopWindow::refreshLayout()
{
  AutoLock al(&m_bufferLock);
  m_winResize = true;
  // Invalidate all area of desktop window.
  if (m_hWnd != 0) {
    redraw();
  }
}

POINTS DesktopWindow::getViewerCoord(long xPos, long yPos)
{
  Rect rect;
  POINTS p;

  m_scManager.getDestinationRect(&rect);
  // it checks this point in the rect
  if (!rect.isPointInRect(xPos, yPos)) {
    p.x = -1;
    p.y = -1;
    return p;
  }
  p = m_scManager.transformDispToScr(xPos, yPos);
  p.x = static_cast<SHORT>(max(0, min((int)p.x, m_serverDimension.width - 1)));
  p.y = static_cast<SHORT>(max(0, min((int)p.y, m_serverDimension.height - 1)));
  return p;
}

Rect DesktopWindow::getViewerGeometry()
{
  Rect viewerRect;
  viewerRect.setHeight(m_scManager.getVertPoints());
  viewerRect.setWidth(m_scManager.getHorzPoints());
  if (viewerRect.area() == 0) {
    viewerRect.setWidth(m_serverDimension.width);
    viewerRect.setHeight(m_serverDimension.height);
  }
  return viewerRect;
}

Rect DesktopWindow::getFrameBufferGeometry()
{
  AutoLock al(&m_bufferLock);
  return m_serverDimension.getRect();
}

void DesktopWindow::getServerGeometry(Rect *rect, int *pixelsize)
{
  AutoLock al(&m_bufferLock);
  if (rect != 0) {
    *rect = m_serverDimension.getRect();
  }
  if (pixelsize != 0) {
    *pixelsize = m_framebuffer.getBitsPerPixel();
  }
}

void DesktopWindow::onRfbKeySymEvent(unsigned int rfbKeySym, bool down)
{
  sendKeyboardEvent(down, rfbKeySym);
}

void DesktopWindow::setCtrlState(const bool ctrlState)
{
  m_ctrlDown = ctrlState;
}

void DesktopWindow::setAltState(const bool altState)
{
  m_altDown = altState;
}

bool DesktopWindow::getCtrlState() const
{
  return m_ctrlDown;
}

bool DesktopWindow::getAltState() const
{
  return m_altDown;
}

void DesktopWindow::sendKey(WCHAR key, bool pressed)
{
  if (m_keyboardReleased) return;
  m_rfbKeySym->sendModifier(static_cast<unsigned char>(key), pressed);
}

void DesktopWindow::sendCtrlAltDel()
{
  if (m_keyboardReleased) return;
  m_rfbKeySym->sendCtrlAltDel();
}

void DesktopWindow::releaseRemoteKeys()
{
  // The same state the WM_KILLFOCUS handler clears: the latches of the
  // toolbar, the scan code of a dropped local key-down and every key the
  // server has pressed.
  m_ctrlDown = false;
  m_altDown = false;
  m_droppedLocalScan = -1;
  m_rfbKeySym->processFocusLoss();
}

void DesktopWindow::setKeyboardReleased(bool released)
{
  if (released == m_keyboardReleased) return;
  // Release before closing the output gate so the server receives the ups.
  if (released) releaseRemoteKeys();
  m_keyboardReleased = released;
  m_keysHeldLocally.reset();
  if (!released) {
    for (unsigned key = 1; key < 256; ++key) {
      if (GetAsyncKeyState(key) & 0x8000) m_keysHeldLocally.set(key);
    }
  }
}

void DesktopWindow::sendKeyboardEvent(bool downFlag, UINT32 key)
{
  if (m_keyboardReleased || m_conConf->isViewOnly()) {
    return;
  }

  // If pointer to viewer core is 0, then exit.
  if (m_viewerCore == 0) {
    return;
  }

  // Trying send keyboard event...
  try {
    m_viewerCore->sendKeyboardEvent(downFlag, key);
  } catch (const Exception &exception) {
    m_logWriter->detail(_T("Error in DesktopWindow::sendKeyboardEvent(): %s"),
                        exception.getMessage());
  }
}

void DesktopWindow::sendPointerEvent(UINT8 buttonMask, const Point *position)
{
  if (m_conConf->isViewOnly()) {
    return;
  }

  // If pointer to viewer core is 0, then exit.
  if (m_viewerCore == 0) {
    return;
  }

  // Trying send pointer event...
  try {
    m_viewerCore->sendPointerEvent(buttonMask, position);
  } catch (const Exception &exception) {
    m_logWriter->detail(_T("Error in DesktopWindow::sendPointerEvent(): %s"),
                        exception.getMessage());
  }
}

void DesktopWindow::sendCutTextEvent(const StringStorage *cutText)
{
  if (!m_conConf->isClipboardEnabled()) {
    return;
  }

  // If pointer to viewer core is 0, then exit.
  if (m_viewerCore == 0) {
    return;
  }

  // Trying send cut-text event...
  try {
    m_viewerCore->sendCutTextEvent(cutText);
  } catch (const Exception &exception) {
    m_logWriter->detail(_T("Error in DesktopWindow::sendCutTextEvent(): %s"),
                        exception.getMessage());
  }
}
