// Copyright (C) 2026 FarSightVNC contributors.
// Licensed under the GNU GPL, version 2 or (at your option) any later version.

// Standard and updater-lib headers first: they must see <windows.h> macros
// (min/max) only after they are parsed.
#include "updater/FsUtil.h"
#include "updater/MarkdownLite.h"
#include "updater/UpdateTypes.h"

#include "UpdateDialog.h"

#include "UpdateHeaderView.h"
#include "resource.h"
#include "gui/DpiUtils.h"
#include "gui/d2d/Theme.h"
#include "shell/UiText.h"
#include "win-system/WindowsApplication.h"

#include <commctrl.h>
#include <shellapi.h>
#include <stdio.h>

using fsv::i18n::T;
using fsv::i18n::tr;

namespace {

// Layout in DIPs (the window follows the DPI of its monitor).
const float CLIENT_WIDTH = 580.0f;
const float MARGIN = 24.0f;
const float SECTION_GAP = 20.0f;
const float NOTES_HEADING_HEIGHT = 24.0f;
const float NOTES_HEIGHT = 190.0f;
const float NOTE_HEIGHT = 40.0f;
const float CHECK_HEIGHT = 24.0f;
const float BUTTON_HEIGHT = 34.0f;
const float BUTTON_GAP = 8.0f;
const float BUTTON_MIN_WIDTH = 88.0f;
const float BUTTON_PADDING = 16.0f;
const float FONT_SIZE = 14.0f;
const float HEADING_SIZE = 15.5f;

// Template controls the drawn header replaces: always hidden.
const UINT REPLACED_CONTROLS[] = {
  IDC_UPDATE_STATUS,
  IDC_UPDATE_CAP_CURRENT, IDC_UPDATE_CURRENT,
  IDC_UPDATE_CAP_AVAILABLE, IDC_UPDATE_AVAILABLE,
  IDC_UPDATE_CAP_DATE, IDC_UPDATE_DATE,
  IDC_UPDATE_CAP_CHANNEL, IDC_UPDATE_CHANNEL,
  IDC_UPDATE_GITHUB_LINK,
  IDC_UPDATE_PROGRESS, IDC_UPDATE_PROGRESS_TEXT,
};

const UINT ALL_BUTTONS[] = {
  IDC_UPDATE_DOWNLOAD, IDC_UPDATE_LATER, IDC_UPDATE_SKIP, IDC_UPDATE_RELEASES,
  IDC_UPDATE_CANCEL_DOWNLOAD, IDC_UPDATE_CANCEL_STAGED, IDC_UPDATE_RESTART, IDC_UPDATE_RETRY,
  IDOK, IDCANCEL,
};

// Plain-text fallback of the release notes for the EDIT control (CRLF).
std::wstring plainNotes(const fsv::update::Document &document)
{
  const std::wstring wide = fsv::update::utf8ToWide(fsv::update::toPlainText(document));
  std::wstring result;
  result.reserve(wide.size() + wide.size() / 16);
  for (size_t i = 0; i < wide.size(); i++) {
    if (wide[i] == L'\n') {
      result += L"\r\n";
    } else {
      result += wide[i];
    }
  }
  return result;
}

std::wstring format(T id, const std::wstring &value)
{
  wchar_t text[256];
  swprintf_s(text, tr(id), value.c_str());
  return text;
}

}

UpdateDialog::UpdateDialog(Host *host)
: BaseDialog(IDD_UPDATE_DIALOG),
  m_host(host),
  m_state(State::Checking),
  m_autoCheck(true),
  m_includePrereleases(false),
  m_received(0),
  m_total(0),
  m_owner(0),
  m_richNotes(false),
  m_notesDirty(true),
  m_font(0),
  m_headingFont(0),
  m_centered(false)
{
}

UpdateDialog::~UpdateDialog()
{
  m_header.reset();
  deleteFonts();
}

void UpdateDialog::deleteFonts()
{
  if (m_font != 0) {
    DeleteObject(m_font);
    m_font = 0;
  }
  if (m_headingFont != 0) {
    DeleteObject(m_headingFont);
    m_headingFont = 0;
  }
  if (m_boldFont != 0) {
    DeleteObject(m_boldFont);
    m_boldFont = 0;
  }
}

