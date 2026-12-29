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
// Added for FarSightVNC on 2026-12-29: the file transfer window (see
// FileTransferWindow.h). It replaces FileTransferMainDialog, whose calls of
// FileTransferCore it keeps one for one.
//

#include "FileTransferWindow.h"

#include "NewFolderDialog.h"
#include "resource.h"

#include "file/File.h"
#include "gui/DpiUtils.h"
#include "gui/d2d/MenuIcons.h"
#include "gui/d2d/Theme.h"
#include "shell/Language.h"
#include "shell/UiText.h"
#include "util/DateTime.h"
#include "win-system/WindowsApplication.h"

#include <CommCtrl.h>
#include <shellapi.h>

#include <algorithm>
#include <cwctype>

using fsv::i18n::T;
using fsv::i18n::tr;
using namespace fsv::ft;

namespace {

const wchar_t kWindowClassName[] = L"FsvFileTransfer";

// Messages of the window to itself: what the connection thread reports.
const UINT WM_FT_FINISHED = WM_APP + 1;  // wParam: state, lParam: result.
const UINT WM_FT_PROGRESS = WM_APP + 2;
const UINT WM_FT_TEXT = WM_APP + 3;      // wParam: 1 error, lParam: std::wstring*.
const UINT WM_FT_STARTED = WM_APP + 4;
const UINT WM_FT_PROMPT_CANCEL = WM_APP + 5;

// FileTransferCore states (FileTransferCore.h, protected there) that end a
// copy: the transfers of the list.
const int kFileListState = 0x1;
const int kUploadState = 0x6;
const int kDownloadState = 0x7;

const UINT_PTR kListSubclass = 1;
const UINT_PTR kHeaderSubclass = 2;
const UINT_PTR kEditSubclass = 3;
const UINT_PTR kTipId = 1;

// Sizes in DIPs.
const float kPad = 16.0f;
const float kHeaderHeight = 56.0f;
const float kStatusHeight = 30.0f;
const float kCenterWidth = 76.0f;
const float kPaneTitleHeight = 40.0f;
const float kPaneToolbarHeight = 42.0f;
const float kButton = 30.0f;
const float kIcon = 16.0f;
const float kArrowButton = 44.0f;
const float kQueueHeading = 38.0f;
const float kJobRow = 50.0f;
const float kCardRadius = 8.0f;
const float kMinWidth = 820.0f;
const float kMinHeight = 560.0f;
const float kRowHeight = 30.0f;

// Commands of the context menu.
enum MenuCommand
{
  MENU_OPEN = 1,
  MENU_TRANSFER,
  MENU_RENAME,
  MENU_DELETE,
  MENU_NEW_FOLDER,
  MENU_COPY_PATH,
  MENU_REFRESH
};

COLORREF gdi(ThemeColor color)
{
  return RGB((color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF);
}

bool contains(const D2D1_RECT_F &rect, float x, float y)
{
  return x >= rect.left && x < rect.right && y >= rect.top && y < rect.bottom;
}

D2D1_RECT_F centered(const D2D1_RECT_F &box, float size)
{
  float cx = (box.left + box.right) / 2.0f;
  float cy = (box.top + box.bottom) / 2.0f;
  return D2D1::RectF(cx - size / 2.0f, cy - size / 2.0f, cx + size / 2.0f, cy + size / 2.0f);
}

std::wstring format(const wchar_t *pattern, ...)
{
  wchar_t buffer[1024];
  va_list args;
  va_start(args, pattern);
  _vsnwprintf_s(buffer, _countof(buffer), _TRUNCATE, pattern, args);
  va_end(args);
  return buffer;
}

// Milliseconds of a steady clock.
UINT64 nowMs()
{
  static LARGE_INTEGER frequency = { 0 };
  if (frequency.QuadPart == 0) {
    QueryPerformanceFrequency(&frequency);
  }
  LARGE_INTEGER counter;
  QueryPerformanceCounter(&counter);
  return static_cast<UINT64>(counter.QuadPart * 1000 / frequency.QuadPart);
}

// The name of the new folder or the new name of an item, localized, on the
// legacy dialog of the TightVNC file transfer (it checks the name).
class NameDialog : public NewFolderDialog
{
public:
  NameDialog(Control *parent, T title, T label) : NewFolderDialog(parent), m_titleText(title),
    m_labelText(label) {}

protected:
  virtual BOOL onInitDialog()
  {
    NewFolderDialog::onInitDialog();
    m_label.setText(tr(m_labelText));
    m_ctrlThis.setText(tr(m_titleText));
    SetDlgItemTextW(m_ctrlThis.getWindow(), IDCANCEL,
                    fsv::i18n::language() == fsv::i18n::Language::Portuguese ? L"Cancelar"
                                                                            : L"Cancel");
    return TRUE;
  }

private:
  T m_titleText;
  T m_labelText;
};

} // namespace

FileTransferWindow::Pane::Pane()
: list(0),
  edit(0),
  sortColumn(0),
  ascending(true),
  loading(false),
  loaded(false),
  pendingPush(false),
  hotItem(-1),
  card(D2D1::RectF()),
  pathBox(D2D1::RectF()),
  firstCrumb(0)
{
}

FileTransferWindow::FileTransferWindow(FileTransferCore *core, HWND owner,
                                       const TCHAR *sessionName)
: FileTransferInterface(core),
  m_core(core),
  m_hwnd(0),
  m_owner(owner),
  m_session(sessionName != 0 ? sessionName : L""),
  m_tooltip(0),
  m_listFont(0),
  m_headerFont(0),
  m_fieldBrush(0),
  m_icons(0),
  m_folderIcon(-1),
  m_fileIcon(-1),
  m_rowHeight(0),
  m_hotKind(PART_NONE),
  m_hotSide(-1),
  m_hotIndex(0),
  m_header(D2D1::RectF()),
  m_center(D2D1::RectF()),
  m_queue(D2D1::RectF()),
  m_status(D2D1::RectF()),
  m_activeSide(LOCAL),
  m_nextJobId(1),
  m_runningJobId(0),
  m_queueScroll(0),
  m_statusError(false),
  m_isClosing(false),
  m_trackingMouse(false),
  m_endingEdit(false),
  m_pressKind(PART_NONE),
  m_pressSide(-1),
  m_pressIndex(0),
  m_progressCopied(0),
  m_progressTotal(0),
  m_progressPosted(false),
  m_dragSide(-1),
  m_dropSide(-1),
  m_dropItem(-1)
{
  m_panes[REMOTE].folder = L"/";
}

FileTransferWindow::~FileTransferWindow()
{
  if (m_hwnd != 0) {
    DestroyWindow(m_hwnd);
  }
}

bool FileTransferWindow::registerClass()
{
  WNDCLASSEXW wc;
  if (GetClassInfoExW(GetModuleHandle(0), kWindowClassName, &wc)) {
    return true;
  }
  ZeroMemory(&wc, sizeof(wc));
  wc.cbSize = sizeof(wc);
  wc.style = CS_DBLCLKS;
  wc.lpfnWndProc = windowProc;
  wc.hInstance = GetModuleHandle(0);
  wc.hCursor = LoadCursor(0, IDC_ARROW);
  wc.hIcon = LoadIcon(GetModuleHandle(0), MAKEINTRESOURCE(IDI_APPICON));
  wc.lpszClassName = kWindowClassName;
  return RegisterClassExW(&wc) != 0;
}

void FileTransferWindow::show()
{
  if (m_hwnd == 0) {
    create();
  }
  if (m_hwnd == 0) {
    return;
  }
  if (IsIconic(m_hwnd)) {
    ShowWindow(m_hwnd, SW_RESTORE);
  }
  ShowWindow(m_hwnd, SW_SHOW);
  SetForegroundWindow(m_hwnd);
}

void FileTransferWindow::setOwner(HWND owner)
{
  m_owner = owner;
  if (m_hwnd != 0) {
    SetWindowLongPtr(m_hwnd, GWLP_HWNDPARENT, reinterpret_cast<LONG_PTR>(owner));
  }
}

void FileTransferWindow::create()
{
  if (!registerClass()) {
    return;
  }
  UINT dpi = DpiUtils::getDpiForWindow(m_owner);
  int width = DpiUtils::scale(1120, dpi);
  int height = DpiUtils::scale(760, dpi);
  MONITORINFO info = { sizeof(info) };
  RECT work = { 0, 0, width, height };
  if (GetMonitorInfo(MonitorFromWindow(m_owner, MONITOR_DEFAULTTONEAREST), &info)) {
    work = info.rcWork;
  }
  width = (std::min)(width, static_cast<int>(work.right - work.left));
  height = (std::min)(height, static_cast<int>(work.bottom - work.top));
  int x = work.left + (work.right - work.left - width) / 2;
  int y = work.top + (work.bottom - work.top - height) / 2;
  std::wstring title = m_session.empty() ? std::wstring(tr(T::FtWindowTitle))
                                         : format(tr(T::FtWindowTitleSession), m_session.c_str());
  CreateWindowExW(0, kWindowClassName, title.c_str(),
                  WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_CLIPSIBLINGS, x, y, width, height,
                  m_owner, 0, GetModuleHandle(0), this);
  if (m_hwnd == 0) {
    return;
  }
  m_control.setWindow(m_hwnd);
  m_fileExistDialog.setParent(&m_control);
  m_chrome.attach(m_hwnd, DpiUtils::getDpiForWindow(m_hwnd));
  RECT client;
  GetClientRect(m_hwnd, &client);
  m_chrome.resize(client.right, client.bottom);
  Theme::applyWindowDarkMode(m_hwnd);
  updateFonts();
  createLists();

  m_tooltip = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, 0,
                              WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX,
                              CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
                              m_hwnd, 0, GetModuleHandle(0), 0);
  if (m_tooltip != 0) {
    TOOLINFOW tool;
    ZeroMemory(&tool, sizeof(tool));
    tool.cbSize = sizeof(tool);
    tool.uFlags = TTF_SUBCLASS;
    tool.hwnd = m_hwnd;
    tool.uId = kTipId;
    tool.lpszText = const_cast<wchar_t *>(L"");
    SendMessage(m_tooltip, TTM_ADDTOOLW, 0, reinterpret_cast<LPARAM>(&tool));
    SendMessage(m_tooltip, TTM_SETMAXTIPWIDTH, 0, DpiUtils::scale(360, dpi));
  }
  applyTheme();
  layout();
  setStatus(tr(T::FtStatusReady), false);

  // The same first listings as the TightVNC dialog: the drives of this PC
  // and the root of the remote computer.
  listLocal(L"", false, L"");
  listRemote(L"/", false, L"");
  SetFocus(m_panes[LOCAL].list);
}

void FileTransferWindow::updateFonts()
{
  UINT dpi = m_chrome.getDpi();
  if (m_listFont != 0) {
    DeleteObject(m_listFont);
  }
  if (m_headerFont != 0) {
    DeleteObject(m_headerFont);
  }
  m_listFont = CreateFontW(-DpiUtils::scale(13, dpi), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                           DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                           CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
  m_headerFont = CreateFontW(-DpiUtils::scale(12, dpi), 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE,
                             FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
  m_rowHeight = DpiUtils::scale(static_cast<int>(kRowHeight), dpi);
}

void FileTransferWindow::createLists()
{
  if (m_icons == 0) {
    SHFILEINFOW info;
    ZeroMemory(&info, sizeof(info));
    m_icons = reinterpret_cast<HIMAGELIST>(
      SHGetFileInfoW(L"folder", FILE_ATTRIBUTE_DIRECTORY, &info, sizeof(info),
                     SHGFI_SYSICONINDEX | SHGFI_SMALLICON | SHGFI_USEFILEATTRIBUTES));
    m_folderIcon = info.iIcon;
    ZeroMemory(&info, sizeof(info));
    SHGetFileInfoW(L"file", FILE_ATTRIBUTE_NORMAL, &info, sizeof(info),
                   SHGFI_SYSICONINDEX | SHGFI_SMALLICON | SHGFI_USEFILEATTRIBUTES);
    m_fileIcon = info.iIcon;
  }
  for (int side = LOCAL; side <= REMOTE; side++) {
    Pane &pane = m_panes[side];
    // Owner data (the items stay in pane.items) and owner draw (rows as tall
    // as the rest of the window, the colors of the theme).
    pane.list = CreateWindowExW(0, WC_LISTVIEWW, side == LOCAL ? tr(T::FtThisPc) : tr(T::FtRemotePc),
                                WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_CLIPSIBLINGS | LVS_REPORT |
                                LVS_SHOWSELALWAYS | LVS_OWNERDATA | LVS_OWNERDRAWFIXED,
                                0, 0, 0, 0, m_hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(100 + side)),
                                GetModuleHandle(0), 0);
    if (pane.list == 0) {
      continue;
    }
    ListView_SetExtendedListViewStyle(pane.list, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    SendMessage(pane.list, WM_SETFONT, reinterpret_cast<WPARAM>(m_listFont), TRUE);
    const T columns[] = { T::FtColName, T::FtColSize, T::FtColModified };
    for (int c = 0; c < 3; c++) {
      LVCOLUMNW column;
      ZeroMemory(&column, sizeof(column));
      column.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT | LVCF_SUBITEM;
      column.fmt = c == 1 ? LVCFMT_RIGHT : LVCFMT_LEFT;
      column.cx = 100;
      column.iSubItem = c;
      column.pszText = const_cast<wchar_t *>(tr(columns[c]));
      SendMessage(pane.list, LVM_INSERTCOLUMNW, c, reinterpret_cast<LPARAM>(&column));
    }
    SetWindowSubclass(pane.list, listProc, kListSubclass, reinterpret_cast<DWORD_PTR>(this));
    HWND header = ListView_GetHeader(pane.list);
    if (header != 0) {
      SendMessage(header, WM_SETFONT, reinterpret_cast<WPARAM>(m_headerFont), TRUE);
      SetWindowSubclass(header, headerProc, kHeaderSubclass, reinterpret_cast<DWORD_PTR>(this));
    }
    if (side == REMOTE) {
      // Files dropped from Windows Explorer are sent to the remote computer.
      DragAcceptFiles(pane.list, TRUE);
    }
    ListView_SetItemCountEx(pane.list, static_cast<int>(pane.items.size()), LVSICF_NOSCROLL);

    if (pane.edit == 0) {
      pane.edit = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | ES_AUTOHSCROLL | WS_TABSTOP, 0, 0, 0, 0,
                                  m_hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(110 + side)),
                                  GetModuleHandle(0), 0);
      SetWindowSubclass(pane.edit, editProc, kEditSubclass, reinterpret_cast<DWORD_PTR>(this));
    }
    if (pane.edit != 0) {
      SendMessage(pane.edit, WM_SETFONT, reinterpret_cast<WPARAM>(m_listFont), TRUE);
    }
  }
}

