// Copyright (C) 2026 FarSightVNC contributors.
// Licensed under the GNU GPL, version 2 or (at your option) any later version.
//
// The update notification dialog: one modeless window that walks through
// checking, available, downloading and ready (and the failure states). It
// holds no update logic; UpdateController feeds it and receives its requests.
//
// The top of the window is drawn in the theme of the viewer
// (UpdateHeaderView): the title and the message of the state, the installed
// and the new version, the steps download, verify and install, and a
// progress bar with its status. Under it come the release notes (a RichEdit
// that renders the Markdown), the options of the checks and the buttons of
// the state, which are native controls with the themed colors.

#ifndef _UPDATE_DIALOG_H_
#define _UPDATE_DIALOG_H_

#include "gui/BaseDialog.h"

#include "DialogTheme.h"
#include "MarkdownRichEdit.h"

#include "UpdateHeaderView.h"

#include <cstdint>
#include <memory>
#include <string>

class UpdateDialog : public BaseDialog
{
public:
  enum class State {
    Checking,
    UpToDate,
    Failed,      // text = reason
    Disabled,
    Available,   // see AvailableInfo
    Downloading, // text = headline, progress via setProgress()
    Ready,
    StageFailed, // text = reason
    Updated,     // text = "FarSightVNC was updated to vX" (after an install)
  };

  // How present() treats the window.
  enum class Focus {
    Keep,       // update an open window as it is; open a closed one unfocused
    Activate,   // show and bring to the front
    NoActivate, // show without taking the focus (automatic results)
  };

  struct AvailableInfo {
    std::wstring currentVersion;
    std::wstring availableVersion;
    std::wstring releaseDate;   // YYYY-MM-DD or empty
    std::wstring channel;       // e.g. "alpha (pre-release)"
    std::string notesMarkdown;  // UTF-8 Markdown, already capped
    std::wstring releaseUrl;    // empty -> no "View on GitHub" link
    std::wstring note;          // extra line (elevation hint, ...)
    bool canInstall = true;     // false -> "cannot be installed automatically"
  };

  // Requests of the user, implemented by UpdateController.
  class Host
  {
  public:
    virtual ~Host() {}
    virtual void onUpdateDownloadRequested() = 0;
    virtual void onUpdateCancelDownload() = 0;
    virtual void onUpdateCancelStaged() = 0;
    // "Restart and install" in the Ready state.
    virtual void onUpdateRestartRequested() = 0;
    // "Try again" after a failed check (a new check) or a failed download
    // (the download again).
    virtual void onUpdateRetryRequested() = 0;
    virtual void onUpdateSkipRequested() = 0;
    virtual void onUpdateAutoCheckToggled(bool enabled) = 0;
    virtual void onUpdatePrereleaseToggled(bool enabled) = 0;
  };

  explicit UpdateDialog(Host *host);
  virtual ~UpdateDialog();

  void setOptions(bool autoCheck, bool includePrereleases);
  // The window that owns the dialog from the next present() on (a shell
  // window; 0: unowned). An owned dialog always stays above its owner.
  void setOwner(HWND owner);
  void setAvailable(const AvailableInfo &info);
  // Creates the window if needed. text is the message of the states that have one.
  void present(State state, const std::wstring &text, Focus focus);
  void setProgress(std::uint64_t received, std::uint64_t total);
  // Shows the current state again (e.g. to bring a running operation forward).
  void reopen(Focus focus);

  State state() const { return m_state; }
  // Closes the window (no-op if it is not open).
  void close();

protected:
  virtual BOOL onInitDialog();
  virtual BOOL onNotify(UINT controlID, LPARAM data);
  virtual BOOL onCommand(UINT controlID, UINT notificationID);
  virtual BOOL onDestroy();

private:
  void apply();
  // The drawn part for the current state.
  UpdateHeaderView::Model headerModel() const;
  void showControl(UINT id, bool visible);
  // Places a control at a rectangle in DIPs of the client area.
  void place(UINT id, float x, float y, float width, float height);
  void setText(UINT id, const std::wstring &text);
  HWND window() const;
  // DIPs to pixels at the DPI of the window.
  int px(float dips) const;
  float contentWidth() const;
  // Width in DIPs of a button (its text and padding) or a check box.
  float buttonWidth(UINT id) const;
  float checkWidth(UINT id) const;
  // The fonts of the controls at the DPI of the window.
  void updateFonts();
  void deleteFonts();
  // Over the owner shell, or the work area of the monitor.
  void setCenteredBounds(int width, int height);
  void openUrl(const std::wstring &url);
  // NM_CUSTOMDRAW of the main button of the state (m_primary).
  LRESULT paintPrimary(const NMCUSTOMDRAW *draw);
  // Release notes: a RichEdit that renders the Markdown replaces the plain
  // EDIT of the template when msftedit.dll is available.
  void createNotesControl();
  void showNotes();

  Host *m_host;
  State m_state;
  std::wstring m_text;
  AvailableInfo m_available;
  bool m_autoCheck;
  bool m_includePrereleases;
  std::uint64_t m_received;
  std::uint64_t m_total;
  HWND m_owner;
  MarkdownRichEdit m_notesView;
  bool m_richNotes;
  bool m_notesDirty;
  fsv::update::Document m_notes;
  // Colors of the current theme (Light, Dark or Auto) on the dialog.
  DialogTheme m_theme;
  std::unique_ptr<UpdateHeaderView> m_header;
  HFONT m_font;
  HFONT m_headingFont;
  HFONT m_boldFont = 0;
  UINT m_fontDpi = 0;
  // Placed over its owner once after it was created.
  bool m_centered;
  // The button drawn as the main action, 0 for none.
  UINT m_primary = 0;
};

#endif
