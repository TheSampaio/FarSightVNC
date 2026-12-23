// Copyright (C) 2026 FarSightVNC contributors.
// Licensed under the GNU GPL, version 2 or (at your option) any later version.
//
// The drawn part of the update window (UpdateDialog): an icon tile, the title
// and the message of the state, the installed and the new version side by
// side, the three steps of an update (download, verify, install) and a
// progress bar with its status line. Drawn with ChromeRenderer in the theme
// of the viewer; the buttons, the check boxes and the release notes are the
// native controls of the dialog around it.

#ifndef _UPDATE_HEADER_VIEW_H_
#define _UPDATE_HEADER_VIEW_H_

#include "gui/d2d/ChromeRenderer.h"

#include <string>

class UpdateHeaderView
{
public:
  // The icon tile: the application icon (an update on its way), a refresh
  // arrow (checking), a check mark, an alert or an information sign.
  enum class Icon
  {
    App,
    Checking,
    Success,
    Error,
    Info
  };

  // A step of an update: not reached yet, in progress or done.
  enum class StepState
  {
    Pending,
    Active,
    Done
  };

  struct Model
  {
    Icon icon = Icon::Info;
    std::wstring title;
    std::wstring message;
    // Installed and new version (both empty: no version row).
    std::wstring currentLabel;
    std::wstring currentVersion;
    std::wstring newLabel;
    std::wstring newVersion;
    std::wstring newDetail;  // "2026-12-23 · stable", may be empty.
    // The steps (labels empty: no step row).
    std::wstring stepLabels[3];
    StepState steps[3] = { StepState::Pending, StepState::Pending, StepState::Pending };
    // Progress bar: fraction 0..1, or a moving segment when indeterminate.
    bool progress = false;
    bool indeterminate = false;
    double fraction = 0.0;
    std::wstring progressText;
  };

  explicit UpdateHeaderView(HWND parent);
  ~UpdateHeaderView();

  HWND getHWnd() const { return m_hwnd; }
  void setModel(const Model &model);
  void setDpi(UINT dpi);
  // Height in DIPs of the view at width DIPs for the current model.
  float heightFor(float width);

private:
  UpdateHeaderView(const UpdateHeaderView &);
  UpdateHeaderView &operator=(const UpdateHeaderView &);

  static bool registerClass();
  static LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
  LRESULT onMessage(UINT message, WPARAM wParam, LPARAM lParam);
  void paint();
  void paintIcon(const D2D1_RECT_F &tile);
  float paintVersions(float top, float left, float right);
  float paintSteps(float top, float left, float right);
  void paintProgress(float top, float left, float right);
  // Height of the title and the message column at width (from its top).
  float textHeight(float width);
  void updateTimer();

  HWND m_hwnd;
  ChromeRenderer m_chrome;
  Model m_model;
  // Phase of the moving segment of an indeterminate bar, 0..1.
  float m_phase;
  bool m_timer;
};

#endif