void FileTransferWindow::destroyLists()
{
  for (int side = LOCAL; side <= REMOTE; side++) {
    if (m_panes[side].list != 0) {
      DestroyWindow(m_panes[side].list);
      m_panes[side].list = 0;
    }
  }
}

void FileTransferWindow::applyTheme()
{
  const ThemeTokens &theme = currentTheme();
  if (m_fieldBrush != 0) {
    DeleteObject(m_fieldBrush);
  }
  m_fieldBrush = CreateSolidBrush(gdi(theme.field));
  Theme::applyWindowDarkMode(m_hwnd);
  for (int side = LOCAL; side <= REMOTE; side++) {
    Pane &pane = m_panes[side];
    if (pane.list != 0) {
      // The scroll bars follow the theme; the rows are drawn here.
      Theme::applyControlTheme(pane.list);
      ListView_SetBkColor(pane.list, gdi(theme.card));
      InvalidateRect(pane.list, 0, TRUE);
      HWND header = ListView_GetHeader(pane.list);
      if (header != 0) {
        InvalidateRect(header, 0, TRUE);
      }
    }
    if (pane.edit != 0) {
      Theme::applyControlTheme(pane.edit);
    }
  }
  invalidate();
}

void FileTransferWindow::applyTexts()
{
  std::wstring title = m_session.empty() ? std::wstring(tr(T::FtWindowTitle))
                                         : format(tr(T::FtWindowTitleSession), m_session.c_str());
  SetWindowTextW(m_hwnd, title.c_str());
  const T columns[] = { T::FtColName, T::FtColSize, T::FtColModified };
  for (int side = LOCAL; side <= REMOTE; side++) {
    if (m_panes[side].list == 0) {
      continue;
    }
    for (int c = 0; c < 3; c++) {
      LVCOLUMNW column;
      ZeroMemory(&column, sizeof(column));
      column.mask = LVCF_TEXT;
      column.pszText = const_cast<wchar_t *>(tr(columns[c]));
      SendMessage(m_panes[side].list, LVM_SETCOLUMNW, c, reinterpret_cast<LPARAM>(&column));
    }
    InvalidateRect(m_panes[side].list, 0, FALSE);
  }
  layout();
}

bool FileTransferWindow::comma() const
{
  return fsv::i18n::language() == fsv::i18n::Language::Portuguese;
}

float FileTransferWindow::queueHeight() const
{
  RECT client;
  GetClientRect(m_hwnd, &client);
  float height = m_chrome.pixelsToDips(client.bottom);
  float wanted = kQueueHeading + kJobRow * 3.0f + 8.0f;
  float room = height * 0.32f;
  return (std::max)(kQueueHeading + kJobRow + 8.0f, (std::min)(wanted, room));
}

void FileTransferWindow::layout()
{
  if (m_hwnd == 0) {
    return;
  }
  RECT client;
  GetClientRect(m_hwnd, &client);
  float width = m_chrome.pixelsToDips(client.right);
  float height = m_chrome.pixelsToDips(client.bottom);
  m_header = D2D1::RectF(0.0f, 0.0f, width, kHeaderHeight);
  m_status = D2D1::RectF(0.0f, height - kStatusHeight, width, height);
  float queueTop = m_status.top - 10.0f - queueHeight();
  m_queue = D2D1::RectF(kPad, queueTop, width - kPad, m_status.top - 10.0f);
  float bodyTop = kHeaderHeight;
  float bodyBottom = queueTop - 12.0f;
  float paneWidth = (width - 2.0f * kPad - kCenterWidth) / 2.0f;
  m_panes[LOCAL].card = D2D1::RectF(kPad, bodyTop, kPad + paneWidth, bodyBottom);
  m_panes[REMOTE].card = D2D1::RectF(width - kPad - paneWidth, bodyTop, width - kPad, bodyBottom);
  m_center = D2D1::RectF(m_panes[LOCAL].card.right, bodyTop, m_panes[REMOTE].card.left, bodyBottom);

  m_parts.clear();
  for (int side = LOCAL; side <= REMOTE; side++) {
    layoutPaneChrome(side);
    Pane &pane = m_panes[side];
    D2D1_RECT_F list = D2D1::RectF(pane.card.left + 1.0f,
                                   pane.card.top + kPaneTitleHeight + kPaneToolbarHeight,
                                   pane.card.right - 1.0f, pane.card.bottom - kCardRadius / 2.0f);
    int left = m_chrome.dipsToPixels(list.left);
    int top = m_chrome.dipsToPixels(list.top);
    int right = m_chrome.dipsToPixels(list.right);
    int bottom = m_chrome.dipsToPixels(list.bottom);
    if (pane.list != 0) {
      SetWindowPos(pane.list, 0, left, top, (std::max)(0, right - left), (std::max)(0, bottom - top),
                   SWP_NOZORDER | SWP_NOACTIVATE);
      RECT listClient;
      GetClientRect(pane.list, &listClient);
      int sizeWidth = DpiUtils::scale(90, m_chrome.getDpi());
      int dateWidth = DpiUtils::scale(176, m_chrome.getDpi());
      int scroll = DpiUtils::getSystemMetrics(SM_CXVSCROLL, m_chrome.getDpi());
      int nameWidth = (std::max)(DpiUtils::scale(80, m_chrome.getDpi()),
                                 static_cast<int>(right - left) - sizeWidth - dateWidth - scroll - 2);
      ListView_SetColumnWidth(pane.list, 0, nameWidth);
      ListView_SetColumnWidth(pane.list, 1, sizeWidth);
      ListView_SetColumnWidth(pane.list, 2, dateWidth);
    }
    if (pane.edit != 0) {
      D2D1_RECT_F box = pane.pathBox;
      int ex = m_chrome.dipsToPixels(box.left + 8.0f);
      int ey = m_chrome.dipsToPixels(box.top + 6.0f);
      SetWindowPos(pane.edit, 0, ex, ey, m_chrome.dipsToPixels(box.right - 4.0f) - ex,
                   m_chrome.dipsToPixels(box.bottom - 5.0f) - ey, SWP_NOZORDER | SWP_NOACTIVATE);
    }
  }

  // The arrows between the panes, centered on the lists.
  float listTop = m_panes[LOCAL].card.top + kPaneTitleHeight + kPaneToolbarHeight;
  float cy = (listTop + m_center.bottom) / 2.0f;
  float cx = (m_center.left + m_center.right) / 2.0f;
  float half = kArrowButton / 2.0f;
  Part send = { PART_SEND, LOCAL, 0, D2D1::RectF(cx - half, cy - 58.0f, cx + half, cy - 58.0f + kArrowButton),
                canTransfer(LOCAL) };
  Part receive = { PART_RECEIVE, REMOTE, 0, D2D1::RectF(cx - half, cy + 14.0f, cx + half, cy + 14.0f + kArrowButton),
                   canTransfer(REMOTE) };
  m_parts.push_back(send);
  m_parts.push_back(receive);

  // The transfers: "Clear finished" and a cancel button per visible row.
  bool finished = false;
  for (const Job &job : m_jobs) {
    finished = finished || (job.state != JOB_QUEUED && job.state != JOB_RUNNING);
  }
  if (finished) {
    Part clear = { PART_CLEAR, -1, 0,
                   D2D1::RectF(m_queue.right - 140.0f, m_queue.top + 6.0f, m_queue.right - 12.0f,
                               m_queue.top + kQueueHeading - 6.0f), true };
    m_parts.push_back(clear);
  }
  float rowTop = m_queue.top + kQueueHeading;
  size_t visible = static_cast<size_t>((std::max)(0.0f, (m_queue.bottom - rowTop) / kJobRow));
  if (m_queueScroll + visible > m_jobs.size()) {
    m_queueScroll = m_jobs.size() > visible ? m_jobs.size() - visible : 0;
  }
  for (size_t i = m_queueScroll; i < m_jobs.size() && i < m_queueScroll + visible; i++) {
    float top = rowTop + (i - m_queueScroll) * kJobRow;
    Part cancel = { PART_JOB_CANCEL, -1, i,
                    D2D1::RectF(m_queue.right - 12.0f - kButton, top + (kJobRow - kButton) / 2.0f,
                                m_queue.right - 12.0f, top + (kJobRow + kButton) / 2.0f), true };
    m_parts.push_back(cancel);
  }
  invalidate();
}

void FileTransferWindow::layoutPaneChrome(int side)
{
  Pane &pane = m_panes[side];
  float top = pane.card.top + kPaneTitleHeight + (kPaneToolbarHeight - kButton) / 2.0f - 2.0f;
  float x = pane.card.left + 10.0f;
  bool idle = m_core->isNothingState();
  bool atRoot = side == LOCAL ? pane.folder.empty() : pane.folder == L"/";
  bool remoteReady = side == LOCAL || (idle && !pane.loading);
  Part back = { PART_BACK, side, 0, D2D1::RectF(x, top, x + kButton, top + kButton),
                !pane.back.empty() && remoteReady };
  x += kButton + 2.0f;
  Part up = { PART_UP, side, 0, D2D1::RectF(x, top, x + kButton, top + kButton), !atRoot && remoteReady };
  x += kButton + 6.0f;
  float right = pane.card.right - 10.0f;
  const OperationSupport &ops = m_core->getSupportedOps();
  bool canMkdir = side == LOCAL ? !atRoot : (remoteReady && ops.isMkDirSupported());
  Part newFolder = { PART_NEW_FOLDER, side, 0, D2D1::RectF(right - kButton, top, right, top + kButton), canMkdir };
  right -= kButton + 2.0f;
  Part refresh = { PART_REFRESH, side, 0, D2D1::RectF(right - kButton, top, right, top + kButton), remoteReady };
  right -= kButton + 6.0f;
  pane.pathBox = D2D1::RectF(x, top, right, top + kButton);
  m_parts.push_back(back);
  m_parts.push_back(up);
  m_parts.push_back(refresh);
  m_parts.push_back(newFolder);

  // The crumbs: the root ("This PC" or "Remote PC") and the folders; when
  // they do not fit, the first folders give way to "...".
  pane.crumbs.clear();
  pane.crumbs.push_back(Crumb{ side == LOCAL ? tr(T::FtThisPc) : tr(T::FtRemotePc),
                               side == LOCAL ? L"" : L"/" });
  std::vector<Crumb> rest = side == LOCAL ? localCrumbs(pane.folder) : remoteCrumbs(pane.folder);
  pane.crumbs.insert(pane.crumbs.end(), rest.begin(), rest.end());
  const ThemeTokens &theme = currentTheme();
  float fontSize = theme.fontSizeSmall + 1.0f;
  std::vector<float> widths;
  for (const Crumb &crumb : pane.crumbs) {
    // Room for the label and its padding, a little more than measured so
    // that DirectWrite never cuts it.
    widths.push_back(m_chrome.measureText(crumb.label.c_str(), fontSize) + 16.0f);
  }
  widths[0] += kIcon + 4.0f;
  float separator = 14.0f;
  float room = pane.pathBox.right - pane.pathBox.left - 8.0f;
  float total = 0.0f;
  for (float w : widths) {
    total += w + separator;
  }
  pane.firstCrumb = 1;
  float ellipsis = m_chrome.measureText(L"\x2026", fontSize) + 12.0f + separator;
  while (total > room && pane.firstCrumb + 1 < pane.crumbs.size()) {
    total -= widths[pane.firstCrumb] + separator;
    if (pane.firstCrumb == 1) {
      total += ellipsis;
    }
    pane.firstCrumb++;
  }
  pane.crumbRects.assign(pane.crumbs.size(), D2D1::RectF());
  float cx = pane.pathBox.left + 4.0f;
  float cTop = pane.pathBox.top + 3.0f;
  float cBottom = pane.pathBox.bottom - 3.0f;
  for (size_t i = 0; i < pane.crumbs.size(); i++) {
    if (i != 0 && i < pane.firstCrumb) {
      if (i == 1) {
        cx += ellipsis;
      }
      continue;
    }
    float w = (std::min)(widths[i], pane.pathBox.right - 4.0f - cx);
    if (w <= 0.0f) {
      break;
    }
    pane.crumbRects[i] = D2D1::RectF(cx, cTop, cx + w, cBottom);
    bool last = i + 1 == pane.crumbs.size();
    Part crumb = { PART_CRUMB, side, i, pane.crumbRects[i], !last && remoteReady };
    m_parts.push_back(crumb);
    cx += w + separator;
  }
  Part path = { PART_PATH, side, 0, D2D1::RectF((std::min)(cx, pane.pathBox.right), pane.pathBox.top,
                                                pane.pathBox.right, pane.pathBox.bottom), remoteReady };
  m_parts.push_back(path);
}

void FileTransferWindow::invalidate()
{
  if (m_hwnd != 0) {
    InvalidateRect(m_hwnd, 0, FALSE);
  }
}

void FileTransferWindow::invalidatePane(int side)
{
  if (m_panes[side].list != 0) {
    InvalidateRect(m_panes[side].list, 0, FALSE);
  }
  invalidate();
}

void FileTransferWindow::paint()
{
  PAINTSTRUCT ps;
  BeginPaint(m_hwnd, &ps);
  if (m_chrome.beginDraw()) {
    const ThemeTokens &theme = currentTheme();
    m_chrome.clear(theme.background);
    // Header: the logo, the title and the session.
    D2D1_RECT_F logo = D2D1::RectF(kPad, 16.0f, kPad + 24.0f, 40.0f);
    m_chrome.drawIconResource(IDI_APPICON, logo);
    float titleWidth = m_chrome.measureText(tr(T::FtWindowTitle), theme.fontSizeTitle + 2.0f,
                                            DWRITE_FONT_WEIGHT_SEMI_BOLD);
    m_chrome.drawText(tr(T::FtWindowTitle), D2D1::RectF(logo.right + 10.0f, 12.0f,
                                                        logo.right + 14.0f + titleWidth, 44.0f),
                      theme.text, theme.fontSizeTitle + 2.0f, DWRITE_FONT_WEIGHT_SEMI_BOLD);
    if (!m_session.empty()) {
      float sx = logo.right + 24.0f + titleWidth;
      m_chrome.fillEllipse(D2D1::Point2F(sx - 7.0f, 28.0f), 2.0f, 2.0f, theme.mutedText);
      m_chrome.drawText(m_session.c_str(), D2D1::RectF(sx + 2.0f, 12.0f, m_header.right - kPad, 44.0f),
                        theme.mutedText, theme.fontSizeBody);
    }
    paintPane(LOCAL);
    paintPane(REMOTE);
    paintCenter();
    paintQueue();
    paintStatus();
    m_chrome.endDraw();
  }
  EndPaint(m_hwnd, &ps);
}