void UpdateDialog::setOptions(bool autoCheck, bool includePrereleases)
{
  m_autoCheck = autoCheck;
  m_includePrereleases = includePrereleases;
  if (isCreated()) {
    CheckDlgButton(m_ctrlThis.getWindow(), IDC_UPDATE_AUTOCHECK,
                   m_autoCheck ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(m_ctrlThis.getWindow(), IDC_UPDATE_PRERELEASE,
                   m_includePrereleases ? BST_CHECKED : BST_UNCHECKED);
  }
}

void UpdateDialog::setOwner(HWND owner)
{
  m_owner = owner;
}

void UpdateDialog::setAvailable(const AvailableInfo &info)
{
  m_available = info;
  m_notes = fsv::update::parseMarkdown(info.notesMarkdown);
  m_notesDirty = true;
}

void UpdateDialog::present(State state, const std::wstring &text, Focus focus)
{
  m_state = state;
  m_text = text;

  bool wasOpen = isCreated();
  if (!wasOpen) {
    INITCOMMONCONTROLSEX icc = {};
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_LINK_CLASS | ICC_PROGRESS_CLASS | ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icc);

    loadIcon(IDI_APPICON);
    m_centered = false;
    create(); // WM_INITDIALOG calls apply()
    WindowsApplication::addModelessDialog(m_ctrlThis.getWindow());
    if (focus == Focus::Keep) {
      focus = Focus::NoActivate;
    }
  } else {
    apply();
  }

  HWND window = m_ctrlThis.getWindow();
  if (window == 0) {
    return;
  }
  if (m_owner != 0 && IsWindow(m_owner) &&
      (HWND)GetWindowLongPtr(window, GWLP_HWNDPARENT) != m_owner) {
    SetWindowLongPtr(window, GWLP_HWNDPARENT, (LONG_PTR)m_owner);
  }
  if (!m_centered) {
    RECT bounds;
    if (GetWindowRect(window, &bounds)) {
      setCenteredBounds(bounds.right - bounds.left, bounds.bottom - bounds.top);
    }
  }
  switch (focus) {
  case Focus::Activate:
    ShowWindow(window, SW_SHOW);
    SetForegroundWindow(window);
    {
      LRESULT def = SendMessage(window, DM_GETDEFID, 0, 0);
      if (HIWORD(def) == DC_HASDEFID) {
        HWND button = GetDlgItem(window, LOWORD(def));
        if (button != 0) {
          SendMessage(window, WM_NEXTDLGCTL, (WPARAM)button, TRUE);
        }
      }
    }
    break;
  case Focus::NoActivate: {
    // Visible without taking the focus: on top of the other windows (and
    // always above its owner shell), with the taskbar button flashing until
    // FarSightVNC comes to the foreground.
    if (!IsWindowVisible(window)) {
      ShowWindow(window, SW_SHOWNOACTIVATE);
    }
    SetWindowPos(window, HWND_TOP, 0, 0, 0, 0, SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOSIZE);
    FLASHWINFO flash = {};
    flash.cbSize = sizeof(flash);
    flash.hwnd = (m_owner != 0 && IsWindow(m_owner)) ? m_owner : window;
    flash.dwFlags = FLASHW_TRAY | FLASHW_TIMERNOFG;
    FlashWindowEx(&flash);
    break;
  }
  case Focus::Keep:
    break;
  }
}

void UpdateDialog::setProgress(std::uint64_t received, std::uint64_t total)
{
  m_received = received;
  m_total = total;
  if (isCreated() && m_state == State::Downloading && m_header) {
    bool verifying = m_total > 0 && m_received >= m_total;
    UpdateHeaderView::Model model = headerModel();
    float before = m_header->heightFor(contentWidth());
    m_header->setModel(model);
    if (verifying || m_header->heightFor(contentWidth()) != before) {
      apply();
    }
  }
}

void UpdateDialog::reopen(Focus focus)
{
  present(m_state, m_text, focus);
}

void UpdateDialog::close()
{
  if (isCreated()) {
    kill(IDCANCEL);
  }
}

BOOL UpdateDialog::onInitDialog()
{
  HWND window = m_ctrlThis.getWindow();
  createNotesControl();
  // A thin border around the RichEdit: its background is the field color,
  // which is the dialog color in the light theme.
  if (m_richNotes) {
    m_theme.addBorder(IDC_UPDATE_NOTES);
  }
  m_theme.setMuted(IDC_UPDATE_NOTE);
  m_theme.setOnApplied([this]() {
    if (m_richNotes) {
      m_notesView.setTheme(currentTheme());
    }
  });
  m_theme.setOnDpiChanged([this]() {
    if (m_richNotes) {
      m_notesView.refresh(); // font sizes follow the new DPI
    }
    apply();
  });
  // "Try again" is not in the template.
  HWND retry = CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON, 0, 0, 0, 0,
                               window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_UPDATE_RETRY)),
                               GetModuleHandle(0), 0);
  SetWindowPos(retry, GetDlgItem(window, IDC_UPDATE_DOWNLOAD), 0, 0, 0, 0,
               SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
  m_header.reset(new UpdateHeaderView(window));
  m_theme.attach(window);
  m_notesDirty = true;
  apply();
  // No control takes the focus here: automatic results are shown unfocused.
  return FALSE;
}

