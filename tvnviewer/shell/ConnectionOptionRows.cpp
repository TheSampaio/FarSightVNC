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

#include "ConnectionOptionRows.h"

#include "SettingsForm.h"
#include "../resource.h"

namespace ConnectionOptionRows {

void addEncoding(SettingsForm *form)
{
  form->header(L"Encoding");
  form->comboBox(IDC_CUSEENC, L"Preferred encoding", 160.0f);
  form->checkBox(IDC_CEIGHTBIT, L"256 colors (less traffic)");
  form->checkBox(IDC_CCOMPRLVL, L"Custom compression level");
  form->trackBar(IDC_SCOMP, IDC_SFAST, L"Fast", IDC_SBEST, L"Best", IDC_SQUALITY, 1);
  form->checkBox(IDC_CJPEG, L"Allow JPEG, with image quality");
  form->trackBar(IDC_SJPEG, IDC_SPOOR, L"Poor", IDC_SBEST2, L"Best", IDC_SQUALITY2, 1);
  form->checkBox(IDC_CCOPYRECT, L"Allow CopyRect encoding");
}

void addSession(SettingsForm *form)
{
  form->header(L"Session");
  form->checkBox(IDC_CSHAREDSES, L"Request a shared session (other viewers stay connected)");
  form->checkBox(IDC_CFULLSCR, L"Start in full screen");
  form->checkBox(IDC_CDEICONFY, L"Restore the window on a remote bell");
}

void addCursors(SettingsForm *form)
{
  form->header(L"Remote cursor");
  form->radio(IDC_RTRACK, L"Track the remote cursor locally", true);
  form->radio(IDC_RCURSOR, L"Let the remote computer draw the cursor", false);
  form->radio(IDC_RNCURSOR, L"Don't show the remote cursor", false);
  form->header(L"Local cursor shape");
  form->radio(IDC_RDOT, L"Normal dot", true);
  form->radio(IDC_RSMALLDOT, L"Small dot", false);
  form->radio(IDC_RARROW, L"Arrow", false);
  form->radio(IDC_RNLOCAL, L"No local cursor", false);
}

void addRestrictions(SettingsForm *form)
{
  form->header(L"Restrictions");
  form->checkBox(IDC_CVIEWONLY, L"View only (keyboard and mouse are not sent)");
  form->checkBox(IDC_CDISCLIP, L"Disable clipboard transfer");
}

void addMouse(SettingsForm *form)
{
  form->header(L"Mouse");
  form->checkBox(IDC_CSWAPMOUSE, L"Swap the right and middle buttons");
}

}