void FileTransferWindow::paintIconButton(const Part &part, int icon, bool accent)
{
  const ThemeTokens &theme = currentTheme();
  bool hot = m_hotKind == part.kind && m_hotSide == part.side && m_hotIndex == part.index && part.enabled;
  bool pressed = hot && m_pressKind == part.kind && m_pressSide == part.side && m_pressIndex == part.index;
  if (accent) {
    ThemeColor fill = !part.enabled ? theme.control : pressed ? theme.accentPressed
                      : hot ? theme.accentHover : theme.accent;
    m_chrome.fillEllipse(D2D1::Point2F((part.rect.left + part.rect.right) / 2.0f,
                                       (part.rect.top + part.rect.bottom) / 2.0f),
                         (part.rect.right - part.rect.left) / 2.0f,
                         (part.rect.bottom - part.rect.top) / 2.0f, fill);
    m_chrome.drawSvgIcon(icon, centered(part.rect, 20.0f),
                         part.enabled ? theme.accentText : theme.disabledText);
    return;
  }
  if (hot) {
    m_chrome.fillRoundRect(part.rect, theme.cornerRadius, pressed ? theme.pressed : theme.hover);
  }
  m_chrome.drawSvgIcon(icon, centered(part.rect, kIcon),
                       part.enabled ? theme.text : theme.disabledText);
}

void FileTransferWindow::paintPane(int side)
{
  const ThemeTokens &theme = currentTheme();
  Pane &pane = m_panes[side];
  bool dropTarget = m_dragSide >= 0 && m_dropSide == side;
  m_chrome.fillShadow(pane.card, kCardRadius, 0x000000, theme.cardShadowOpacity, 8.0f, 2.0f);
  m_chrome.fillRoundRect(pane.card, kCardRadius, theme.card);
  bool focused = m_activeSide == side && GetActiveWindow() == m_hwnd;
  m_chrome.drawRoundRect(pane.card, kCardRadius,
                         dropTarget ? theme.accent : (focused ? theme.fieldBorder : theme.border),
                         dropTarget ? 2.0f : 1.0f);

  // Title row: the computer, its name and the count of items.
  D2D1_RECT_F icon = D2D1::RectF(pane.card.left + 14.0f, pane.card.top + 12.0f,
                                 pane.card.left + 14.0f + 18.0f, pane.card.top + 30.0f);
  m_chrome.drawSvgIcon(side == LOCAL ? IDR_LUCIDE_HARD_DRIVE : IDR_LUCIDE_MONITOR, icon,
                       focused ? theme.accent : theme.mutedText);
  const wchar_t *title = side == LOCAL ? tr(T::FtThisPc) : tr(T::FtRemotePc);
  m_chrome.drawText(title, D2D1::RectF(icon.right + 8.0f, pane.card.top + 6.0f, pane.card.right - 160.0f,
                                       pane.card.top + kPaneTitleHeight - 2.0f),
                    theme.text, theme.fontSizeBody, DWRITE_FONT_WEIGHT_SEMI_BOLD);
  std::wstring count;
  if (side == REMOTE && pane.loading) {
    count = tr(T::FtLoading);
  } else {
    unsigned selected = static_cast<unsigned>(selectedIndexes(side).size());
    unsigned items = static_cast<unsigned>(pane.items.size());
    count = selected != 0 ? format(tr(T::FtItemsSelected), items, selected) : format(tr(T::FtItems), items);
  }
  m_chrome.drawText(count.c_str(), D2D1::RectF(pane.card.right - 220.0f, pane.card.top + 6.0f,
                                               pane.card.right - 14.0f, pane.card.top + kPaneTitleHeight - 2.0f),
                    theme.mutedText, theme.fontSizeSmall, DWRITE_FONT_WEIGHT_NORMAL,
                    DWRITE_TEXT_ALIGNMENT_TRAILING);

  // Toolbar row.
  for (const Part &part : m_parts) {
    if (part.side != side) {
      continue;
    }
    switch (part.kind) {
    case PART_BACK:
      paintIconButton(part, IDR_LUCIDE_ARROW_LEFT, false);
      break;
    case PART_UP:
      paintIconButton(part, IDR_LUCIDE_ARROW_UP, false);
      break;
    case PART_REFRESH:
      paintIconButton(part, IDR_LUCIDE_REFRESH_CW, false);
      break;
    case PART_NEW_FOLDER:
      paintIconButton(part, IDR_LUCIDE_FOLDER_PLUS, false);
      break;
    default:
      break;
    }
  }
  // Path bar.
  bool editing = pane.edit != 0 && IsWindowVisible(pane.edit);
  m_chrome.fillRoundRect(pane.pathBox, theme.cornerRadius, theme.field);
  m_chrome.drawRoundRect(pane.pathBox, theme.cornerRadius, editing ? theme.accent : theme.fieldBorder,
                         editing ? 1.5f : 1.0f);
  if (!editing) {
    float fontSize = theme.fontSizeSmall + 1.0f;
    for (size_t i = 0; i < pane.crumbs.size(); i++) {
      const D2D1_RECT_F &rect = pane.crumbRects[i];
      if (rect.right <= rect.left) {
        continue;
      }
      bool last = i + 1 == pane.crumbs.size();
      bool hot = m_hotKind == PART_CRUMB && m_hotSide == side && m_hotIndex == i && !last;
      if (hot) {
        m_chrome.fillRoundRect(rect, theme.cornerRadius - 2.0f, theme.hover);
      }
      D2D1_RECT_F label = D2D1::RectF(rect.left + 6.0f, rect.top, rect.right - 6.0f, rect.bottom);
      if (i == 0) {
        D2D1_RECT_F rootIcon = D2D1::RectF(label.left, (rect.top + rect.bottom - 14.0f) / 2.0f,
                                           label.left + 14.0f, (rect.top + rect.bottom + 14.0f) / 2.0f);
        m_chrome.drawSvgIcon(side == LOCAL ? IDR_LUCIDE_HARD_DRIVE : IDR_LUCIDE_MONITOR, rootIcon,
                             theme.mutedText);
        label.left += kIcon + 4.0f;
      }
      m_chrome.drawText(pane.crumbs[i].label.c_str(), label, last ? theme.text : theme.mutedText,
                        fontSize, last ? DWRITE_FONT_WEIGHT_SEMI_BOLD : DWRITE_FONT_WEIGHT_NORMAL);
      if (!last) {
        D2D1_RECT_F sep = D2D1::RectF(rect.right, rect.top, rect.right + 14.0f, rect.bottom);
        m_chrome.drawText(L"\x203A", sep, theme.mutedText, fontSize + 2.0f, DWRITE_FONT_WEIGHT_NORMAL,
                          DWRITE_TEXT_ALIGNMENT_CENTER);
      }
      if (i == 0 && pane.firstCrumb > 1 && pane.crumbs.size() > 1) {
        D2D1_RECT_F more = D2D1::RectF(rect.right + 14.0f, rect.top,
                                       rect.right + 14.0f + m_chrome.measureText(L"\x2026", fontSize) + 12.0f,
                                       rect.bottom);
        m_chrome.drawText(L"\x2026", more, theme.mutedText, fontSize, DWRITE_FONT_WEIGHT_NORMAL,
                          DWRITE_TEXT_ALIGNMENT_CENTER);
        m_chrome.drawText(L"\x203A", D2D1::RectF(more.right, rect.top, more.right + 14.0f, rect.bottom),
                          theme.mutedText, fontSize + 2.0f, DWRITE_FONT_WEIGHT_NORMAL,
                          DWRITE_TEXT_ALIGNMENT_CENTER);
      }
    }
  }
}

void FileTransferWindow::paintCenter()
{
  const ThemeTokens &theme = currentTheme();
  for (const Part &part : m_parts) {
    if (part.kind != PART_SEND && part.kind != PART_RECEIVE) {
      continue;
    }
    bool send = part.kind == PART_SEND;
    paintIconButton(part, send ? IDR_LUCIDE_ARROW_RIGHT : IDR_LUCIDE_ARROW_LEFT, true);
    D2D1_RECT_F label = D2D1::RectF(m_center.left, part.rect.bottom + 2.0f, m_center.right,
                                    part.rect.bottom + 20.0f);
    m_chrome.drawText(tr(send ? T::FtSend : T::FtReceive), label,
                      part.enabled ? theme.text : theme.disabledText, theme.fontSizeSmall,
                      DWRITE_FONT_WEIGHT_NORMAL, DWRITE_TEXT_ALIGNMENT_CENTER);
  }
}

void FileTransferWindow::paintQueue()
{
  const ThemeTokens &theme = currentTheme();
  m_chrome.fillShadow(m_queue, kCardRadius, 0x000000, theme.cardShadowOpacity, 8.0f, 2.0f);
  m_chrome.fillRoundRect(m_queue, kCardRadius, theme.card);
  m_chrome.drawRoundRect(m_queue, kCardRadius, theme.border, 1.0f);
  m_chrome.drawText(tr(T::FtTransfers), D2D1::RectF(m_queue.left + 14.0f, m_queue.top + 4.0f,
                                                     m_queue.left + 400.0f, m_queue.top + kQueueHeading),
                    theme.text, theme.fontSizeBody, DWRITE_FONT_WEIGHT_SEMI_BOLD);
  for (const Part &part : m_parts) {
    if (part.kind == PART_CLEAR) {
      bool hot = m_hotKind == PART_CLEAR;
      m_chrome.drawText(tr(T::FtClearFinished), part.rect, hot ? theme.accentHover : theme.link,
                        theme.fontSizeSmall + 1.0f, DWRITE_FONT_WEIGHT_NORMAL,
                        DWRITE_TEXT_ALIGNMENT_TRAILING);
    }
  }
  float rowTop = m_queue.top + kQueueHeading;
  m_chrome.fillRect(D2D1::RectF(m_queue.left + 1.0f, rowTop - 1.0f, m_queue.right - 1.0f, rowTop),
                    theme.border);
  if (m_jobs.empty()) {
    m_chrome.drawText(tr(T::FtTransfersEmpty), D2D1::RectF(m_queue.left + 14.0f, rowTop,
                                                            m_queue.right - 14.0f, m_queue.bottom - 4.0f),
                      theme.mutedText, theme.fontSizeSmall + 1.0f, DWRITE_FONT_WEIGHT_NORMAL,
                      DWRITE_TEXT_ALIGNMENT_CENTER);
    return;
  }
  m_chrome.pushClip(D2D1::RectF(m_queue.left, rowTop, m_queue.right, m_queue.bottom - 2.0f));
  bool comma = this->comma();
  for (const Part &part : m_parts) {
    if (part.kind != PART_JOB_CANCEL || part.index >= m_jobs.size()) {
      continue;
    }
    const Job &job = m_jobs[part.index];
    float top = part.rect.top - (kJobRow - kButton) / 2.0f;
    D2D1_RECT_F row = D2D1::RectF(m_queue.left + 1.0f, top, m_queue.right - 1.0f, top + kJobRow);
    if (part.index != m_queueScroll) {
      m_chrome.fillRect(D2D1::RectF(row.left + 12.0f, row.top, row.right - 12.0f, row.top + 1.0f),
                        theme.border);
    }
    // Direction: an arrow to the right sends, to the left receives.
    D2D1_RECT_F badge = D2D1::RectF(row.left + 13.0f, row.top + 11.0f, row.left + 41.0f, row.top + 39.0f);
    bool failed = job.state == JOB_FAILED || job.state == JOB_DONE_ERRORS;
    bool done = job.state == JOB_DONE;
    ThemeColor badgeFill = failed ? theme.dangerSurface : done ? theme.successSurface : theme.selected;
    ThemeColor badgeIcon = failed ? theme.danger : done ? theme.success : theme.selectedText;
    m_chrome.fillRoundRect(badge, theme.cornerRadius, badgeFill);
    int icon = failed ? IDR_LUCIDE_CIRCLE_ALERT : done ? IDR_LUCIDE_CIRCLE_CHECK
               : job.upload ? IDR_LUCIDE_ARROW_RIGHT : IDR_LUCIDE_ARROW_LEFT;
    m_chrome.drawSvgIcon(icon, centered(badge, 16.0f), badgeIcon);

    float textLeft = badge.right + 12.0f;
    float textRight = part.rect.left - 12.0f;
    float statusWidth = (std::min)(380.0f, (textRight - textLeft) * 0.6f);
    // Line 1: what and where; the state at the right.
    std::wstring where = format(tr(T::FtJobSending),
                                (job.upload ? remoteDisplayPath(job.targetFolder) : job.targetFolder).c_str());
    std::wstring state;
    ThemeColor stateColor = theme.mutedText;
    switch (job.state) {
    case JOB_QUEUED:
      state = tr(T::FtJobQueued);
      break;
    case JOB_RUNNING:
      if (job.cancelRequested) {
        state = tr(T::FtJobCancelling);
      } else if (job.total == 0) {
        state = tr(T::FtJobStarting);
      } else {
        state = std::to_wstring(percentOf(job.copied, job.total)) + L"%  \x00B7  " +
                format(tr(T::FtJobProgress), formatSize((std::min)(job.copied, job.total), comma).c_str(),
                       formatSize(job.total, comma).c_str());
        if (job.rate.known()) {
          state += L"  \x00B7  " + formatSpeed(job.rate.rate(), comma);
          std::wstring left = formatDuration(job.rate.secondsLeft(job.total - (std::min)(job.copied, job.total)));
          if (!left.empty()) {
            state += L"  \x00B7  " + format(tr(T::FtJobLeft), left.c_str());
          }
        }
        stateColor = theme.text;
      }
      break;
    case JOB_DONE:
      state = format(tr(T::FtJobDone), formatSize(job.total, comma).c_str());
      stateColor = theme.success;
      break;
    case JOB_DONE_ERRORS:
      state = tr(T::FtJobDoneErrors);
      stateColor = theme.danger;
      break;
    case JOB_FAILED:
      state = tr(T::FtJobFailed);
      stateColor = theme.danger;
      break;
    case JOB_CANCELLED:
      state = tr(T::FtJobCancelled);
      break;
    }
    m_chrome.drawText(job.title.c_str(), D2D1::RectF(textLeft, row.top + 6.0f, textRight - statusWidth - 8.0f,
                                                     row.top + 26.0f),
                      theme.text, theme.fontSizeSmall + 1.0f, DWRITE_FONT_WEIGHT_SEMI_BOLD);
    m_chrome.drawText(state.c_str(), D2D1::RectF(textRight - statusWidth, row.top + 6.0f, textRight,
                                                 row.top + 26.0f),
                      stateColor, theme.fontSizeSmall, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_TEXT_ALIGNMENT_TRAILING);
    // Line 2: the progress bar while it runs, else where it went and the
    // first error.
    D2D1_RECT_F line2 = D2D1::RectF(textLeft, row.top + 28.0f, textRight, row.top + 46.0f);
    if (job.state == JOB_RUNNING) {
      float barTop = row.top + 32.0f;
      D2D1_RECT_F track = D2D1::RectF(textLeft, barTop, textRight, barTop + 5.0f);
      m_chrome.fillRoundRect(track, 2.5f, theme.switchOff);
      if (job.total != 0 && job.state == JOB_RUNNING) {
        float fraction = static_cast<float>((std::min)(job.copied, job.total)) / static_cast<float>(job.total);
        D2D1_RECT_F fill = D2D1::RectF(textLeft, barTop, textLeft + (textRight - textLeft) * fraction,
                                       barTop + 5.0f);
        if (fill.right > fill.left + 1.0f) {
          m_chrome.fillRoundRect(fill, 2.5f, theme.accent);
        }
      }
    } else if (!job.errors.empty()) {
      m_chrome.drawText(job.errors.front().c_str(), line2, theme.danger, theme.fontSizeSmall);
    } else {
      m_chrome.drawText(where.c_str(), line2, theme.mutedText, theme.fontSizeSmall);
    }
    // Cancel (a transfer that waits or runs) or remove (a finished one).
    bool active = job.state == JOB_QUEUED || job.state == JOB_RUNNING;
    Part button = part;
    button.enabled = !(job.state == JOB_RUNNING && job.cancelRequested);
    if (m_hotKind == PART_JOB_CANCEL && m_hotIndex == part.index && button.enabled) {
      m_chrome.fillRoundRect(button.rect, theme.cornerRadius, active ? theme.dangerSurface : theme.hover);
    }
    m_chrome.drawSvgIcon(active ? IDR_LUCIDE_X : IDR_LUCIDE_TRASH, centered(button.rect, 14.0f),
                         !button.enabled ? theme.disabledText : active ? theme.danger : theme.mutedText);
  }
  m_chrome.popClip();
}