BOOL UpdateDialog::onNotify(UINT controlID, LPARAM data)
{
  const NMHDR *header = reinterpret_cast<const NMHDR *>(data);
  if (header != 0 && header->code == NM_CUSTOMDRAW && m_primary != 0 &&
      header->hwndFrom == GetDlgItem(window(), m_primary)) {
    LRESULT result = paintPrimary(reinterpret_cast<const NMCUSTOMDRAW *>(data));
    SetWindowLongPtr(window(), DWLP_MSGRESULT, result);
    return TRUE;
  }
  // A click on a link of the release notes: the URL comes from the range map
  // of the RichEdit, and is checked again before it is opened.
  std::wstring url;
  if (m_richNotes && m_notesView.handleNotify(header, url)) {
    if (fsv::update::isAllowedLinkUrl(fsv::update::wideToUtf8(url))) {
      openUrl(url);
    }
    return TRUE;
  }
  return FALSE;
}

BOOL UpdateDialog::onCommand(UINT controlID, UINT notificationID)
{
  if (notificationID != BN_CLICKED) {
    return FALSE;
  }
  switch (controlID) {
  case IDC_UPDATE_DOWNLOAD:
    if (m_host != 0) {
      m_host->onUpdateDownloadRequested();
    }
    break;
  case IDC_UPDATE_LATER:
  case IDOK:
  case IDCANCEL:
    close();
    break;
  case IDC_UPDATE_SKIP:
    if (m_host != 0) {
      m_host->onUpdateSkipRequested();
    }
    close();
    break;
  case IDC_UPDATE_RELEASES:
    // The page of the release offered, else the list of releases.
    if (m_state == State::Available && !m_available.releaseUrl.empty()) {
      openUrl(m_available.releaseUrl);
    } else {
      openUrl(fsv::update::utf8ToWide(fsv::update::kReleasesPageUrl));
    }
    break;
  case IDC_UPDATE_RETRY:
    if (m_host != 0) {
      m_host->onUpdateRetryRequested();
    }
    break;
  case IDC_UPDATE_CANCEL_DOWNLOAD:
    EnableWindow(GetDlgItem(m_ctrlThis.getWindow(), IDC_UPDATE_CANCEL_DOWNLOAD), FALSE);
    if (m_host != 0) {
      m_host->onUpdateCancelDownload();
    }
    break;
  case IDC_UPDATE_CANCEL_STAGED:
    if (m_host != 0) {
      m_host->onUpdateCancelStaged();
    }
    close();
    break;
  case IDC_UPDATE_RESTART:
    if (m_host != 0) {
      m_host->onUpdateRestartRequested();
    }
    break;
  case IDC_UPDATE_AUTOCHECK:
    m_autoCheck = IsDlgButtonChecked(m_ctrlThis.getWindow(), IDC_UPDATE_AUTOCHECK) == BST_CHECKED;
    if (m_host != 0) {
      m_host->onUpdateAutoCheckToggled(m_autoCheck);
    }
    break;
  case IDC_UPDATE_PRERELEASE:
    m_includePrereleases =
      IsDlgButtonChecked(m_ctrlThis.getWindow(), IDC_UPDATE_PRERELEASE) == BST_CHECKED;
    if (m_host != 0) {
      m_host->onUpdatePrereleaseToggled(m_includePrereleases);
    }
    break;
  }
  return FALSE;
}

BOOL UpdateDialog::onDestroy()
{
  WindowsApplication::removeModelessDialog(m_ctrlThis.getWindow());
  m_theme.detach();
  m_header.reset();
  m_richNotes = false; // the RichEdit is destroyed with the dialog
  // Also when the window goes without close() (its owner was destroyed):
  // never keep a handle that Windows may give to another window.
  m_ctrlThis.setWindow(NULL);
  return FALSE;
}

