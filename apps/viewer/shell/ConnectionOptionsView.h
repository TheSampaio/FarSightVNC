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

#ifndef _CONNECTION_OPTIONS_VIEW_H_
#define _CONNECTION_OPTIONS_VIEW_H_

#include "SettingsForm.h"
#include "../ConnectionOptionsForm.h"

class ConnectionConfig;

// What the user does in a ConnectionOptionsView.
class ConnectionOptionsViewListener
{
public:
  virtual ~ConnectionOptionsViewListener() {}
  // A value of the form changed (a check box, a radio button, the encoding,
  // a track bar).
  virtual void onOptionsChanged() = 0;
  // Tab, Enter or Esc in a control of the form. Returns true when handled.
  virtual bool onOptionsKey(HWND control, WPARAM key) = 0;
};

// The connection options of the Options dialog (ConnectionOptionsForm) as an
// embedded SettingsForm with the rows of the Settings page
// (ConnectionOptionRows), for a panel inside another window: the inline
// options of the Home page and the options drawer of a session. It only
// shows and edits a ConnectionConfig; the owner decides when the values
// apply. The owner places the window and moves the keyboard focus between
// its own parts and the tab stops of the form.
class ConnectionOptionsView : private SettingsFormListener
{
public:
  // Creates the form, visible, as a child of parent.
  ConnectionOptionsView(HWND parent, ConnectionOptionsViewListener *listener);

  HWND getHWnd() const { return m_form.getHWnd(); }
  void setDpi(UINT dpi) { m_form.setDpi(dpi); }
  // Height of all the rows in DIPs.
  float contentHeight() const { return m_form.contentHeight(); }
  // See SettingsForm::nextTabStop().
  HWND nextTabStop(HWND from, bool backward) const { return m_form.nextTabStop(from, backward); }
  // hwnd is the form or one of its controls.
  bool contains(HWND hwnd) const;

  // Shows the options of config; connected: the session already runs (the
  // shared flag cannot change).
  void load(const ConnectionConfig *config, bool connected);
  // Writes the options shown into config.
  void save(ConnectionConfig *config);

private:
  ConnectionOptionsView(const ConnectionOptionsView &);
  ConnectionOptionsView &operator=(const ConnectionOptionsView &);

  // SettingsFormListener.
  virtual void onFormCommand(UINT controlId, UINT notification, HWND control);
  virtual void onFormHScroll(HWND control);
  virtual bool onFormKey(HWND control, WPARAM key);

  ConnectionOptionsViewListener *m_listener;
  SettingsForm m_form;
  ConnectionOptionsForm m_options;
};

#endif