void FileTransferWindow::paintStatus()
{
  const ThemeTokens &theme = currentTheme();
  m_chrome.fillRect(m_status, theme.statusBar);
  m_chrome.fillRect(D2D1::RectF(m_status.left, m_status.top, m_status.right, m_status.top + 1.0f), theme.border);
  float x = kPad;
  if (m_statusError) {
    D2D1_RECT_F icon = D2D1::RectF(x, m_status.top + 8.0f, x + 14.0f, m_status.top + 22.0f);
    m_chrome.drawSvgIcon(IDR_LUCIDE_CIRCLE_ALERT, icon, theme.danger);
    x += 20.0f;
  }
  const wchar_t *hint = L"Tab \x00B7 Enter \x00B7 Backspace \x00B7 F2 \x00B7 F5 \x00B7 Del";
  float hintWidth = m_chrome.measureText(hint, theme.fontSizeSmall);
  m_chrome.drawText(m_statusText.c_str(), D2D1::RectF(x, m_status.top, m_status.right - hintWidth - 2.0f * kPad,
                                                      m_status.bottom),
                    m_statusError ? theme.danger : theme.mutedText, theme.fontSizeSmall);
  m_chrome.drawText(hint, D2D1::RectF(m_status.right - hintWidth - kPad - 4.0f, m_status.top,
                                      m_status.right - kPad, m_status.bottom),
                    theme.mutedText, theme.fontSizeSmall, DWRITE_FONT_WEIGHT_NORMAL,
                    DWRITE_TEXT_ALIGNMENT_TRAILING);
}

void FileTransferWindow::paintListHeader(HWND header)
{
  PAINTSTRUCT ps;
  HDC dc = BeginPaint(header, &ps);
  if (dc == 0) {
    return;
  }
  const ThemeTokens &theme = currentTheme();
  RECT client;
  GetClientRect(header, &client);
  HBRUSH fill = CreateSolidBrush(gdi(theme.tableHeader));
  FillRect(dc, &client, fill);
  DeleteObject(fill);
  HBRUSH border = CreateSolidBrush(gdi(theme.border));
  RECT line = { client.left, client.bottom - 1, client.right, client.bottom };
  FillRect(dc, &line, border);
  int side = header == ListView_GetHeader(m_panes[REMOTE].list) ? REMOTE : LOCAL;
  HGDIOBJ oldFont = SelectObject(dc, m_headerFont);
  SetBkMode(dc, TRANSPARENT);
  int count = static_cast<int>(SendMessage(header, HDM_GETITEMCOUNT, 0, 0));
  int pad = DpiUtils::scale(10, m_chrome.getDpi());
  for (int i = 0; i < count; i++) {
    RECT rect;
    wchar_t caption[64] = { 0 };
    HDITEMW item;
    ZeroMemory(&item, sizeof(item));
    item.mask = HDI_TEXT | HDI_FORMAT;
    item.pszText = caption;
    item.cchTextMax = _countof(caption);
    if (!SendMessage(header, HDM_GETITEMRECT, i, reinterpret_cast<LPARAM>(&rect)) ||
        !SendMessage(header, HDM_GETITEMW, i, reinterpret_cast<LPARAM>(&item))) {
      continue;
    }
    if (i > 0) {
      RECT divider = { rect.left, rect.top + pad / 2, rect.left + 1, rect.bottom - pad / 2 };
      FillRect(dc, &divider, border);
    }
    bool sorted = m_panes[side].sortColumn == i;
    SetTextColor(dc, gdi(sorted ? theme.text : theme.mutedText));
    RECT text = rect;
    text.left += pad;
    text.right -= pad;
    bool right = (item.fmt & HDF_JUSTIFYMASK) == HDF_RIGHT;
    // The sort arrow next to the label.
    int arrow = DpiUtils::scale(8, m_chrome.getDpi());
    RECT measure = text;
    DrawTextW(dc, caption, -1, &measure, DT_SINGLELINE | DT_CALCRECT | DT_NOPREFIX);
    int labelWidth = measure.right - measure.left;
    if (sorted) {
      if (right) {
        text.right -= arrow + pad / 2;
      }
    }
    DrawTextW(dc, caption, -1, &text, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS |
              (right ? DT_RIGHT : DT_LEFT));
    if (sorted) {
      int ax = right ? static_cast<int>(rect.right) - pad - arrow : (std::min)(static_cast<int>(text.left) + labelWidth + pad / 2,
                                                             static_cast<int>(rect.right) - pad - arrow);
      int ay = (rect.top + rect.bottom) / 2;
      POINT points[3];
      if (m_panes[side].ascending) {
        points[0] = { ax, ay + arrow / 4 };
        points[1] = { ax + arrow, ay + arrow / 4 };
        points[2] = { ax + arrow / 2, ay - arrow / 4 - 1 };
      } else {
        points[0] = { ax, ay - arrow / 4 };
        points[1] = { ax + arrow, ay - arrow / 4 };
        points[2] = { ax + arrow / 2, ay + arrow / 4 + 1 };
      }
      HBRUSH arrowBrush = CreateSolidBrush(gdi(theme.mutedText));
      HGDIOBJ oldBrush = SelectObject(dc, arrowBrush);
      HGDIOBJ oldPen = SelectObject(dc, GetStockObject(NULL_PEN));
      Polygon(dc, points, 3);
      SelectObject(dc, oldPen);
      SelectObject(dc, oldBrush);
      DeleteObject(arrowBrush);
    }
  }
  DeleteObject(border);
  SelectObject(dc, oldFont);
  EndPaint(header, &ps);
}

void FileTransferWindow::drawListItem(int side, const DRAWITEMSTRUCT *item)
{
  const Pane &pane = m_panes[side];
  int index = static_cast<int>(item->itemID);
  if (index < 0 || index >= static_cast<int>(pane.items.size())) {
    return;
  }
  const ThemeTokens &theme = currentTheme();
  const FileInfo &info = pane.items[index];
  HDC dc = item->hDC;
  RECT row = item->rcItem;
  bool selected = (item->itemState & ODS_SELECTED) != 0;
  bool focusedList = GetFocus() == pane.list;
  bool drop = m_dragSide >= 0 && m_dropSide == side && m_dropItem == index;
  ThemeColor background = drop ? theme.selectedHover
                          : selected ? (focusedList ? theme.selected : theme.hover)
                          : pane.hotItem == index ? theme.rowHover : theme.card;
  HBRUSH brush = CreateSolidBrush(gdi(background));
  FillRect(dc, &row, brush);
  DeleteObject(brush);
  if (drop || ((item->itemState & ODS_FOCUS) && focusedList)) {
    HBRUSH frame = CreateSolidBrush(gdi(theme.accent));
    RECT inner = row;
    InflateRect(&inner, -1, 0);
    FrameRect(dc, &inner, frame);
    DeleteObject(frame);
  }
  HGDIOBJ oldFont = SelectObject(dc, m_listFont);
  SetBkMode(dc, TRANSPARENT);
  UINT dpi = m_chrome.getDpi();
  int pad = DpiUtils::scale(10, dpi);
  int x = row.left;
  for (int column = 0; column < 3; column++) {
    int width = ListView_GetColumnWidth(pane.list, column);
    RECT cell = { x + pad, row.top, x + width - pad, row.bottom };
    if (column == 0) {
      int iconSize = 16;
      int cx = 0;
      int cy = 0;
      if (m_icons != 0 && ImageList_GetIconSize(m_icons, &cx, &cy)) {
        iconSize = cx;
      }
      int icon = iconIndex(side, info);
      if (m_icons != 0 && icon >= 0) {
        ImageList_Draw(m_icons, icon, dc, cell.left, (row.top + row.bottom - iconSize) / 2, ILD_TRANSPARENT);
      }
      cell.left += iconSize + DpiUtils::scale(8, dpi);
      SetTextColor(dc, gdi(theme.text));
    } else {
      SetTextColor(dc, gdi(selected ? theme.text : theme.mutedText));
    }
    std::wstring text = itemText(side, index, column);
    DrawTextW(dc, text.c_str(), -1, &cell, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS |
              (column == 1 ? DT_RIGHT : DT_LEFT));
    x += width;
  }
  SelectObject(dc, oldFont);
}

void FileTransferWindow::paintEmptyList(int side, HWND list)
{
  const Pane &pane = m_panes[side];
  // Below the last row the themed list draws faint column lines: the card
  // color covers them, so the list reads as one surface.
  {
    RECT client;
    GetClientRect(list, &client);
    int top = client.top;
    HWND header = ListView_GetHeader(list);
    if (header != 0) {
      RECT headerRect;
      GetWindowRect(header, &headerRect);
      top += headerRect.bottom - headerRect.top;
    }
    int count = static_cast<int>(pane.items.size());
    if (count > 0) {
      RECT last = { 0 };
      if (ListView_GetItemRect(list, count - 1, &last, LVIR_BOUNDS)) {
        top = (std::max)(top, static_cast<int>(last.bottom));
      }
    }
    if (top < client.bottom) {
      HDC dc = GetDC(list);
      if (dc != 0) {
        RECT below = { client.left, top, client.right, client.bottom };
        HBRUSH brush = CreateSolidBrush(gdi(currentTheme().card));
        FillRect(dc, &below, brush);
        DeleteObject(brush);
        ReleaseDC(list, dc);
      }
    }
  }
  if (!pane.items.empty()) {
    return;
  }
  bool loading = side == REMOTE && pane.loading;
  if (!loading && !pane.loaded) {
    return;
  }
  HDC dc = GetDC(list);
  if (dc == 0) {
    return;
  }
  RECT client;
  GetClientRect(list, &client);
  HWND header = ListView_GetHeader(list);
  if (header != 0) {
    RECT headerRect;
    GetWindowRect(header, &headerRect);
    client.top += headerRect.bottom - headerRect.top;
  }
  client.bottom = (std::min)(client.bottom, client.top + DpiUtils::scale(90, m_chrome.getDpi()));
  HGDIOBJ oldFont = SelectObject(dc, m_listFont);
  SetBkMode(dc, TRANSPARENT);
  SetTextColor(dc, gdi(currentTheme().mutedText));
  DrawTextW(dc, tr(loading ? T::FtLoading : T::FtEmptyFolder), -1, &client,
            DT_SINGLELINE | DT_CENTER | DT_VCENTER | DT_NOPREFIX);
  SelectObject(dc, oldFont);
  ReleaseDC(list, dc);
}

std::wstring FileTransferWindow::itemText(int side, int index, int column) const
{
  const FileInfo &info = m_panes[side].items[index];
  switch (column) {
  case 0:
    return info.getFileName();
  case 1:
    return info.isDirectory() ? std::wstring() : formatSize(info.getSize(), comma());
  default:
    return info.isDirectory() ? std::wstring() : formatTime(info.lastModified());
  }
}

std::wstring FileTransferWindow::formatTime(UINT64 milliseconds) const
{
  if (milliseconds == 0) {
    return std::wstring();
  }
  SYSTEMTIME time;
  DateTime(milliseconds).toLocalSystemTime(&time);
  LCID locale = comma() ? MAKELCID(MAKELANGID(LANG_PORTUGUESE, SUBLANG_PORTUGUESE_BRAZILIAN), SORT_DEFAULT)
                        : MAKELCID(MAKELANGID(LANG_ENGLISH, SUBLANG_ENGLISH_US), SORT_DEFAULT);
  wchar_t date[64] = { 0 };
  wchar_t clock[64] = { 0 };
  GetDateFormatW(locale, DATE_SHORTDATE, &time, 0, date, _countof(date));
  GetTimeFormatW(locale, TIME_NOSECONDS, &time, 0, clock, _countof(clock));
  return std::wstring(date) + L"  " + clock;
}

int FileTransferWindow::iconIndex(int side, const FileInfo &info)
{
  const Pane &pane = m_panes[side];
  bool root = side == LOCAL ? pane.folder.empty() : pane.folder == L"/";
  std::wstring key;
  std::wstring probe;
  DWORD attributes = FILE_ATTRIBUTE_NORMAL;
  UINT flags = SHGFI_SYSICONINDEX | SHGFI_SMALLICON;
  std::wstring name = info.getFileName();
  if (root && info.isDirectory() && name.size() == 2 && name[1] == L':') {
    // A drive: the icon of the drive of this PC with that letter.
    key = L"drive:" + name;
    probe = name + L"\\";
  } else if (info.isDirectory()) {
    return m_folderIcon;
  } else {
    size_t dot = name.rfind(L'.');
    std::wstring extension = dot == std::wstring::npos ? std::wstring() : name.substr(dot);
    for (wchar_t &c : extension) {
      c = static_cast<wchar_t>(towlower(c));
    }
    if (extension.empty() || extension.size() > 16) {
      return m_fileIcon;
    }
    key = extension;
    probe = L"file" + extension;
    flags |= SHGFI_USEFILEATTRIBUTES;
  }
  for (const auto &entry : m_iconCache) {
    if (entry.first == key) {
      return entry.second;
    }
  }
  SHFILEINFOW sfi;
  ZeroMemory(&sfi, sizeof(sfi));
  int icon = info.isDirectory() ? m_folderIcon : m_fileIcon;
  if (SHGetFileInfoW(probe.c_str(), attributes, &sfi, sizeof(sfi), flags) != 0) {
    icon = sfi.iIcon;
  }
  m_iconCache.push_back(std::make_pair(key, icon));
  return icon;
}

