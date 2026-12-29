// Copyright (C) 2009,2010,2011,2012 GlavSoft LLC.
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
// Modified for FarSightVNC on 2026-11-22: themed with DialogTheme (new UI, Light/Dark).
// Modified for FarSightVNC on 2026-12-29: texts in the language of the interface, sizes as the file transfer window shows them.
//

#include "FileExistDialog.h"
#include "util/DateTime.h"
#include "resource.h"
#include "FileTransferText.h"
#include "shell/UiText.h"
#include <crtdbg.h>
#include <stdio.h>

FileExistDialog::FileExistDialog()
: m_controlsInitialized(false), 
  m_newFileInfo(NULL),
  m_existingFileInfo(NULL), 
  m_canAppend(true)
{
  setResourceId(ftclient_fileExistDialog);
  resetDialogResultValue();
}

FileExistDialog::~FileExistDialog()
{
}

int FileExistDialog::showModal()
{
  if (m_skipAll) {
    return SKIP_RESULT;
  } else if (m_overwriteAll) {
    return OVERWRITE_RESULT;
  }
  return BaseDialog::showModal();
}

void FileExistDialog::setFilesInfo(FileInfo *existingFileInfo, FileInfo *newFileInfo,
                                   const TCHAR *pathToFileCaption)
{
  m_newFileInfo = newFileInfo;
  m_existingFileInfo = existingFileInfo;

  m_pathToFileCaption.setString(pathToFileCaption);

  _ASSERT(m_newFileInfo != NULL);
  _ASSERT(m_existingFileInfo != NULL);

  m_canAppend = (m_existingFileInfo->getSize() < m_newFileInfo->getSize());

  if (m_controlsInitialized) {
    updateGui(newFileInfo, &m_newSizeLabel, &m_newModTimeLabel);
    m_fileNameLabel.setText(pathToFileCaption);
    m_appendButton.setEnabled(m_canAppend);
  }
}

void FileExistDialog::resetDialogResultValue()
{
  m_overwriteAll = false;
  m_skipAll = false;
}

BOOL FileExistDialog::onInitDialog()
{
  initControls();
  localizeTexts();
  m_theme.attach(m_ctrlThis.getWindow());

  _ASSERT(m_newFileInfo != NULL);
  _ASSERT(m_existingFileInfo != NULL);

  updateGui(m_newFileInfo, &m_newSizeLabel, &m_newModTimeLabel);
  updateGui(m_existingFileInfo, &m_existingSizeLabel, &m_existingModTimeLabel);

  m_appendButton.setEnabled(m_canAppend);

  m_fileNameLabel.setText(m_pathToFileCaption.getString());

  //
  // Skip is the default, not Overwrite: this dialog can appear for a file the
  // operator never meant to touch, and pressing Enter on it must not be what
  // destroys a local file. Every button of the dialog stays; only which one
  // answers Enter changes, so the resource keeps Overwrite as its
  // DEFPUSHBUTTON and it is moved here, where the dialog is set up.
  //

  HWND hwnd = m_ctrlThis.getWindow();
  HWND overwriteButton = GetDlgItem(hwnd, IDC_OVERWRITE_BUTTON);
  HWND skipButton = GetDlgItem(hwnd, IDC_SKIP_BUTTON);

  if (skipButton == NULL) {
    return TRUE;
  }

  if (overwriteButton != NULL) {
    SendMessage(overwriteButton, BM_SETSTYLE, BS_PUSHBUTTON, TRUE);
  }

  SendMessage(skipButton, BM_SETSTYLE, BS_DEFPUSHBUTTON, TRUE);
  SendMessage(hwnd, DM_SETDEFID, IDC_SKIP_BUTTON, 0);
  SetFocus(skipButton);

  //
  // FALSE, because the keyboard focus was set here: returning TRUE would let
  // the dialog manager move it back to the first control, which is Overwrite.
  //
  return FALSE;
}

BOOL FileExistDialog::onNotify(UINT controlID, LPARAM data)
{
  return TRUE;
}

