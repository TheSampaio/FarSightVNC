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

#include "ConnectionOptionsView.h"

#include "ConnectionOptionRows.h"
#include "client-config-lib/ConnectionConfig.h"

ConnectionOptionsView::ConnectionOptionsView(HWND parent, ConnectionOptionsViewListener *listener)
: m_listener(listener),
  m_form(parent, this)
{
  m_form.setEmbedded(true);
  // The controls of the Options dialog, in the order of the Settings page.
  ConnectionOptionRows::addEncoding(&m_form);
  ConnectionOptionRows::addRestrictions(&m_form);
  ConnectionOptionRows::addSession(&m_form);
  ConnectionOptionRows::addMouse(&m_form);
  ConnectionOptionRows::addCursors(&m_form);
  m_form.layout();
  SettingsForm *form = &m_form;
  m_options.bind([form](UINT controlId) { return form->control(controlId); });
}

bool ConnectionOptionsView::contains(HWND hwnd) const
{
  HWND form = m_form.getHWnd();
  return form != 0 && hwnd != 0 && (hwnd == form || IsChild(form, hwnd));
}

void ConnectionOptionsView::load(const ConnectionConfig *config, bool connected)
{
  m_options.load(config, connected);
}

void ConnectionOptionsView::save(ConnectionConfig *config)
{
  m_options.save(config);
}

void ConnectionOptionsView::onFormCommand(UINT controlId, UINT notification, HWND control)
{
  if (m_options.onCommand(controlId, notification) && m_listener != 0) {
    m_listener->onOptionsChanged();
  }
}

void ConnectionOptionsView::onFormHScroll(HWND control)
{
  if (m_options.onHScroll(control) && m_listener != 0) {
    m_listener->onOptionsChanged();
  }
}

bool ConnectionOptionsView::onFormKey(HWND control, WPARAM key)
{
  return m_listener != 0 && m_listener->onOptionsKey(control, key);
}