const FileTransferWindow::Part *FileTransferWindow::partAt(float x, float y) const
{
  for (const Part &part : m_parts) {
    if (contains(part.rect, x, y)) {
      return &part;
    }
  }
  return 0;
}

void FileTransferWindow::setHot(const Part *part)
{
  PartKind kind = part != 0 ? part->kind : PART_NONE;
  int side = part != 0 ? part->side : -1;
  size_t index = part != 0 ? part->index : 0;
  if (kind == m_hotKind && side == m_hotSide && index == m_hotIndex) {
    return;
  }
  m_hotKind = kind;
  m_hotSide = side;
  m_hotIndex = index;
  updateTooltip();
  invalidate();
}

void FileTransferWindow::updateTooltip()
{
  if (m_tooltip == 0) {
    return;
  }
  const wchar_t *text = L"";
  D2D1_RECT_F rect = D2D1::RectF();
  for (const Part &part : m_parts) {
    if (part.kind != m_hotKind || part.side != m_hotSide || part.index != m_hotIndex) {
      continue;
    }
    rect = part.rect;
    switch (part.kind) {
    case PART_BACK:
      text = tr(T::FtTipBack);
      break;
    case PART_UP:
      text = tr(T::FtTipUp);
      break;
    case PART_REFRESH:
      text = tr(T::FtTipRefresh);
      break;
    case PART_NEW_FOLDER:
      text = tr(T::FtTipNewFolder);
      break;
    case PART_PATH:
      text = tr(T::FtTipPath);
      break;
    case PART_SEND:
      text = tr(T::FtTipSend);
      break;
    case PART_RECEIVE:
      text = tr(T::FtTipReceive);
      break;
    case PART_JOB_CANCEL:
      if (part.index < m_jobs.size()) {
        bool active = m_jobs[part.index].state == JOB_QUEUED || m_jobs[part.index].state == JOB_RUNNING;
        text = tr(active ? T::FtTipCancelJob : T::FtTipRemoveJob);
      }
      break;
    default:
      break;
    }
    break;
  }
  TOOLINFOW tool;
  ZeroMemory(&tool, sizeof(tool));
  tool.cbSize = sizeof(tool);
  tool.hwnd = m_hwnd;
  tool.uId = kTipId;
  tool.rect.left = m_chrome.dipsToPixels(rect.left);
  tool.rect.top = m_chrome.dipsToPixels(rect.top);
  tool.rect.right = m_chrome.dipsToPixels(rect.right);
  tool.rect.bottom = m_chrome.dipsToPixels(rect.bottom);
  SendMessage(m_tooltip, TTM_NEWTOOLRECTW, 0, reinterpret_cast<LPARAM>(&tool));
  tool.lpszText = const_cast<wchar_t *>(text);
  SendMessage(m_tooltip, TTM_UPDATETIPTEXTW, 0, reinterpret_cast<LPARAM>(&tool));
}

void FileTransferWindow::onClick(const Part &part)
{
  if (!part.enabled) {
    return;
  }
  switch (part.kind) {
  case PART_BACK:
    goBack(part.side);
    break;
  case PART_UP:
    goUp(part.side);
    break;
  case PART_REFRESH:
    refresh(part.side);
    break;
  case PART_NEW_FOLDER:
    newFolder(part.side);
    break;
  case PART_CRUMB:
    if (part.index < m_panes[part.side].crumbs.size()) {
      navigate(part.side, m_panes[part.side].crumbs[part.index].folder, true);
    }
    break;
  case PART_PATH:
    beginPathEdit(part.side);
    break;
  case PART_SEND:
    transferSelection(LOCAL);
    break;
  case PART_RECEIVE:
    transferSelection(REMOTE);
    break;
  case PART_CLEAR:
    clearFinished();
    break;
  case PART_JOB_CANCEL:
    cancelJob(part.index);
    break;
  default:
    break;
  }
}

// Folders.

void FileTransferWindow::navigate(int side, const std::wstring &folder, bool push, const std::wstring &select)
{
  if (side == LOCAL) {
    listLocal(folder, push, select);
  } else {
    listRemote(folder, push, select);
  }
}

void FileTransferWindow::listLocal(const std::wstring &folder, bool push, const std::wstring &select)
{
  Pane &pane = m_panes[LOCAL];
  try {
    std::vector<FileInfo> *list = m_core->getListLocalFolder(folder.c_str());
    // The same folder again (a refresh): the selection stays.
    std::vector<FileInfo> keep = folder == pane.folder ? selectedFiles(LOCAL) : std::vector<FileInfo>();
    if (push && folder != pane.folder) {
      pane.back.push_back(pane.folder);
    }
    pane.folder = folder;
    pane.loaded = true;
    setItems(LOCAL, *list, select, keep);
  } catch (...) {
    setStatus(format(tr(T::FtErrorListLocal), folder.c_str()), true);
  }
  layout();
}

void FileTransferWindow::listRemote(const std::wstring &folder, bool push, const std::wstring &select)
{
  Pane &pane = m_panes[REMOTE];
  if (!m_core->isNothingState()) {
    setStatus(tr(T::FtStatusBusy), false);
    return;
  }
  pane.pendingFolder = folder.empty() ? L"/" : folder;
  pane.pendingPush = push;
  pane.select = select;
  pane.loading = true;
  layout();
  invalidatePane(REMOTE);
  // The same request as the TightVNC dialog (tryListRemoteFolder()).
  m_core->remoteFileListOperation(pane.pendingFolder.c_str());
}

void FileTransferWindow::goBack(int side)
{
  Pane &pane = m_panes[side];
  if (pane.back.empty()) {
    return;
  }
  std::wstring folder = pane.back.back();
  if (side == REMOTE && !m_core->isNothingState()) {
    setStatus(tr(T::FtStatusBusy), false);
    return;
  }
  pane.back.pop_back();
  navigate(side, folder, false);
}

void FileTransferWindow::goUp(int side)
{
  Pane &pane = m_panes[side];
  bool root = side == LOCAL ? pane.folder.empty() : pane.folder == L"/";
  if (root) {
    return;
  }
  std::wstring current = pane.folder;
  std::wstring parent = side == LOCAL ? localParent(current) : remoteParent(current);
  // The folder the user came from stays selected.
  std::wstring name = current.substr(current.find_last_of(side == LOCAL ? L"\\" : L"/") + 1);
  navigate(side, parent, true, name);
}

void FileTransferWindow::refresh(int side)
{
  if (side == LOCAL) {
    std::vector<FileInfo> selected = selectedFiles(LOCAL);
    listLocal(m_panes[LOCAL].folder, false, selected.empty() ? L"" : selected.front().getFileName());
  } else {
    listRemote(m_panes[REMOTE].folder, false, L"");
  }
}

void FileTransferWindow::openSelected(int side)
{
  std::vector<int> selected = selectedIndexes(side);
  if (selected.size() != 1) {
    return;
  }
  const FileInfo &info = m_panes[side].items[selected.front()];
  if (!info.isDirectory()) {
    return;
  }
  std::wstring name = info.getFileName();
  navigate(side, side == LOCAL ? localChild(m_panes[side].folder, name) : remoteChild(m_panes[side].folder, name),
           true);
}

void FileTransferWindow::setItems(int side, const std::vector<FileInfo> &items, const std::wstring &select,
                                  const std::vector<FileInfo> &keep)
{
  Pane &pane = m_panes[side];
  pane.items = items;
  pane.hotItem = -1;
  sortItems(side);
  if (pane.list == 0) {
    return;
  }
  ListView_SetItemState(pane.list, -1, 0, LVIS_SELECTED | LVIS_FOCUSED);
  ListView_SetItemCountEx(pane.list, static_cast<int>(pane.items.size()), 0);
  int focus = pane.items.empty() ? -1 : 0;
  bool kept = false;
  for (size_t i = 0; i < pane.items.size(); i++) {
    for (const FileInfo &info : keep) {
      if (_wcsicmp(info.getFileName(), pane.items[i].getFileName()) == 0) {
        ListView_SetItemState(pane.list, static_cast<int>(i), LVIS_SELECTED, LVIS_SELECTED);
        if (!kept) {
          focus = static_cast<int>(i);
          kept = true;
        }
      }
    }
  }
  for (size_t i = 0; i < pane.items.size() && !select.empty(); i++) {
    if (_wcsicmp(pane.items[i].getFileName(), select.c_str()) == 0) {
      focus = static_cast<int>(i);
      ListView_SetItemState(pane.list, focus, LVIS_SELECTED, LVIS_SELECTED);
      break;
    }
  }
  if (focus >= 0) {
    ListView_SetItemState(pane.list, focus, LVIS_FOCUSED, LVIS_FOCUSED);
    ListView_EnsureVisible(pane.list, focus, FALSE);
  } else {
    ListView_EnsureVisible(pane.list, 0, FALSE);
  }
  InvalidateRect(pane.list, 0, TRUE);
}

void FileTransferWindow::sortItems(int side)
{
  Pane &pane = m_panes[side];
  int column = pane.sortColumn;
  bool ascending = pane.ascending;
  // Folders first, then by the column (the name breaks ties), like the
  // TightVNC list (FileInfoListView::compareItem()).
  std::stable_sort(pane.items.begin(), pane.items.end(), [column, ascending](const FileInfo &a, const FileInfo &b) {
    if (a.isDirectory() != b.isDirectory()) {
      return a.isDirectory();
    }
    int order = 0;
    if (column == 1 && !a.isDirectory()) {
      order = a.getSize() < b.getSize() ? -1 : (a.getSize() > b.getSize() ? 1 : 0);
    } else if (column == 2 && !a.isDirectory()) {
      order = a.lastModified() < b.lastModified() ? -1 : (a.lastModified() > b.lastModified() ? 1 : 0);
    }
    if (order == 0) {
      order = _wcsicmp(a.getFileName(), b.getFileName());
    }
    return ascending ? order < 0 : order > 0;
  });
}

void FileTransferWindow::beginPathEdit(int side)
{
  Pane &pane = m_panes[side];
  if (pane.edit == 0) {
    return;
  }
  std::wstring text = side == LOCAL ? pane.folder : remoteDisplayPath(pane.folder);
  if (side == REMOTE && pane.folder == L"/") {
    text = L"/";
  }
  SetWindowTextW(pane.edit, text.c_str());
  ShowWindow(pane.edit, SW_SHOW);
  SetFocus(pane.edit);
  SendMessage(pane.edit, EM_SETSEL, 0, -1);
  invalidate();
}

void FileTransferWindow::endPathEdit(int side, bool apply)
{
  Pane &pane = m_panes[side];
  if (pane.edit == 0 || !IsWindowVisible(pane.edit) || m_endingEdit) {
    return;
  }
  // Hiding the field moves the focus, which ends the edit again: once.
  m_endingEdit = true;
  wchar_t buffer[1024] = { 0 };
  GetWindowTextW(pane.edit, buffer, _countof(buffer));
  if (pane.list != 0 && GetFocus() == pane.edit) {
    SetFocus(pane.list);
  }
  ShowWindow(pane.edit, SW_HIDE);
  m_endingEdit = false;
  invalidate();
  if (!apply) {
    return;
  }
  std::wstring folder = side == LOCAL ? normalizeLocalInput(buffer) : normalizeRemoteInput(buffer);
  if (folder != pane.folder) {
    navigate(side, folder, true);
  }
}

// Selection.

std::vector<int> FileTransferWindow::selectedIndexes(int side) const
{
  std::vector<int> result;
  HWND list = m_panes[side].list;
  if (list == 0) {
    return result;
  }
  int index = -1;
  while ((index = ListView_GetNextItem(list, index, LVNI_SELECTED)) != -1) {
    if (index < static_cast<int>(m_panes[side].items.size())) {
      result.push_back(index);
    }
  }
  return result;
}

std::vector<FileInfo> FileTransferWindow::selectedFiles(int side) const
{
  std::vector<FileInfo> files;
  for (int index : selectedIndexes(side)) {
    files.push_back(m_panes[side].items[index]);
  }
  return files;
}

bool FileTransferWindow::canTransfer(int side) const
{
  // As the TightVNC dialog: a selection in a folder of one side and a folder
  // open on the other, with the operation supported by the server.
  const OperationSupport &ops = m_core->getSupportedOps();
  bool localFolder = !m_panes[LOCAL].folder.empty();
  bool remoteFolder = !m_panes[REMOTE].folder.empty();
  if (side == LOCAL) {
    return localFolder && remoteFolder && !selectedIndexes(LOCAL).empty() && ops.isUploadSupported();
  }
  return remoteFolder && localFolder && !selectedIndexes(REMOTE).empty() && ops.isDownloadSupported();
}

bool FileTransferWindow::canModify(int side) const
{
  if (side == LOCAL) {
    return !m_panes[LOCAL].folder.empty();
  }
  return !m_panes[REMOTE].folder.empty();
}

// Commands.

void FileTransferWindow::transferSelection(int side, const std::wstring &intoChild)
{
  if (!canTransfer(side)) {
    if (m_panes[LOCAL].folder.empty()) {
      setStatus(tr(T::FtStatusChooseFolder), false);
    }
    return;
  }
  std::vector<FileInfo> files = selectedFiles(side);
  bool upload = side == LOCAL;
  std::wstring source = m_panes[side].folder;
  std::wstring target = m_panes[upload ? REMOTE : LOCAL].folder;
  if (!intoChild.empty()) {
    target = upload ? remoteChild(target, intoChild) : localChild(target, intoChild);
  }
  // The question of the TightVNC dialog before a transfer.
  std::wstring question = format(tr(upload ? T::FtConfirmSend : T::FtConfirmReceive),
                                 (upload ? remoteDisplayPath(target) : target).c_str());
  if (MessageBoxW(m_hwnd, question.c_str(), tr(upload ? T::FtConfirmSendTitle : T::FtConfirmReceiveTitle),
                  MB_YESNO | MB_ICONQUESTION) != IDYES) {
    return;
  }
  enqueue(upload, files, source, target);
}

void FileTransferWindow::enqueue(bool upload, const std::vector<FileInfo> &files, const std::wstring &source,
                                 const std::wstring &target)
{
  if (files.empty()) {
    return;
  }
  Job job;
  job.id = m_nextJobId++;
  job.upload = upload;
  job.files = files;
  job.sourceFolder = source;
  job.targetFolder = target;
  job.title = files.size() == 1 ? std::wstring(files.front().getFileName())
                                : format(tr(T::FtJobItems), static_cast<unsigned>(files.size()));
  job.state = JOB_QUEUED;
  job.copied = 0;
  job.total = 0;
  job.cancelRequested = false;
  m_jobs.push_back(job);
  // The new transfer is in view, unless that would hide the one running.
  ensureJobVisible(m_jobs.size() - 1);
  for (size_t i = 0; i < m_jobs.size(); i++) {
    if (m_jobs[i].id == m_runningJobId) {
      ensureJobVisible(i);
    }
  }
  if (!m_core->isNothingState()) {
    setStatus(tr(T::FtStatusQueued), false);
  }
  pumpQueue();
  layout();
}