void UpdateDialog::createNotesControl()
{
  HWND window = m_ctrlThis.getWindow();
  HWND placeholder = GetDlgItem(window, IDC_UPDATE_NOTES);
  m_richNotes = false;
  if (placeholder == 0) {
    return;
  }
  SendMessage(placeholder, EM_SETLIMITTEXT, 1000000, 0);
  if (!MarkdownRichEdit::ensureLibrary()) {
    return; // no msftedit.dll: the plain EDIT shows the notes as text
  }
  RECT rect;
  GetWindowRect(placeholder, &rect);
  MapWindowPoints(0, window, reinterpret_cast<POINT *>(&rect), 2);
  // The id moves to the RichEdit, so every control id lookup finds it.
  SetWindowLongPtr(placeholder, GWLP_ID, 0);
  HWND rich = m_notesView.create(window, IDC_UPDATE_NOTES, rect);
  if (rich == 0) {
    SetWindowLongPtr(placeholder, GWLP_ID, IDC_UPDATE_NOTES);
    return;
  }
  // Same place in the tab order as the EDIT of the template.
  SetWindowPos(rich, placeholder, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
  DestroyWindow(placeholder);
  m_richNotes = true;
}

void UpdateDialog::showNotes()
{
  if (!m_notesDirty) {
    return;
  }
  m_notesDirty = false;
  if (m_richNotes) {
    m_notesView.setMarkdown(m_notes);
  } else {
    setText(IDC_UPDATE_NOTES, plainNotes(m_notes));
    SendDlgItemMessage(m_ctrlThis.getWindow(), IDC_UPDATE_NOTES, EM_SETSEL, 0, 0);
  }
}

void UpdateDialog::showControl(UINT id, bool visible)
{
  HWND control = GetDlgItem(m_ctrlThis.getWindow(), id);
  if (control != 0) {
    ShowWindow(control, visible ? SW_SHOWNA : SW_HIDE);
  }
}

HWND UpdateDialog::window() const
{
  return const_cast<UpdateDialog *>(this)->m_ctrlThis.getWindow();
}

int UpdateDialog::px(float dips) const
{
  UINT dpi = DpiUtils::getDpiForWindow(window());
  return MulDiv(static_cast<int>(dips * 100.0f + 0.5f), dpi == 0 ? 96 : dpi, 9600);
}

float UpdateDialog::contentWidth() const
{
  return CLIENT_WIDTH - 2.0f * MARGIN;
}

void UpdateDialog::place(UINT id, float x, float y, float width, float height)
{
  HWND control = GetDlgItem(m_ctrlThis.getWindow(), id);
  if (control != 0) {
    SetWindowPos(control, 0, px(x), px(y), px(width), px(height), SWP_NOZORDER | SWP_NOACTIVATE);
  }
}

void UpdateDialog::setText(UINT id, const std::wstring &text)
{
  SetDlgItemTextW(m_ctrlThis.getWindow(), id, text.c_str());
}

void UpdateDialog::updateFonts()
{
  HWND window = m_ctrlThis.getWindow();
  UINT dpi = DpiUtils::getDpiForWindow(window);
  if (m_font != 0 && dpi == m_fontDpi) {
    return;
  }
  deleteFonts();
  m_fontDpi = dpi;
  const wchar_t *family = currentTheme().fontFamily;
  m_font = CreateFontW(-px(FONT_SIZE), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                       DEFAULT_PITCH | FF_DONTCARE, family);
  m_boldFont = CreateFontW(-px(FONT_SIZE), 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                           DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                           CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, family);
  m_headingFont = CreateFontW(-px(HEADING_SIZE), 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                              DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                              CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, family);
  for (HWND child = GetWindow(window, GW_CHILD); child != 0; child = GetWindow(child, GW_HWNDNEXT)) {
    int id = GetDlgCtrlID(child);
    if (id == IDC_UPDATE_NOTES && m_richNotes) {
      continue; // the RichEdit has the fonts of the Markdown
    }
    HFONT font = id == IDC_UPDATE_NOTES_LABEL ? m_headingFont : m_font;
    SendMessage(child, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
  }
  if (m_header) {
    m_header->setDpi(dpi);
  }
}

float UpdateDialog::buttonWidth(UINT id) const
{
  HWND button = GetDlgItem(window(), id);
  wchar_t text[128] = L"";
  GetWindowTextW(button, text, 128);
  float width = BUTTON_MIN_WIDTH;
  HDC dc = GetDC(button);
  if (dc != 0) {
    HGDIOBJ old = SelectObject(dc, id == m_primary && m_boldFont != 0 ? m_boldFont : m_font);
    SIZE extent;
    if (GetTextExtentPoint32W(dc, text, static_cast<int>(wcslen(text)), &extent)) {
      UINT dpi = DpiUtils::getDpiForWindow(window());
      float dips = extent.cx * 96.0f / (dpi == 0 ? 96.0f : static_cast<float>(dpi));
      width = (std::max)(width, dips + 2.0f * BUTTON_PADDING);
    }
    SelectObject(dc, old);
    ReleaseDC(button, dc);
  }
  return width;
}

float UpdateDialog::checkWidth(UINT id) const
{
  // The box and the text.
  return (std::min)(contentWidth(), buttonWidth(id) - 2.0f * BUTTON_PADDING + 28.0f);
}

void UpdateDialog::setCenteredBounds(int width, int height)
{
  HWND window = m_ctrlThis.getWindow();
  RECT anchor;
  bool hasOwner = m_owner != 0 && !IsIconic(m_owner) && GetWindowRect(m_owner, &anchor);
  HMONITOR monitor = hasOwner ? MonitorFromRect(&anchor, MONITOR_DEFAULTTONEAREST)
                              : MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST);
  MONITORINFO info = { sizeof(info) };
  if (!GetMonitorInfo(monitor, &info)) {
    SetWindowPos(window, 0, 0, 0, width, height, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    return;
  }
  const RECT &area = hasOwner ? anchor : info.rcWork;
  LONG x = area.left + (area.right - area.left - width) / 2;
  LONG y = area.top + (area.bottom - area.top - height) / 2;
  x = (std::max)(info.rcWork.left, (std::min)(x, info.rcWork.right - width));
  y = (std::max)(info.rcWork.top, (std::min)(y, info.rcWork.bottom - height));
  m_centered = true;
  SetWindowPos(window, 0, x, y, width, height, SWP_NOZORDER | SWP_NOACTIVATE);
}

UpdateHeaderView::Model UpdateDialog::headerModel() const
{
  using Icon = UpdateHeaderView::Icon;
  using Step = UpdateHeaderView::StepState;
  UpdateHeaderView::Model model;
  model.message = m_text;
  bool steps = false;
  switch (m_state) {
  case State::Checking:
    model.icon = Icon::Checking;
    model.title = tr(T::UpdTitleChecking);
    model.progress = true;
    model.indeterminate = true;
    model.progressText = tr(T::UpdProgressChecking);
    break;
  case State::UpToDate:
    model.icon = Icon::Success;
    model.title = tr(T::UpdTitleUpToDate);
    break;
  case State::Updated:
    model.icon = Icon::Success;
    model.title = tr(T::UpdTitleUpdated);
    break;
  case State::Disabled:
    model.icon = Icon::Info;
    model.title = tr(T::UpdTitleDisabled);
    break;
  case State::Failed:
    model.icon = Icon::Error;
    model.title = tr(T::UpdTitleFailed);
    break;
  case State::StageFailed:
    model.icon = Icon::Error;
    model.title = tr(T::UpdTitleStageFailed);
    break;
  case State::Available:
    model.icon = Icon::App;
    model.title = tr(T::UpdTitleAvailable);
    break;
  case State::Downloading:
  {
    model.icon = Icon::App;
    steps = true;
    model.progress = true;
    bool verifying = m_total > 0 && m_received >= m_total;
    double receivedMb = static_cast<double>(m_received) / (1024.0 * 1024.0);
    wchar_t line[128];
    if (verifying) {
      model.title = tr(T::UpdTitleVerifying);
      model.message = tr(T::UpdVerifyingMessage);
      model.indeterminate = true;
      model.steps[0] = Step::Done;
      model.steps[1] = Step::Active;
      model.progressText = tr(T::UpdProgressVerifying);
    } else {
      model.title = tr(T::UpdTitleDownloading);
      model.steps[0] = Step::Active;
      if (m_total > 0) {
        double totalMb = static_cast<double>(m_total) / (1024.0 * 1024.0);
        unsigned permille = static_cast<unsigned>(m_received * 1000 / m_total);
        model.fraction = permille / 1000.0;
        swprintf_s(line, tr(T::UpdProgressBytes), receivedMb, totalMb, permille / 10);
        model.progressText = line;
      } else if (m_received > 0) {
        model.indeterminate = true;
        swprintf_s(line, tr(T::UpdProgressReceived), receivedMb);
        model.progressText = line;
      } else {
        model.indeterminate = true;
        model.progressText = tr(T::UpdProgressConnecting);
      }
    }
    break;
  }
  case State::Ready:
    model.icon = Icon::App;
    model.title = tr(T::UpdTitleReady);
    steps = true;
    model.steps[0] = Step::Done;
    model.steps[1] = Step::Done;
    model.steps[2] = Step::Active;
    break;
  }
  if (steps) {
    model.stepLabels[0] = tr(T::UpdStepDownload);
    model.stepLabels[1] = tr(T::UpdStepVerify);
    model.stepLabels[2] = tr(T::UpdStepInstall);
  }
  // The versions, once a release is known.
  bool versions = m_state == State::Available ||
                  ((m_state == State::Downloading || m_state == State::Ready) &&
                   !m_available.availableVersion.empty());
  if (versions) {
    model.currentLabel = tr(T::UpdInstalled);
    model.currentVersion = m_available.currentVersion;
    model.newLabel = tr(T::UpdNewVersion);
    model.newVersion = m_available.availableVersion;
    model.newDetail = m_available.releaseDate;
    if (!m_available.channel.empty()) {
      model.newDetail += (model.newDetail.empty() ? L"" : L" \x00B7 ") + m_available.channel;
    }
  }
  return model;
}

void UpdateDialog::apply()
{
  HWND window = m_ctrlThis.getWindow();
  if (window == 0) {
    return;
  }
  SetWindowTextW(window, tr(T::UpdWindowTitle));
  updateFonts();
  for (size_t i = 0; i < sizeof(REPLACED_CONTROLS) / sizeof(REPLACED_CONTROLS[0]); i++) {
    showControl(REPLACED_CONTROLS[i], false);
  }
  CheckDlgButton(window, IDC_UPDATE_AUTOCHECK, m_autoCheck ? BST_CHECKED : BST_UNCHECKED);
  CheckDlgButton(window, IDC_UPDATE_PRERELEASE, m_includePrereleases ? BST_CHECKED : BST_UNCHECKED);
  setText(IDC_UPDATE_AUTOCHECK, tr(T::SetAutoCheck));
  setText(IDC_UPDATE_PRERELEASE, tr(T::SetPrereleases));

  // The texts of the buttons.
  setText(IDC_UPDATE_DOWNLOAD, tr(T::UpdUpdateNow));
  setText(IDC_UPDATE_LATER, tr(T::UpdLater));
  setText(IDC_UPDATE_SKIP, tr(T::UpdSkip));
  setText(IDC_UPDATE_RELEASES, tr(m_state == State::Available && !m_available.releaseUrl.empty()
                                     ? T::UpdViewRelease
                                     : T::UpdReleasesPage));
  setText(IDC_UPDATE_CANCEL_DOWNLOAD, tr(T::UpdCancel));
  setText(IDC_UPDATE_CANCEL_STAGED, tr(T::UpdCancelUpdate));
  setText(IDC_UPDATE_RESTART, tr(T::UpdRestart));
  setText(IDC_UPDATE_RETRY, tr(T::UpdRetry));
  setText(IDOK, tr(T::UpdInstallLater));
  setText(IDCANCEL, tr(T::UpdClose));

  // The drawn header: icon, title, message, versions, steps, progress.
  float width = contentWidth();
  float y = MARGIN;
  if (m_header) {
    m_header->setModel(headerModel());
    float height = m_header->heightFor(width);
    SetWindowPos(m_header->getHWnd(), 0, px(MARGIN), px(y), px(width), px(height),
                 SWP_NOZORDER | SWP_NOACTIVATE);
    y += height;
  }

  // The release notes and the note of an available release.
  bool available = m_state == State::Available;
  showControl(IDC_UPDATE_NOTES_LABEL, available);
  showControl(IDC_UPDATE_NOTES, available);
  std::wstring note;
  if (available) {
    showNotes();
    y += SECTION_GAP;
    setText(IDC_UPDATE_NOTES_LABEL, format(T::UpdNotesHeading, m_available.availableVersion));
    place(IDC_UPDATE_NOTES_LABEL, MARGIN, y, width, NOTES_HEADING_HEIGHT);
    y += NOTES_HEADING_HEIGHT + 6.0f;
    place(IDC_UPDATE_NOTES, MARGIN, y, width, NOTES_HEIGHT);
    y += NOTES_HEIGHT;
    note = m_available.note;
    if (!m_available.canInstall) {
      note = std::wstring(tr(T::UpdCannotInstall)) + (note.empty() ? std::wstring() : L" " + note);
    }
  }
  setText(IDC_UPDATE_NOTE, note);
  showControl(IDC_UPDATE_NOTE, !note.empty());
  if (!note.empty()) {
    y += 10.0f;
    place(IDC_UPDATE_NOTE, MARGIN, y, width, NOTE_HEIGHT);
    y += NOTE_HEIGHT;
  }

  // The options of the checks, where a check was just made.
  bool options = available || m_state == State::UpToDate;
  showControl(IDC_UPDATE_AUTOCHECK, options);
  showControl(IDC_UPDATE_PRERELEASE, options);
  if (options) {
    y += SECTION_GAP - 4.0f;
    place(IDC_UPDATE_AUTOCHECK, MARGIN, y, checkWidth(IDC_UPDATE_AUTOCHECK), CHECK_HEIGHT);
    y += CHECK_HEIGHT + 4.0f;
    place(IDC_UPDATE_PRERELEASE, MARGIN, y, checkWidth(IDC_UPDATE_PRERELEASE), CHECK_HEIGHT);
    y += CHECK_HEIGHT;
  }

  // The buttons of the state: the main one first at the right; "Skip this
  // version" alone at the left.
  std::vector<UINT> buttons;
  UINT leftButton = 0;
  UINT defaultButton = IDCANCEL;
  switch (m_state) {
  case State::Checking:
  case State::UpToDate:
  case State::Updated:
    buttons.push_back(IDCANCEL);
    break;
  case State::Disabled:
    buttons.push_back(IDC_UPDATE_RELEASES);
    buttons.push_back(IDCANCEL);
    break;
  case State::Failed:
  case State::StageFailed:
    buttons.push_back(IDC_UPDATE_RETRY);
    buttons.push_back(IDC_UPDATE_RELEASES);
    buttons.push_back(IDCANCEL);
    defaultButton = IDC_UPDATE_RETRY;
    break;
  case State::Available:
    if (m_available.canInstall) {
      buttons.push_back(IDC_UPDATE_DOWNLOAD);
      defaultButton = IDC_UPDATE_DOWNLOAD;
    } else {
      defaultButton = IDC_UPDATE_RELEASES;
    }
    buttons.push_back(IDC_UPDATE_LATER);
    if (m_available.canInstall && !m_available.releaseUrl.empty()) {
      buttons.push_back(IDC_UPDATE_RELEASES);
    } else if (!m_available.canInstall) {
      buttons.insert(buttons.begin(), IDC_UPDATE_RELEASES);
    }
    leftButton = IDC_UPDATE_SKIP;
    break;
  case State::Downloading:
    buttons.push_back(IDC_UPDATE_CANCEL_DOWNLOAD);
    defaultButton = IDC_UPDATE_CANCEL_DOWNLOAD;
    break;
  case State::Ready:
    // Installing at exit is the default: restarting closes the sessions.
    buttons.push_back(IDC_UPDATE_RESTART);
    buttons.push_back(IDOK);
    leftButton = IDC_UPDATE_CANCEL_STAGED;
    defaultButton = IDOK;
    break;
  }
  for (size_t i = 0; i < sizeof(ALL_BUTTONS) / sizeof(ALL_BUTTONS[0]); i++) {
    showControl(ALL_BUTTONS[i], false);
  }
  // The default button is drawn as the main action, except a lone Close
  // (measured with its semibold font).
  m_primary = defaultButton == IDCANCEL ? 0 : defaultButton;
  y += SECTION_GAP + 4.0f;
  // The row ends at the right margin, in the order of the vector from the
  // left; the left button goes on a row of its own when they do not fit.
  float total = 0.0f;
  for (size_t i = 0; i < buttons.size(); i++) {
    total += buttonWidth(buttons[i]) + (i > 0 ? BUTTON_GAP : 0.0f);
  }
  float leftY = y;
  if (leftButton != 0 && total + BUTTON_GAP * 2.0f + buttonWidth(leftButton) > width) {
    y += BUTTON_HEIGHT + BUTTON_GAP;
  }
  float x = CLIENT_WIDTH - MARGIN - total;
  std::vector<UINT> shown = buttons;
  if (leftButton != 0) {
    shown.push_back(leftButton);
  }
  for (size_t i = 0; i < shown.size(); i++) {
    UINT id = shown[i];
    float buttonX = id == leftButton ? MARGIN : x;
    float w = buttonWidth(id);
    place(id, buttonX, id == leftButton ? leftY : y, w, BUTTON_HEIGHT);
    HWND button = GetDlgItem(window, id);
    EnableWindow(button, TRUE);
    SendMessage(button, BM_SETSTYLE, id == defaultButton ? BS_DEFPUSHBUTTON : BS_PUSHBUTTON, TRUE);
    showControl(id, true);
    if (id != leftButton) {
      x += w + BUTTON_GAP;
    }
  }
  SendMessage(window, DM_SETDEFID, defaultButton, 0);
  y += BUTTON_HEIGHT + MARGIN;

  RECT client = { 0, 0, px(CLIENT_WIDTH), px(y) };
  DWORD style = (DWORD)GetWindowLongPtr(window, GWL_STYLE);
  DWORD exStyle = (DWORD)GetWindowLongPtr(window, GWL_EXSTYLE);
  AdjustWindowRectEx(&client, style, FALSE, exStyle);
  int widthPx = client.right - client.left;
  int heightPx = client.bottom - client.top;
  RECT previous;
  if (GetWindowRect(window, &previous) &&
      (widthPx != previous.right - previous.left || heightPx != previous.bottom - previous.top)) {
    if (m_centered) {
      // Keep the new size centered without activating the dialog or moving it
      // on updates that only change its text and progress.
      setCenteredBounds(widthPx, heightPx);
    } else {
      SetWindowPos(window, 0, 0, 0, widthPx, heightPx, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    }
  }
  m_theme.apply();
  InvalidateRect(window, 0, TRUE);
}

LRESULT UpdateDialog::paintPrimary(const NMCUSTOMDRAW *draw)
{
  // The main action of the state: filled with the brand blue, the label in
  // its text color, darker when hovered or pressed, a ring with the focus.
  if (draw->dwDrawStage != CDDS_PREPAINT) {
    return CDRF_DODEFAULT;
  }
  const ThemeTokens &tokens = currentTheme();
  ThemeColor fill = tokens.accent;
  if ((draw->uItemState & CDIS_SELECTED) != 0) {
    fill = tokens.accentPressed;
  } else if ((draw->uItemState & CDIS_HOT) != 0) {
    fill = tokens.accentHover;
  }
  if ((draw->uItemState & CDIS_DISABLED) != 0) {
    fill = tokens.disabledText;
  }
  HDC dc = draw->hdc;
  RECT rect = draw->rc;
  // The dialog background around the rounded corners.
  HBRUSH background = CreateSolidBrush(RGB((tokens.background >> 16) & 0xFF,
                                           (tokens.background >> 8) & 0xFF, tokens.background & 0xFF));
  FillRect(dc, &rect, background);
  DeleteObject(background);
  COLORREF color = RGB((fill >> 16) & 0xFF, (fill >> 8) & 0xFF, fill & 0xFF);
  HBRUSH brush = CreateSolidBrush(color);
  HPEN pen = CreatePen(PS_SOLID, 1, color);
  HGDIOBJ oldBrush = SelectObject(dc, brush);
  HGDIOBJ oldPen = SelectObject(dc, pen);
  int radius = px(8.0f);
  RoundRect(dc, rect.left, rect.top, rect.right, rect.bottom, radius, radius);
  SelectObject(dc, oldBrush);
  SelectObject(dc, oldPen);
  DeleteObject(brush);
  DeleteObject(pen);
  if ((draw->uItemState & CDIS_FOCUS) != 0 && (draw->uItemState & CDIS_SHOWKEYBOARDCUES) != 0) {
    RECT ring = rect;
    InflateRect(&ring, -px(3.0f), -px(3.0f));
    HPEN focusPen = CreatePen(PS_SOLID, 1, RGB((tokens.accentText >> 16) & 0xFF,
                                               (tokens.accentText >> 8) & 0xFF, tokens.accentText & 0xFF));
    HGDIOBJ old = SelectObject(dc, focusPen);
    HGDIOBJ hollow = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
    RoundRect(dc, ring.left, ring.top, ring.right, ring.bottom, radius - 2, radius - 2);
    SelectObject(dc, hollow);
    SelectObject(dc, old);
    DeleteObject(focusPen);
  }
  wchar_t text[128] = L"";
  GetWindowTextW(draw->hdr.hwndFrom, text, 128);
  HGDIOBJ oldFont = SelectObject(dc, m_boldFont != 0 ? m_boldFont : m_font);
  SetBkMode(dc, TRANSPARENT);
  SetTextColor(dc, RGB((tokens.accentText >> 16) & 0xFF, (tokens.accentText >> 8) & 0xFF,
                       tokens.accentText & 0xFF));
  DrawTextW(dc, text, -1, &rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_HIDEPREFIX);
  SelectObject(dc, oldFont);
  return CDRF_SKIPDEFAULT;
}

void UpdateDialog::openUrl(const std::wstring &url)
{
  if (url.empty()) {
    return;
  }
  ShellExecuteW(m_ctrlThis.getWindow(), L"open", url.c_str(), 0, 0, SW_SHOWNORMAL);
}