BOOL FileExistDialog::onCommand(UINT controlID, UINT notificationID)
{
  switch (controlID) {
  case IDC_OVERWRITE_BUTTON:
    onOverwriteButtonClick();
    break;
  case IDC_OVERWRITE_ALL_BUTTON:
    onOverwriteAllButtonClick();
    break;
  case IDC_SKIP_BUTTON:
    onSkipButtonClick();
    break;
  case IDC_SKIP_ALL_BUTTON:
    onSkipAllButtonClick();
    break;
  case IDC_APPEND_BUTTON:
    onAppendButtonClick();
    break;
  case IDC_CANCEL_BUTTON:
    onCancelButtonClick();
    break;
  }
  return TRUE;
}

BOOL FileExistDialog::onDestroy()
{
  return TRUE;
}

void FileExistDialog::onOverwriteButtonClick()
{
  kill(OVERWRITE_RESULT);
}

void FileExistDialog::onOverwriteAllButtonClick()
{
  kill(OVERWRITE_RESULT);
  m_overwriteAll = true;
}

void FileExistDialog::onSkipButtonClick()
{
  kill(SKIP_RESULT);
}

void FileExistDialog::onSkipAllButtonClick()
{
  kill(SKIP_RESULT);
  m_skipAll = true;
}

void FileExistDialog::onAppendButtonClick()
{
  kill(APPEND_RESULT);
}

//
// FIXME: Really it cannot break operation execution for now
//

void FileExistDialog::onCancelButtonClick()
{
  kill(CANCEL_RESULT);
}

void FileExistDialog::localizeTexts()
{
  using fsv::i18n::T;
  using fsv::i18n::tr;
  HWND hwnd = m_ctrlThis.getWindow();
  SetWindowTextW(hwnd, tr(T::FtExistTitle));
  SetDlgItemTextW(hwnd, IDC_FE_HEADING, tr(T::FtExistHeading));
  SetDlgItemTextW(hwnd, IDC_FE_NEW, tr(T::FtExistNew));
  SetDlgItemTextW(hwnd, IDC_FE_EXISTING, tr(T::FtExistExisting));
  SetDlgItemTextW(hwnd, IDC_OVERWRITE_BUTTON, tr(T::FtExistOverwrite));
  SetDlgItemTextW(hwnd, IDC_OVERWRITE_ALL_BUTTON, tr(T::FtExistOverwriteAll));
  SetDlgItemTextW(hwnd, IDC_SKIP_BUTTON, tr(T::FtExistSkip));
  SetDlgItemTextW(hwnd, IDC_SKIP_ALL_BUTTON, tr(T::FtExistSkipAll));
  SetDlgItemTextW(hwnd, IDC_APPEND_BUTTON, tr(T::FtExistAppend));
  SetDlgItemTextW(hwnd, IDC_CANCEL_BUTTON, tr(T::FtExistStop));
}

void FileExistDialog::updateGui(FileInfo *fileInfo, Control *sizeLabel, Control *modTimeLabel)
{
  bool comma = fsv::i18n::language() == fsv::i18n::Language::Portuguese;
  std::wstring size = fsv::ft::formatSize(fileInfo->getSize(), comma);
  TCHAR buffer[255];
  _stprintf_s(&buffer[0], 255, _T("%s (%llu bytes)"), size.c_str(), fileInfo->getSize());
  sizeLabel->setText(&buffer[0]);

  DateTime dateTime(fileInfo->lastModified());

  StringStorage formatTimeString;
  dateTime.toString(&formatTimeString);

  modTimeLabel->setText(formatTimeString.getString());
}

void FileExistDialog::initControls()
{
  HWND hwnd = m_ctrlThis.getWindow();

  m_fileNameLabel.setWindow(GetDlgItem(hwnd, IDC_FILENAME_LABEL));
  m_newSizeLabel.setWindow(GetDlgItem(hwnd, IDC_SIZE1_LABEL));
  m_newModTimeLabel.setWindow(GetDlgItem(hwnd, IDC_DATE1_LABEL));
  m_existingSizeLabel.setWindow(GetDlgItem(hwnd, IDC_SIZE2_LABEL));
  m_existingModTimeLabel.setWindow(GetDlgItem(hwnd, IDC_DATE2_LABEL));

  m_appendButton.setWindow(GetDlgItem(hwnd, IDC_APPEND_BUTTON));

  m_controlsInitialized = true;
}