void FileTransferWindow::renameSelected(int side)
{
  std::vector<FileInfo> files = selectedFiles(side);
  if (files.size() != 1 || !canModify(side)) {
    return;
  }
  if (side == REMOTE && (!m_core->isNothingState() || !m_core->getSupportedOps().isRenameSupported())) {
    if (!m_core->isNothingState()) {
      setStatus(tr(T::FtStatusBusy), false);
    }
    return;
  }
  NameDialog dialog(&m_control, T::FtRenameTitle, T::FtRenameLabel);
  dialog.setFileName(files.front().getFileName());
  if (dialog.showModal() != IDOK) {
    return;
  }
  StringStorage newName;
  dialog.getFileName(&newName);
  std::wstring oldName = files.front().getFileName();
  if (oldName == newName.getString()) {
    return;
  }
  if (side == REMOTE) {
    // The request of the TightVNC dialog (onRenameRemoteButtonClick()).
    m_core->remoteFileRenameOperation(FileInfo(0, 0, FileInfo::DIRECTORY, oldName.c_str()),
                                      FileInfo(0, 0, FileInfo::DIRECTORY, newName.getString()),
                                      m_panes[REMOTE].folder.c_str());
    return;
  }
  std::wstring folder = m_panes[LOCAL].folder;
  std::wstring from = localChild(folder, oldName);
  std::wstring to = localChild(folder, newName.getString());
  File oldFile(from.c_str());
  if (!oldFile.renameTo(to.c_str())) {
    setStatus(format(tr(T::FtErrorRenameLocal), from.c_str()), true);
  }
  listLocal(folder, false, newName.getString());
}

void FileTransferWindow::deleteSelected(int side)
{
  std::vector<FileInfo> files = selectedFiles(side);
  if (files.empty() || !canModify(side)) {
    return;
  }
  if (!m_core->isNothingState()) {
    setStatus(tr(T::FtStatusBusy), false);
    return;
  }
  if (side == REMOTE && !m_core->getSupportedOps().isRemoveSupported()) {
    return;
  }
  std::wstring question = files.size() == 1 ? format(tr(T::FtConfirmDeleteOne), files.front().getFileName())
                                            : format(tr(T::FtConfirmDeleteMany), static_cast<unsigned>(files.size()));
  if (MessageBoxW(m_hwnd, question.c_str(), tr(T::FtConfirmDeleteTitle),
                  MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) {
    return;
  }
  if (side == REMOTE) {
    m_core->remoteFilesDeleteOperation(&files.front(), files.size(), m_panes[REMOTE].folder.c_str());
  } else {
    m_core->localFilesDeleteOperation(&files.front(), static_cast<UINT32>(files.size()),
                                      m_panes[LOCAL].folder.c_str());
  }
}

void FileTransferWindow::newFolder(int side)
{
  Pane &pane = m_panes[side];
  if (side == LOCAL && pane.folder.empty()) {
    // As the TightVNC dialog: nothing is created among the drives.
    setStatus(tr(T::FtStatusChooseFolder), false);
    return;
  }
  if (side == REMOTE) {
    if (!m_core->isNothingState()) {
      setStatus(tr(T::FtStatusBusy), false);
      return;
    }
    if (!m_core->getSupportedOps().isMkDirSupported()) {
      return;
    }
  }
  NameDialog dialog(&m_control, T::FtNewFolderTitle, T::FtNewFolderLabel);
  if (dialog.showModal() != IDOK) {
    return;
  }
  StringStorage name;
  dialog.getFileName(&name);
  if (side == REMOTE) {
    // The request of the TightVNC dialog (onMkDirRemoteButtonClick()).
    m_core->remoteFolderCreateOperation(FileInfo(0, 0, FileInfo::DIRECTORY, name.getString()),
                                        pane.folder.c_str());
    return;
  }
  std::wstring path = localChild(pane.folder, name.getString());
  File file(path.c_str());
  if (!file.mkdir()) {
    setStatus(format(tr(T::FtErrorMkdirLocal), path.c_str()), true);
  }
  listLocal(pane.folder, false, name.getString());
}

void FileTransferWindow::copyPath(int side)
{
  const Pane &pane = m_panes[side];
  std::vector<FileInfo> files = selectedFiles(side);
  std::wstring text;
  if (files.empty()) {
    text = side == LOCAL ? pane.folder : remoteDisplayPath(pane.folder);
  }
  for (const FileInfo &file : files) {
    if (!text.empty()) {
      text += L"\r\n";
    }
    text += side == LOCAL ? localChild(pane.folder, file.getFileName())
                          : remoteDisplayPath(remoteChild(pane.folder, file.getFileName()));
  }
  if (text.empty() || !OpenClipboard(m_hwnd)) {
    return;
  }
  EmptyClipboard();
  size_t bytes = (text.size() + 1) * sizeof(wchar_t);
  HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, bytes);
  if (memory != 0) {
    void *data = GlobalLock(memory);
    if (data != 0) {
      memcpy(data, text.c_str(), bytes);
      GlobalUnlock(memory);
      if (SetClipboardData(CF_UNICODETEXT, memory) == 0) {
        GlobalFree(memory);
      }
    } else {
      GlobalFree(memory);
    }
  }
  CloseClipboard();
  setStatus(tr(T::FtStatusCopied), false);
}

void FileTransferWindow::showContextMenu(int side, POINT screen, bool fromKeyboard)
{
  Pane &pane = m_panes[side];
  std::vector<int> selected = selectedIndexes(side);
  if (fromKeyboard) {
    int focus = ListView_GetNextItem(pane.list, -1, LVNI_FOCUSED);
    RECT rect = { 0 };
    if (focus >= 0 && ListView_GetItemRect(pane.list, focus, &rect, LVIR_LABEL)) {
      screen.x = rect.left + DpiUtils::scale(24, m_chrome.getDpi());
      screen.y = rect.bottom;
    } else {
      screen.x = DpiUtils::scale(24, m_chrome.getDpi());
      screen.y = DpiUtils::scale(40, m_chrome.getDpi());
    }
    ClientToScreen(pane.list, &screen);
  }
  bool idle = m_core->isNothingState();
  const OperationSupport &ops = m_core->getSupportedOps();
  bool single = selected.size() == 1;
  bool folder = single && pane.items[selected.front()].isDirectory();
  bool modify = canModify(side);
  HMENU menu = CreatePopupMenu();
  if (menu == 0) {
    return;
  }
  UINT gray = MF_GRAYED;
  AppendMenuW(menu, MF_STRING | (folder ? 0 : gray), MENU_OPEN, tr(T::FtMenuOpen));
  AppendMenuW(menu, MF_STRING | (canTransfer(side) ? 0 : gray), MENU_TRANSFER,
              tr(side == LOCAL ? T::FtMenuSend : T::FtMenuReceive));
  AppendMenuW(menu, MF_SEPARATOR, 0, 0);
  bool rename = single && modify && (side == LOCAL || (idle && ops.isRenameSupported()));
  bool remove = !selected.empty() && modify && idle && (side == LOCAL || ops.isRemoveSupported());
  bool mkdir = side == LOCAL ? !pane.folder.empty() : (idle && ops.isMkDirSupported());
  AppendMenuW(menu, MF_STRING | (rename ? 0 : gray), MENU_RENAME, tr(T::FtMenuRename));
  AppendMenuW(menu, MF_STRING | (remove ? 0 : gray), MENU_DELETE, tr(T::FtMenuDelete));
  AppendMenuW(menu, MF_SEPARATOR, 0, 0);
  AppendMenuW(menu, MF_STRING | (mkdir ? 0 : gray), MENU_NEW_FOLDER, tr(T::FtMenuNewFolder));
  AppendMenuW(menu, MF_STRING, MENU_COPY_PATH, tr(T::FtMenuCopyPath));
  AppendMenuW(menu, MF_STRING | ((side == LOCAL || idle) ? 0 : gray), MENU_REFRESH, tr(T::FtMenuRefresh));
  MenuIcons icons(m_chrome.getDpi());
  icons.set(menu, MENU_OPEN, IDR_LUCIDE_FOLDER_OPEN);
  icons.set(menu, MENU_TRANSFER, side == LOCAL ? IDR_LUCIDE_ARROW_RIGHT : IDR_LUCIDE_ARROW_LEFT);
  icons.set(menu, MENU_RENAME, IDR_LUCIDE_PENCIL);
  icons.set(menu, MENU_DELETE, IDR_LUCIDE_TRASH);
  icons.set(menu, MENU_NEW_FOLDER, IDR_LUCIDE_FOLDER_PLUS);
  icons.set(menu, MENU_COPY_PATH, IDR_LUCIDE_COPY);
  icons.set(menu, MENU_REFRESH, IDR_LUCIDE_REFRESH_CW);
  UINT command = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_NONOTIFY, screen.x, screen.y, 0,
                                m_hwnd, 0);
  DestroyMenu(menu);
  switch (command) {
  case MENU_OPEN:
    openSelected(side);
    break;
  case MENU_TRANSFER:
    transferSelection(side);
    break;
  case MENU_RENAME:
    renameSelected(side);
    break;
  case MENU_DELETE:
    deleteSelected(side);
    break;
  case MENU_NEW_FOLDER:
    newFolder(side);
    break;
  case MENU_COPY_PATH:
    copyPath(side);
    break;
  case MENU_REFRESH:
    refresh(side);
    break;
  }
}

void FileTransferWindow::onExplorerDrop(HDROP drop)
{
  // Files of Windows Explorer: one upload per folder they come from, to the
  // folder open on the remote computer (or the folder under the pointer).
  POINT point;
  DragQueryPoint(drop, &point);
  std::wstring target = m_panes[REMOTE].folder;
  LVHITTESTINFO hit;
  ZeroMemory(&hit, sizeof(hit));
  hit.pt = point;
  int item = ListView_HitTest(m_panes[REMOTE].list, &hit);
  if (item >= 0 && item < static_cast<int>(m_panes[REMOTE].items.size()) &&
      m_panes[REMOTE].items[item].isDirectory()) {
    target = remoteChild(target, m_panes[REMOTE].items[item].getFileName());
  }
  UINT count = DragQueryFileW(drop, 0xFFFFFFFF, 0, 0);
  std::vector<std::pair<std::wstring, std::vector<FileInfo>>> groups;
  for (UINT i = 0; i < count; i++) {
    UINT length = DragQueryFileW(drop, i, 0, 0);
    std::wstring path(length + 1, L'\0');
    DragQueryFileW(drop, i, &path[0], length + 1);
    path.resize(length);
    size_t slash = path.find_last_of(L'\\');
    if (slash == std::wstring::npos || slash + 1 >= path.size()) {
      continue;
    }
    std::wstring folder = path.substr(0, slash);
    if (folder.size() == 2 && folder[1] == L':') {
      // A file at the root of a drive: FolderListener names it "C:".
    }
    File file(path.c_str());
    if (!file.exists()) {
      continue;
    }
    FileInfo info(&file);
    bool found = false;
    for (auto &group : groups) {
      if (_wcsicmp(group.first.c_str(), folder.c_str()) == 0) {
        group.second.push_back(info);
        found = true;
        break;
      }
    }
    if (!found) {
      groups.push_back(std::make_pair(folder, std::vector<FileInfo>(1, info)));
    }
  }
  DragFinish(drop);
  if (groups.empty() || !m_core->getSupportedOps().isUploadSupported()) {
    return;
  }
  SetForegroundWindow(m_hwnd);
  std::wstring question = format(tr(T::FtConfirmSend), remoteDisplayPath(target).c_str());
  if (MessageBoxW(m_hwnd, question.c_str(), tr(T::FtConfirmSendTitle), MB_YESNO | MB_ICONQUESTION) != IDYES) {
    return;
  }
  for (const auto &group : groups) {
    enqueue(true, group.second, group.first, target);
  }
}

// Transfers.

bool FileTransferWindow::isBusy() const
{
  return !m_core->isNothingState();
}

FileTransferWindow::Job *FileTransferWindow::runningJob()
{
  for (Job &job : m_jobs) {
    if (job.id == m_runningJobId) {
      return &job;
    }
  }
  return 0;
}

void FileTransferWindow::pumpQueue()
{
  if (m_isClosing || m_runningJobId != 0 || !m_core->isNothingState()) {
    return;
  }
  for (Job &job : m_jobs) {
    if (job.state != JOB_QUEUED) {
      continue;
    }
    job.state = JOB_RUNNING;
    job.rate.reset();
    m_runningJobId = job.id;
    ensureJobVisible(static_cast<size_t>(&job - &m_jobs.front()));
    {
      std::lock_guard<std::mutex> lock(m_progressLock);
      m_progressCopied = 0;
      m_progressTotal = 0;
    }
    // The same calls as the TightVNC dialog (onUploadButtonClick() and
    // onDownloadButtonClick()), with the folders of the moment the user asked.
    m_fileExistDialog.resetDialogResultValue();
    std::vector<FileInfo> files = job.files;
    std::wstring source = job.sourceFolder;
    std::wstring target = job.targetFolder;
    if (job.upload) {
      m_core->uploadOperation(&files.front(), files.size(), source.c_str(), target.c_str());
    } else {
      m_core->downloadOperation(&files.front(), files.size(), target.c_str(), source.c_str());
    }
    break;
  }
  layout();
}

void FileTransferWindow::ensureJobVisible(size_t index)
{
  float rows = (m_queue.bottom - m_queue.top - kQueueHeading) / kJobRow;
  size_t visible = static_cast<size_t>((std::max)(1.0f, rows));
  if (index < m_queueScroll) {
    m_queueScroll = index;
  } else if (index >= m_queueScroll + visible) {
    m_queueScroll = index + 1 - visible;
  }
}

void FileTransferWindow::finishRunningJob()
{
  Job *job = runningJob();
  m_runningJobId = 0;
  if (job == 0) {
    return;
  }
  if (job->cancelRequested) {
    job->state = JOB_CANCELLED;
  } else if (!job->errors.empty()) {
    job->state = job->copied == 0 ? JOB_FAILED : JOB_DONE_ERRORS;
  } else {
    job->state = JOB_DONE;
    job->copied = job->total;
  }
}

void FileTransferWindow::cancelJob(size_t index)
{
  if (index >= m_jobs.size()) {
    return;
  }
  Job &job = m_jobs[index];
  if (job.state == JOB_QUEUED) {
    job.state = JOB_CANCELLED;
  } else if (job.state == JOB_RUNNING) {
    if (!job.cancelRequested) {
      job.cancelRequested = true;
      // As "Cancel operation" of the TightVNC dialog.
      m_core->terminateCurrentOperation();
    }
  } else {
    m_jobs.erase(m_jobs.begin() + index);
  }
  layout();
}

