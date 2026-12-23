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
#include "UiText.h"
#include "../resource.h"

using fsv::i18n::T;
using fsv::i18n::tr;

namespace ConnectionOptionRows {

void addEncoding(SettingsForm *form)
{
  form->header(tr(T::OptEncoding));
  form->comboBox(IDC_CUSEENC, tr(T::OptPreferredEncoding), 160.0f);
  form->checkBox(IDC_CEIGHTBIT, tr(T::OptEightBit));
  form->checkBox(IDC_CCOMPRLVL, tr(T::OptCompression));
  form->trackBar(IDC_SCOMP, IDC_SFAST, tr(T::OptFast), IDC_SBEST, tr(T::OptBest), IDC_SQUALITY, 1);
  form->checkBox(IDC_CJPEG, tr(T::OptJpeg));
  form->trackBar(IDC_SJPEG, IDC_SPOOR, tr(T::OptPoor), IDC_SBEST2, tr(T::OptBest), IDC_SQUALITY2, 1);
  form->checkBox(IDC_CCOPYRECT, tr(T::OptCopyRect));
}

void addSession(SettingsForm *form)
{
  form->header(tr(T::OptSession));
  form->checkBox(IDC_CSHAREDSES, tr(T::OptShared));
  form->checkBox(IDC_CFULLSCR, tr(T::OptFullScreen));
  form->checkBox(IDC_CDEICONFY, tr(T::OptDeiconify));
}

void addCursors(SettingsForm *form)
{
  form->header(tr(T::OptRemoteCursor));
  form->radio(IDC_RTRACK, tr(T::OptTrackCursor), true);
  form->radio(IDC_RCURSOR, tr(T::OptRemoteDraws), false);
  form->radio(IDC_RNCURSOR, tr(T::OptNoRemoteCursor), false);
  form->header(tr(T::OptLocalCursor));
  form->radio(IDC_RDOT, tr(T::OptNormalDot), true);
  form->radio(IDC_RSMALLDOT, tr(T::OptSmallDot), false);
  form->radio(IDC_RARROW, tr(T::OptArrow), false);
  form->radio(IDC_RNLOCAL, tr(T::OptNoLocalCursor), false);
}

void addRestrictions(SettingsForm *form)
{
  form->header(tr(T::OptRestrictions));
  form->checkBox(IDC_CVIEWONLY, tr(T::OptViewOnly));
  form->checkBox(IDC_CDISCLIP, tr(T::OptNoClipboard));
}

void addMouse(SettingsForm *form)
{
  form->header(tr(T::OptMouse));
  form->checkBox(IDC_CSWAPMOUSE, tr(T::OptSwapMouse));
}

}