void FileTransferWindow::clearFinished()
{
  std::vector<Job> kept;
  for (const Job &job : m_jobs) {
    if (job.state == JOB_QUEUED || job.state == JOB_RUNNING) {
      kept.push_back(job);
    }
  }
  m_jobs.swap(kept);
  m_queueScroll = 0;
  layout();
}

void FileTransferWindow::setStatus(const std::wstring &text, bool error)
{
  m_statusText = text;
  m_statusError = error;
  if (m_hwnd != 0) {
    InvalidateRect(m_hwnd, 0, FALSE);
  }
}

// Drag and drop between the panes.

void FileTransferWindow::beginDrag(int side)
{
  if (selectedIndexes(side).empty()) {
    return;
  }
  m_dragSide = side;
  m_dropSide = -1;
  m_dropItem = -1;
  SetCapture(m_hwnd);
  SetCursor(LoadCursor(0, IDC_NO));
}

void FileTransferWindow::updateDrag(POINT screen)
{
  if (m_dragSide < 0) {
    return;
  }
  int other = m_dragSide == LOCAL ? REMOTE : LOCAL;
  POINT client = screen;
  ScreenToClient(m_hwnd, &client);
  float x = m_chrome.pixelsToDips(client.x);
  float y = m_chrome.pixelsToDips(client.y);
  int dropSide = contains(m_panes[other].card, x, y) && canTransfer(m_dragSide) ? other : -1;
  int dropItem = -1;
  if (dropSide >= 0) {
    POINT listPoint = screen;
    ScreenToClient(m_panes[other].list, &listPoint);
    LVHITTESTINFO hit;
    ZeroMemory(&hit, sizeof(hit));
    hit.pt = listPoint;
    int item = ListView_HitTest(m_panes[other].list, &hit);
    if (item >= 0 && item < static_cast<int>(m_panes[other].items.size()) &&
        m_panes[other].items[item].isDirectory()) {
      dropItem = item;
    }
  }
  if (dropSide != m_dropSide || dropItem != m_dropItem) {
    m_dropSide = dropSide;
    m_dropItem = dropItem;
    invalidatePane(other);
  }
  SetCursor(LoadCursor(0, dropSide >= 0 ? IDC_ARROW : IDC_NO));
}

void FileTransferWindow::endDrag(bool drop)
{
  if (m_dragSide < 0) {
    return;
  }
  int side = m_dragSide;
  int dropSide = m_dropSide;
  int dropItem = m_dropItem;
  m_dragSide = -1;
  m_dropSide = -1;
  m_dropItem = -1;
  if (GetCapture() == m_hwnd) {
    ReleaseCapture();
  }
  invalidatePane(LOCAL);
  invalidatePane(REMOTE);
  if (!drop || dropSide < 0) {
    return;
  }
  std::wstring child = dropItem >= 0 ? std::wstring(m_panes[dropSide].items[dropItem].getFileName())
                                     : std::wstring();
  transferSelection(side, child);
}

// FileTransferInterface.

int FileTransferWindow::onFtTargetFileExists(FileInfo *sourceFileInfo, FileInfo *targetFileInfo,
                                             const TCHAR *pathToTargetFile)
{
  // The overwrite question of the TightVNC dialog, as it was asked.
  m_fileExistDialog.setFilesInfo(targetFileInfo, sourceFileInfo, pathToTargetFile);
  int reason = m_fileExistDialog.showModal();
  switch (reason) {
  case FileExistDialog::SKIP_RESULT:
    return CopyFileEventListener::TFE_SKIP;
  case FileExistDialog::APPEND_RESULT:
    return CopyFileEventListener::TFE_APPEND;
  case FileExistDialog::CANCEL_RESULT:
    if (m_hwnd != 0) {
      PostMessage(m_hwnd, WM_FT_PROMPT_CANCEL, 0, 0);
    }
    m_core->terminateCurrentOperation();
    return CopyFileEventListener::TFE_CANCEL;
  }
  return CopyFileEventListener::TFE_OVERWRITE;
}

void FileTransferWindow::setProgress(double)
{
  // onFtBytesCopied() comes right before with the bytes.
}

void FileTransferWindow::onFtBytesCopied(UINT64 totalBytesCopied, UINT64 totalBytesToCopy)
{
  bool post = false;
  {
    std::lock_guard<std::mutex> lock(m_progressLock);
    m_progressCopied = totalBytesCopied;
    m_progressTotal = totalBytesToCopy;
    post = !m_progressPosted;
    m_progressPosted = true;
  }
  if (post && m_hwnd != 0) {
    PostMessage(m_hwnd, WM_FT_PROGRESS, 0, 0);
  }
}

void FileTransferWindow::onFtOpError(const TCHAR *message)
{
  if (m_hwnd != 0) {
    PostMessage(m_hwnd, WM_FT_TEXT, 1, reinterpret_cast<LPARAM>(new std::wstring(message)));
  }
}

void FileTransferWindow::onFtOpInfo(const TCHAR *message)
{
  if (m_hwnd != 0) {
    PostMessage(m_hwnd, WM_FT_TEXT, 0, reinterpret_cast<LPARAM>(new std::wstring(message)));
  }
}

void FileTransferWindow::onFtOpStarted()
{
  if (m_hwnd != 0) {
    PostMessage(m_hwnd, WM_FT_STARTED, 0, 0);
  }
}

void FileTransferWindow::onFtOpFinished(int state, int result)
{
  if (m_hwnd != 0) {
    PostMessage(m_hwnd, WM_FT_FINISHED, state, result);
  }
}

void FileTransferWindow::setNothingState()
{
  // The listing of the remote folder arrived (FileTransferCore::onUpdateState()).
  Pane &pane = m_panes[REMOTE];
  std::wstring folder = pane.pendingFolder.empty() ? pane.folder : pane.pendingFolder;
  std::vector<FileInfo> keep = folder == pane.folder ? selectedFiles(REMOTE) : std::vector<FileInfo>();
  if (pane.pendingPush && folder != pane.folder) {
    pane.back.push_back(pane.folder);
  }
  pane.folder = folder;
  pane.pendingFolder.clear();
  pane.pendingPush = false;
  pane.loading = false;
  pane.loaded = true;
  std::wstring select = pane.select;
  pane.select.clear();
  setItems(REMOTE, *m_core->getListRemoteFolder(), select, keep);
  layout();
}

void FileTransferWindow::onRefreshLocalFileList()
{
  listLocal(m_panes[LOCAL].folder, false, L"");
}

void FileTransferWindow::onRefreshRemoteFileList()
{
  // FileTransferCore asks while it still finishes the operation before (an
  // upload, a remote change): the listing goes out without the busy check,
  // as the TightVNC dialog sent it.
  Pane &pane = m_panes[REMOTE];
  pane.pendingFolder = pane.folder;
  pane.pendingPush = false;
  pane.loading = true;
  m_core->remoteFileListOperation(pane.folder.c_str());
}

void FileTransferWindow::raise(Exception &ex)
{
  MessageBox(m_hwnd, ex.getMessage(), _T("Exception"), MB_OK | MB_ICONERROR);
  throw ex;
}

bool FileTransferWindow::tryClose()
{
  if (m_isClosing) {
    return true;
  }
  if (m_hwnd == 0) {
    return true;
  }
  if (m_core->isNothingState() && m_runningJobId == 0) {
    DestroyWindow(m_hwnd);
    return true;
  }
  if (MessageBoxW(m_hwnd, tr(T::FtConfirmClose), tr(T::FtConfirmCloseTitle), MB_YESNO | MB_ICONQUESTION) != IDYES) {
    return false;
  }
  m_isClosing = true;
  for (Job &job : m_jobs) {
    if (job.state == JOB_QUEUED) {
      job.state = JOB_CANCELLED;
    }
  }
  Job *job = runningJob();
  if (job != 0) {
    job->cancelRequested = true;
  }
  m_core->terminateCurrentOperation();
  return true;
}

// Window procedures.

LRESULT CALLBACK FileTransferWindow::windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
  FileTransferWindow *window = 0;
  if (message == WM_NCCREATE) {
    CREATESTRUCTW *create = reinterpret_cast<CREATESTRUCTW *>(lParam);
    window = static_cast<FileTransferWindow *>(create->lpCreateParams);
    SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(window));
    window->m_hwnd = hwnd;
  } else {
    window = reinterpret_cast<FileTransferWindow *>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
  }
  if (window == 0) {
    return DefWindowProc(hwnd, message, wParam, lParam);
  }
  return window->onMessage(message, wParam, lParam);
}

LRESULT FileTransferWindow::onMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
  if (message == Theme::changedMessage()) {
    applyTheme();
    return 0;
  }
  if (message == UiLanguage::changedMessage()) {
    applyTexts();
    return 0;
  }
  switch (message) {
  case WM_MEASUREITEM:
  {
    MEASUREITEMSTRUCT *measure = reinterpret_cast<MEASUREITEMSTRUCT *>(lParam);
    if (measure->CtlType == ODT_LISTVIEW) {
      measure->itemHeight = m_rowHeight > 0 ? m_rowHeight : DpiUtils::scale(30, DpiUtils::getDpiForWindow(m_hwnd));
      return TRUE;
    }
    break;
  }
  case WM_DRAWITEM:
  {
    DRAWITEMSTRUCT *item = reinterpret_cast<DRAWITEMSTRUCT *>(lParam);
    if (item->CtlType == ODT_LISTVIEW) {
      drawListItem(item->hwndItem == m_panes[REMOTE].list ? REMOTE : LOCAL, item);
      return TRUE;
    }
    break;
  }
  case WM_NOTIFY:
  {
    NMHDR *header = reinterpret_cast<NMHDR *>(lParam);
    int side = header->hwndFrom == m_panes[REMOTE].list ? REMOTE
               : header->hwndFrom == m_panes[LOCAL].list ? LOCAL : -1;
    if (side < 0) {
      break;
    }
    switch (header->code) {
    case NM_DBLCLK:
      openSelected(side);
      return 0;
    case NM_SETFOCUS:
      m_activeSide = side;
      layout();
      InvalidateRect(m_panes[side].list, 0, FALSE);
      return 0;
    case NM_KILLFOCUS:
      InvalidateRect(m_panes[side].list, 0, FALSE);
      invalidate();
      return 0;
    case LVN_ITEMCHANGED:
    case LVN_ODSTATECHANGED:
      layout();
      return 0;
    case LVN_COLUMNCLICK:
    {
      int column = reinterpret_cast<NMLISTVIEW *>(lParam)->iSubItem;
      Pane &pane = m_panes[side];
      std::wstring focusName;
      int focus = ListView_GetNextItem(pane.list, -1, LVNI_FOCUSED);
      if (focus >= 0 && focus < static_cast<int>(pane.items.size())) {
        focusName = pane.items[focus].getFileName();
      }
      std::vector<FileInfo> before = selectedFiles(side);
      pane.ascending = pane.sortColumn == column ? !pane.ascending : true;
      pane.sortColumn = column;
      sortItems(side);
      // The same items stay selected in their new places.
      ListView_SetItemState(pane.list, -1, 0, LVIS_SELECTED | LVIS_FOCUSED);
      for (size_t i = 0; i < pane.items.size(); i++) {
        for (const FileInfo &info : before) {
          if (_wcsicmp(info.getFileName(), pane.items[i].getFileName()) == 0) {
            ListView_SetItemState(pane.list, static_cast<int>(i), LVIS_SELECTED, LVIS_SELECTED);
          }
        }
        if (!focusName.empty() && _wcsicmp(focusName.c_str(), pane.items[i].getFileName()) == 0) {
          ListView_SetItemState(pane.list, static_cast<int>(i), LVIS_FOCUSED, LVIS_FOCUSED);
        }
      }
      InvalidateRect(pane.list, 0, FALSE);
      HWND listHeader = ListView_GetHeader(pane.list);
      if (listHeader != 0) {
        InvalidateRect(listHeader, 0, TRUE);
      }
      return 0;
    }
    case LVN_BEGINDRAG:
      beginDrag(side);
      return 0;
    case LVN_GETDISPINFOW:
    {
      // Screen readers and tooltips read the names.
      NMLVDISPINFOW *info = reinterpret_cast<NMLVDISPINFOW *>(lParam);
      if ((info->item.mask & LVIF_TEXT) && info->item.iItem >= 0 &&
          info->item.iItem < static_cast<int>(m_panes[side].items.size())) {
        std::wstring text = itemText(side, info->item.iItem, info->item.iSubItem);
        wcsncpy_s(info->item.pszText, info->item.cchTextMax, text.c_str(), _TRUNCATE);
      }
      return 0;
    }
    case LVN_ODFINDITEMW:
    {
      // Typing the first letters of a name selects it.
      NMLVFINDITEMW *find = reinterpret_cast<NMLVFINDITEMW *>(lParam);
      if ((find->lvfi.flags & LVFI_STRING) == 0 || find->lvfi.psz == 0) {
        return -1;
      }
      const Pane &pane = m_panes[side];
      size_t length = wcslen(find->lvfi.psz);
      int count = static_cast<int>(pane.items.size());
      for (int n = 0; n < count; n++) {
        int i = (find->iStart + n) % (count == 0 ? 1 : count);
        if (_wcsnicmp(pane.items[i].getFileName(), find->lvfi.psz, length) == 0) {
          return i;
        }
      }
      return -1;
    }
    }
    break;
  }
  case WM_CONTEXTMENU:
  {
    HWND source = reinterpret_cast<HWND>(wParam);
    int side = source == m_panes[REMOTE].list ? REMOTE : source == m_panes[LOCAL].list ? LOCAL : -1;
    if (side >= 0) {
      POINT screen = { static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam)) };
      showContextMenu(side, screen, lParam == -1);
      return 0;
    }
    break;
  }
  case WM_CTLCOLOREDIT:
  {
    HDC dc = reinterpret_cast<HDC>(wParam);
    SetTextColor(dc, gdi(currentTheme().text));
    SetBkColor(dc, gdi(currentTheme().field));
    return reinterpret_cast<LRESULT>(m_fieldBrush);
  }
  case WM_MOUSEMOVE:
  {
    if (m_dragSide >= 0) {
      POINT screen = { static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam)) };
      ClientToScreen(m_hwnd, &screen);
      updateDrag(screen);
      return 0;
    }
    if (!m_trackingMouse) {
      TRACKMOUSEEVENT track = { sizeof(track), TME_LEAVE, m_hwnd, 0 };
      m_trackingMouse = TrackMouseEvent(&track) != FALSE;
    }
    float x = m_chrome.pixelsToDips(static_cast<short>(LOWORD(lParam)));
    float y = m_chrome.pixelsToDips(static_cast<short>(HIWORD(lParam)));
    setHot(partAt(x, y));
    return 0;
  }
  case WM_MOUSELEAVE:
    m_trackingMouse = false;
    setHot(0);
    return 0;
  case WM_LBUTTONDOWN:
  case WM_LBUTTONDBLCLK:
  {
    float x = m_chrome.pixelsToDips(static_cast<short>(LOWORD(lParam)));
    float y = m_chrome.pixelsToDips(static_cast<short>(HIWORD(lParam)));
    for (int side = LOCAL; side <= REMOTE; side++) {
      if (m_panes[side].edit != 0 && IsWindowVisible(m_panes[side].edit) &&
          !contains(m_panes[side].pathBox, x, y)) {
        endPathEdit(side, false);
      }
    }
    const Part *part = partAt(x, y);
    m_pressKind = PART_NONE;
    if (part != 0 && part->enabled) {
      // The click happens on release over the same part.
      m_pressKind = part->kind;
      m_pressSide = part->side;
      m_pressIndex = part->index;
      SetCapture(m_hwnd);
      invalidate();
    }
    return 0;
  }
  case WM_LBUTTONUP:
  {
    if (m_dragSide >= 0) {
      endDrag(true);
      return 0;
    }
    if (GetCapture() == m_hwnd) {
      ReleaseCapture();
    }
    float x = m_chrome.pixelsToDips(static_cast<short>(LOWORD(lParam)));
    float y = m_chrome.pixelsToDips(static_cast<short>(HIWORD(lParam)));
    const Part *part = partAt(x, y);
    PartKind pressed = m_pressKind;
    m_pressKind = PART_NONE;
    if (part != 0 && pressed != PART_NONE && part->kind == pressed && part->side == m_pressSide &&
        part->index == m_pressIndex) {
      Part copy = *part;
      onClick(copy);
    }
    invalidate();
    return 0;
  }
  case WM_CAPTURECHANGED:
    if (m_dragSide >= 0 && reinterpret_cast<HWND>(lParam) != m_hwnd) {
      endDrag(false);
    }
    invalidate();
    return 0;
  case WM_SETCURSOR:
    if (m_dragSide >= 0) {
      return TRUE;
    }
    break;
  case WM_MOUSEWHEEL:
  {
    POINT screen = { static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam)) };
    ScreenToClient(m_hwnd, &screen);
    float y = m_chrome.pixelsToDips(screen.y);
    if (y >= m_queue.top && y < m_queue.bottom) {
      short delta = static_cast<short>(HIWORD(wParam));
      if (delta < 0) {
        m_queueScroll++;
      } else if (m_queueScroll > 0) {
        m_queueScroll--;
      }
      layout();
      return 0;
    }
    break;
  }
  case WM_KEYDOWN:
    if (wParam == VK_ESCAPE && m_dragSide >= 0) {
      endDrag(false);
      return 0;
    }
    break;
  case WM_SETFOCUS:
    if (m_panes[m_activeSide].list != 0) {
      SetFocus(m_panes[m_activeSide].list);
    }
    return 0;
  case WM_ACTIVATE:
    invalidate();
    break;
  case WM_SIZE:
    if (wParam != SIZE_MINIMIZED) {
      m_chrome.resize(LOWORD(lParam), HIWORD(lParam));
      layout();
    }
    return 0;
  case WM_GETMINMAXINFO:
  {
    MINMAXINFO *info = reinterpret_cast<MINMAXINFO *>(lParam);
    UINT dpi = DpiUtils::getDpiForWindow(m_hwnd);
    info->ptMinTrackSize.x = DpiUtils::scale(static_cast<int>(kMinWidth), dpi);
    info->ptMinTrackSize.y = DpiUtils::scale(static_cast<int>(kMinHeight), dpi);
    return 0;
  }
  case WM_DPICHANGED:
  {
    m_chrome.setDpi(LOWORD(wParam));
    const RECT *suggested = reinterpret_cast<const RECT *>(lParam);
    updateFonts();
    // The rows are measured once per list: new lists for the new size.
    destroyLists();
    createLists();
    applyTheme();
    for (int side = LOCAL; side <= REMOTE; side++) {
      ListView_SetItemCountEx(m_panes[side].list, static_cast<int>(m_panes[side].items.size()), 0);
    }
    SetWindowPos(m_hwnd, 0, suggested->left, suggested->top, suggested->right - suggested->left,
                 suggested->bottom - suggested->top, SWP_NOZORDER | SWP_NOACTIVATE);
    layout();
    return 0;
  }
  case WM_ERASEBKGND:
    return 1;
  case WM_PAINT:
    paint();
    return 0;
  case WM_CLOSE:
    tryClose();
    return 0;
  case WM_FT_PROGRESS:
  {
    UINT64 copied;
    UINT64 total;
    {
      std::lock_guard<std::mutex> lock(m_progressLock);
      copied = m_progressCopied;
      total = m_progressTotal;
      m_progressPosted = false;
    }
    Job *job = runningJob();
    if (job != 0) {
      job->copied = copied;
      job->total = total;
      job->rate.sample(copied, nowMs());
      InvalidateRect(m_hwnd, 0, FALSE);
    }
    return 0;
  }
  case WM_FT_TEXT:
  {
    std::wstring *text = reinterpret_cast<std::wstring *>(lParam);
    bool error = wParam != 0;
    Job *job = runningJob();
    if (job != 0) {
      if (error) {
        job->errors.push_back(*text);
      } else {
        job->detail = *text;
      }
    }
    if (error || job == 0) {
      setStatus(*text, error);
    }
    delete text;
    return 0;
  }
  case WM_FT_STARTED:
    if (!m_statusError) {
      setStatus(tr(T::FtStatusWorking), false);
    }
    layout();
    return 0;
  case WM_FT_PROMPT_CANCEL:
  {
    Job *job = runningJob();
    if (job != 0) {
      job->cancelRequested = true;
    }
    invalidate();
    return 0;
  }
  case WM_FT_FINISHED:
  {
    int state = static_cast<int>(wParam);
    int result = static_cast<int>(lParam);
    // As the TightVNC dialog: the operation leaves the message listeners
    // first, then the core moves on (which may list a folder again).
    m_core->onOperationFinished();
    if (state == kUploadState || state == kDownloadState) {
      finishRunningJob();
    }
    if (state == kFileListState && result == 0) {
      m_panes[REMOTE].loading = false;
      m_panes[REMOTE].pendingFolder.clear();
      m_panes[REMOTE].select.clear();
      invalidatePane(REMOTE);
    }
    m_core->onUpdateState(state, result);
    if (m_isClosing) {
      // The window goes once the core is idle again (the listing that follows
      // an upload included), so that a new window finds it ready.
      if (m_core->isNothingState()) {
        DestroyWindow(m_hwnd);
      }
      return 0;
    }
    if (m_core->isNothingState()) {
      if (!m_statusError) {
        setStatus(tr(T::FtStatusReady), false);
      }
      pumpQueue();
    }
    layout();
    return 0;
  }
  case WM_DESTROY:
    if (m_tooltip != 0) {
      DestroyWindow(m_tooltip);
      m_tooltip = 0;
    }
    break;
  case WM_NCDESTROY:
  {
    SetWindowLongPtr(m_hwnd, GWLP_USERDATA, 0);
    LRESULT result = DefWindowProc(m_hwnd, message, wParam, lParam);
    m_hwnd = 0;
    for (int side = LOCAL; side <= REMOTE; side++) {
      m_panes[side].list = 0;
      m_panes[side].edit = 0;
    }
    if (m_listFont != 0) {
      DeleteObject(m_listFont);
      m_listFont = 0;
    }
    if (m_headerFont != 0) {
      DeleteObject(m_headerFont);
      m_headerFont = 0;
    }
    if (m_fieldBrush != 0) {
      DeleteObject(m_fieldBrush);
      m_fieldBrush = 0;
    }
    return result;
  }
  }
  return DefWindowProc(m_hwnd, message, wParam, lParam);
}

LRESULT CALLBACK FileTransferWindow::listProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam,
                                              UINT_PTR, DWORD_PTR data)
{
  FileTransferWindow *window = reinterpret_cast<FileTransferWindow *>(data);
  int side = hwnd == window->m_panes[REMOTE].list ? REMOTE : LOCAL;
  bool handled = false;
  LRESULT result = window->onListMessage(side, hwnd, message, wParam, lParam, &handled);
  if (handled) {
    return result;
  }
  if (message == WM_NCDESTROY) {
    RemoveWindowSubclass(hwnd, listProc, kListSubclass);
  }
  return DefSubclassProc(hwnd, message, wParam, lParam);
}

LRESULT FileTransferWindow::onListMessage(int side, HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam,
                                          bool *handled)
{
  bool control = GetKeyState(VK_CONTROL) < 0;
  bool shift = GetKeyState(VK_SHIFT) < 0;
  switch (message) {
  case WM_GETDLGCODE:
    *handled = true;
    return DLGC_WANTALLKEYS | DefSubclassProc(hwnd, message, wParam, lParam);
  case WM_KEYDOWN:
    switch (wParam) {
    case VK_TAB:
    {
      // Tab and Shift+Tab: the other side.
      int other = side == LOCAL ? REMOTE : LOCAL;
      if (m_panes[other].list != 0) {
        SetFocus(m_panes[other].list);
      }
      *handled = true;
      return 0;
    }
    case VK_RETURN:
      openSelected(side);
      *handled = true;
      return 0;
    case VK_BACK:
      goUp(side);
      *handled = true;
      return 0;
    case VK_F2:
      renameSelected(side);
      *handled = true;
      return 0;
    case VK_F5:
      refresh(side);
      *handled = true;
      return 0;
    case VK_DELETE:
      deleteSelected(side);
      *handled = true;
      return 0;
    case VK_ESCAPE:
      if (m_dragSide >= 0) {
        endDrag(false);
      } else {
        PostMessage(m_hwnd, WM_CLOSE, 0, 0);
      }
      *handled = true;
      return 0;
    case VK_F4:
      beginPathEdit(side);
      *handled = true;
      return 0;
    case 'L':
      if (control) {
        beginPathEdit(side);
        *handled = true;
        return 0;
      }
      break;
    case 'A':
      if (control) {
        ListView_SetItemState(hwnd, -1, LVIS_SELECTED, LVIS_SELECTED);
        *handled = true;
        return 0;
      }
      break;
    case 'N':
      if (control && shift) {
        newFolder(side);
        *handled = true;
        return 0;
      }
      break;
    case 'C':
      if (control && shift) {
        copyPath(side);
        *handled = true;
        return 0;
      }
      break;
    case VK_RIGHT:
      if (control && side == LOCAL) {
        transferSelection(LOCAL);
        *handled = true;
        return 0;
      }
      break;
    case VK_LEFT:
      if (control && side == REMOTE) {
        transferSelection(REMOTE);
        *handled = true;
        return 0;
      }
      break;
    }
    break;
  case WM_SYSKEYDOWN:
    if (wParam == VK_LEFT) {
      goBack(side);
      *handled = true;
      return 0;
    }
    if (wParam == VK_UP) {
      goUp(side);
      *handled = true;
      return 0;
    }
    break;
  case WM_CHAR:
    // No beep for the keys handled above.
    if (wParam == L'\r' || wParam == L'\t' || wParam == 0x1B || wParam == L'\b' ||
        (control && (wParam == 1 || wParam == 12 || wParam == 14 || wParam == 3))) {
      *handled = true;
      return 0;
    }
    break;
  case WM_MOUSEMOVE:
  {
    LVHITTESTINFO hit;
    ZeroMemory(&hit, sizeof(hit));
    hit.pt.x = static_cast<short>(LOWORD(lParam));
    hit.pt.y = static_cast<short>(HIWORD(lParam));
    int item = ListView_HitTest(hwnd, &hit);
    Pane &pane = m_panes[side];
    if (item != pane.hotItem) {
      int old = pane.hotItem;
      pane.hotItem = item;
      if (old >= 0) {
        ListView_RedrawItems(hwnd, old, old);
      }
      if (item >= 0) {
        ListView_RedrawItems(hwnd, item, item);
      }
      TRACKMOUSEEVENT track = { sizeof(track), TME_LEAVE, hwnd, 0 };
      TrackMouseEvent(&track);
    }
    break;
  }
  case WM_MOUSELEAVE:
  {
    Pane &pane = m_panes[side];
    if (pane.hotItem >= 0) {
      int old = pane.hotItem;
      pane.hotItem = -1;
      ListView_RedrawItems(hwnd, old, old);
    }
    break;
  }
  case WM_PAINT:
  {
    LRESULT result = DefSubclassProc(hwnd, message, wParam, lParam);
    paintEmptyList(side, hwnd);
    *handled = true;
    return result;
  }
  case WM_DROPFILES:
    if (side == REMOTE) {
      onExplorerDrop(reinterpret_cast<HDROP>(wParam));
      *handled = true;
      return 0;
    }
    break;
  }
  return 0;
}

LRESULT CALLBACK FileTransferWindow::headerProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam,
                                                UINT_PTR, DWORD_PTR data)
{
  FileTransferWindow *window = reinterpret_cast<FileTransferWindow *>(data);
  switch (message) {
  case WM_PAINT:
    window->paintListHeader(hwnd);
    return 0;
  case WM_ERASEBKGND:
    return 1;
  case HDM_LAYOUT:
  {
    // A header as tall as a row.
    LRESULT result = DefSubclassProc(hwnd, message, wParam, lParam);
    HDLAYOUT *layout = reinterpret_cast<HDLAYOUT *>(lParam);
    if (layout != 0 && layout->pwpos != 0 && layout->prc != 0 && window->m_rowHeight > 0) {
      int height = window->m_rowHeight;
      layout->pwpos->cy = height;
      layout->prc->top = layout->pwpos->y + height;
    }
    return result;
  }
  case WM_NCDESTROY:
    RemoveWindowSubclass(hwnd, headerProc, kHeaderSubclass);
    break;
  }
  return DefSubclassProc(hwnd, message, wParam, lParam);
}

LRESULT CALLBACK FileTransferWindow::editProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam,
                                              UINT_PTR, DWORD_PTR data)
{
  FileTransferWindow *window = reinterpret_cast<FileTransferWindow *>(data);
  int side = hwnd == window->m_panes[REMOTE].edit ? REMOTE : LOCAL;
  switch (message) {
  case WM_GETDLGCODE:
    return DLGC_WANTALLKEYS | DefSubclassProc(hwnd, message, wParam, lParam);
  case WM_KEYDOWN:
    if (wParam == VK_RETURN) {
      window->endPathEdit(side, true);
      return 0;
    }
    if (wParam == VK_ESCAPE) {
      window->endPathEdit(side, false);
      if (window->m_panes[side].list != 0) {
        SetFocus(window->m_panes[side].list);
      }
      return 0;
    }
    break;
  case WM_CHAR:
    if (wParam == L'\r' || wParam == 0x1B) {
      return 0;
    }
    break;
  case WM_KILLFOCUS:
    window->endPathEdit(side, false);
    break;
  case WM_NCDESTROY:
    RemoveWindowSubclass(hwnd, editProc, kEditSubclass);
    break;
  }
  return DefSubclassProc(hwnd, message, wParam, lParam);
}
