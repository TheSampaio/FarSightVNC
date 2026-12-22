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
// Modified for FarSightVNC on 2026-11-03: FarSightVNC message box caption.
// Modified for FarSightVNC on 2026-11-22: themed with DialogTheme (new UI, Light/Dark).
//

#include "FileTransferMainDialog.h"

#include "util/CommonHeader.h"
#include "util/winhdr.h"
#include "NewFolderDialog.h"
#include "FileRenameDialog.h"

#include "file-lib/File.h"

#include "resource.h"
#include "gui/DpiUtils.h"
#include "gui/d2d/Theme.h"
#include "win-system/WindowsApplication.h"

#include <algorithm>
#include <stdio.h>

namespace {

const int kMinWidth = 456;
const int kMinHeight = 254;

COLORREF colorRef(ThemeColor color)
{
  return RGB((color >> 16) & 0xff, (color >> 8) & 0xff, color & 0xff);
}

}

FileTransferMainDialog::FileTransferMainDialog(FileTransferCore *core, HWND owner,
                                               const TCHAR *sessionName)
: FileTransferInterface(core),
  m_isClosing(false),
  m_layoutReady(false)
{
  setResourceId(ftclient_mainDialog);
  m_owner.setWindow(owner);
  setParent(&m_owner);
  m_title.setString(_T("File Transfer"));
  if (sessionName[0] != 0) {
    m_title.format(_T("File Transfer | %s"), sessionName);
  }

  m_lastSentFileListPath.setString(_T(""));
  m_lastReceivedFileListPath.setString(_T(""));

  m_fakeMoveUpFolder = new FileInfo(0, 0, FileInfo::DIRECTORY, _T(".."));
}

FileTransferMainDialog::~FileTransferMainDialog()
{
  if (isCreated()) {
    kill(IDCANCEL);
  }
  delete m_fakeMoveUpFolder;
}

void FileTransferMainDialog::setProgress(double progress)
{
  int position = static_cast<int>((std::max)(0.0, (std::min)(progress, 1.0)) * 1000);
  SendMessage(m_ctrlThis.getWindow(), WM_TRANSFER_PROGRESS, position, 0);
}

int FileTransferMainDialog::onFtTargetFileExists(FileInfo *sourceFileInfo,
                                                 FileInfo *targetFileInfo,
                                                 const TCHAR *pathToTargetFile)
{
  m_fileExistDialog.setFilesInfo(targetFileInfo,
                                 sourceFileInfo,
                                 pathToTargetFile);

  int reasonOfDialog = m_fileExistDialog.showModal();
  switch (reasonOfDialog) {
  case FileExistDialog::SKIP_RESULT:
    return CopyFileEventListener::TFE_SKIP;
  case FileExistDialog::APPEND_RESULT:
    return CopyFileEventListener::TFE_APPEND;
  case FileExistDialog::CANCEL_RESULT:
    onCancelOperationButtonClick();
    return CopyFileEventListener::TFE_CANCEL;
  } // switch

  return CopyFileEventListener::TFE_OVERWRITE;
}

BOOL FileTransferMainDialog::onInitDialog()
{
  HWND dialog = m_ctrlThis.getWindow();
  SetWindowText(dialog, m_title.getString());
  HICON icon = LoadIcon(GetModuleHandle(0), MAKEINTRESOURCE(IDI_APPICON));
  SendMessage(dialog, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(icon));
  initControls();
  m_theme.setHeading(IDC_FT_HEADING);
  m_theme.setMuted(IDC_FT_STATUS);
  m_theme.setOnDpiChanged([this]() { layout(); });
  m_theme.attach(dialog);
  m_layoutReady = true;
  layout();
  WindowsApplication::addModelessDialog(dialog);

  SendMessage(GetDlgItem(dialog, IDC_LOCAL_CURRENT_FOLDER_EDIT), EM_SETCUEBANNER,
              TRUE, reinterpret_cast<LPARAM>(L"This PC"));
  SendMessage(GetDlgItem(dialog, IDC_REMOTE_CURRENT_FOLDER_EDIT), EM_SETCUEBANNER,
              TRUE, reinterpret_cast<LPARAM>(L"Remote folders"));
  insertMessageIntoComboBox(_T("Choose a folder on each computer."));
  tryListLocalFolder(_T(""));
  tryListRemoteFolder(_T("/"));

  return TRUE;
}

BOOL FileTransferMainDialog::onNotify(UINT controlID, LPARAM data)
{
  bool local = controlID == IDC_LOCAL_FILE_LIST;
  if (!local && controlID != IDC_REMOTE_FILE_LIST) {
    return FALSE;
  }
  FileInfoListView &list = local ? m_localFileListView : m_remoteFileListView;
  const NMHDR *notification = reinterpret_cast<const NMHDR *>(data);
  switch (notification->code) {
  case NM_DBLCLK:
    if (local) {
      onLocalListViewDoubleClick();
    } else {
      onRemoteListViewDoubleClick();
    }
    break;
  case LVN_KEYDOWN: {
    UINT key = reinterpret_cast<const NMLVKEYDOWN *>(data)->wVKey;
    if (local) {
      onLocalListViewKeyDown(key);
    } else {
      onRemoteListViewKeyDown(key);
    }
    break;
  }
  case LVN_COLUMNCLICK:
    list.sort(reinterpret_cast<const NMLISTVIEW *>(data)->iSubItem);
    break;
  case LVN_ITEMCHANGED: {
    const NMLISTVIEW *item = reinterpret_cast<const NMLISTVIEW *>(data);
    if ((item->uOldState ^ item->uNewState) & LVIS_SELECTED) {
      updateFolderActions();
    }
    break;
  }
  }
  return FALSE;
}

BOOL FileTransferMainDialog::onCommand(UINT controlID, UINT notificationID)
{
  switch (controlID) {
  case IDCANCEL:
    onCancelButtonClick();
    break;
  case IDC_CANCEL_BUTTON:
    onCancelOperationButtonClick();
    break;
  case IDC_FT_UP_LOCAL:
    moveUpLocalFolder();
    break;
  case IDC_FT_UP_REMOTE:
    moveUpRemoteFolder();
    break;
  case IDC_RENAME_REMOTE_BUTTON:
    onRenameRemoteButtonClick();
    break;
  case IDC_MKDIR_REMOTE_BUTTON:
    onMkDirRemoteButtonClick();
    break;
  case IDC_REMOVE_REMOTE_BUTTON:
    onRemoveRemoteButtonClick();
    break;
  case IDC_REFRESH_REMOTE_BUTTON:
    onRefreshRemoteButtonClick();
    break;
  case IDC_RENAME_LOCAL_BUTTON:
    onRenameLocalButtonClick();
    break;
  case IDC_MKDIR_LOCAL_BUTTON:
    onMkDirLocalButtonClick();
    break;
  case IDC_REMOVE_LOCAL_BUTTON:
    onRemoveLocalButtonClick();
    break;
  case IDC_REFRESH_LOCAL_BUTTON:
    onRefreshLocalButtonClick();
    break;
  case IDC_UPLOAD_BUTTON:
    if (m_uploadButton.isEnabled()) {
      onUploadButtonClick();
    }
    break;
  case IDC_DOWNLOAD_BUTTON:
    if (m_downloadButton.isEnabled()) {
      onDownloadButtonClick();
    }
    break;
  }
  return TRUE;
}

BOOL FileTransferMainDialog::onDestroy()
{
  m_layoutReady = false;
  WindowsApplication::removeModelessDialog(m_ctrlThis.getWindow());
  return TRUE;
}

BOOL FileTransferMainDialog::onDrawItem(WPARAM controlID, LPDRAWITEMSTRUCT item)
{
  if (controlID != IDC_UPLOAD_BUTTON && controlID != IDC_DOWNLOAD_BUTTON) {
    return FALSE;
  }

  const ThemeTokens &theme = currentTheme();
  bool enabled = (item->itemState & ODS_DISABLED) == 0;
  bool pressed = (item->itemState & ODS_SELECTED) != 0;
  ThemeColor fill = !enabled ? theme.surface : pressed ? theme.accentPressed : theme.accent;
  RECT rect = item->rcItem;
  HDC dc = item->hDC;
  HBRUSH background = CreateSolidBrush(colorRef(theme.background));
  FillRect(dc, &rect, background);
  DeleteObject(background);

  HBRUSH brush = CreateSolidBrush(colorRef(fill));
  int saved = SaveDC(dc);
  SelectObject(dc, brush);
  SelectObject(dc, GetStockObject(NULL_PEN));
  HFONT font = reinterpret_cast<HFONT>(SendMessage(item->hwndItem, WM_GETFONT, 0, 0));
  if (font != 0) {
    SelectObject(dc, font);
  }
  int diameter = DpiUtils::scale(static_cast<int>(2 * theme.cornerRadius),
                                DpiUtils::getDpiForWindow(item->hwndItem));
  RoundRect(dc, rect.left, rect.top, rect.right, rect.bottom, diameter, diameter);
  SetBkMode(dc, TRANSPARENT);
  SetTextColor(dc, colorRef(enabled ? theme.accentText : theme.disabledText));
  TCHAR label[64] = {};
  GetWindowText(item->hwndItem, label, _countof(label));
  UINT flags = DT_CENTER | DT_VCENTER | DT_SINGLELINE;
  if (item->itemState & ODS_NOACCEL) {
    flags |= DT_HIDEPREFIX;
  }
  DrawText(dc, label, -1, &rect, flags);
  if ((item->itemState & (ODS_FOCUS | ODS_NOFOCUSRECT)) == ODS_FOCUS) {
    InflateRect(&rect, -3, -3);
    DrawFocusRect(dc, &rect);
  }
  RestoreDC(dc, saved);
  DeleteObject(brush);
  return TRUE;
}

void FileTransferMainDialog::onMessageReceived(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
  switch (uMsg) {
  case WM_NCDESTROY:
    m_ctrlThis.setWindow(0);
    break;
  case WM_SIZE:
    if (wParam != SIZE_MINIMIZED && m_layoutReady) {
      layout();
    }
    break;
  case WM_GETMINMAXINFO: {
    HWND dialog = m_ctrlThis.getWindow();
    RECT rect = { 0, 0, kMinWidth, kMinHeight };
    MapDialogRect(dialog, &rect);
    DpiUtils::adjustWindowRect(&rect, GetWindowLong(dialog, GWL_STYLE),
                               GetWindowLong(dialog, GWL_EXSTYLE), DpiUtils::getDpiForWindow(dialog));
    MINMAXINFO *limits = reinterpret_cast<MINMAXINFO *>(lParam);
    limits->ptMinTrackSize.x = rect.right - rect.left;
    limits->ptMinTrackSize.y = rect.bottom - rect.top;
    break;
  }
  case WM_TRANSFER_PROGRESS:
    if (m_cancelButton.isEnabled()) {
      int position = static_cast<int>(wParam);
      m_copyProgressBar.setPos(static_cast<WORD>(position));
      StringStorage status;
      status.format(_T("%d%% transferred"), position / 10);
      setStatus(status.getString());
    }
    break;
  case WM_OPERATION_FINISHED:
    m_ftCore->onOperationFinished();
    if (m_isClosing) {
      kill(IDCANCEL);
      return;
    }
    m_copyProgressBar.setPos(0);
    m_ftCore->onUpdateState(static_cast<int>(wParam), static_cast<int>(lParam));
    if (m_ftCore->isNothingState()) {
      enableControls(true);
      setStatus(_T("Ready"));
    }
    break;
  }
}

bool FileTransferMainDialog::tryClose()
{
  if (m_isClosing) {
    return true;
  }
  if (m_ftCore->isNothingState()) {
    // No operation is executing - close dialog
    kill(IDCANCEL);
    return true;
  }
  if (MessageBox(m_ctrlThis.getWindow(),
                 _T("Do you want to close file transfers and terminate current operation?"),
                 _T("FarSightVNC File Transfers"),
                 MB_YESNO | MB_ICONQUESTION) == IDYES) {
    // Set flag
    m_isClosing = true;
    onCancelOperationButtonClick();
    return true;
  } // if result is not "yes"
  return false;
}

void FileTransferMainDialog::onCancelButtonClick()
{
  tryClose();
}

void FileTransferMainDialog::onCancelOperationButtonClick()
{
  if (!m_ftCore->isNothingState()) {
    setStatus(_T("Cancelling..."));
    insertMessageIntoComboBox(_T("Cancellation requested."));
    EnableWindow(m_cancelButton.getWindow(), FALSE);
    m_ftCore->terminateCurrentOperation();
  }
}

void FileTransferMainDialog::onRenameRemoteButtonClick()
{
  FileInfo *fileInfo = m_remoteFileListView.getSelectedFileInfo();

  if (fileInfo == NULL) {
    MessageBox(m_ctrlThis.getWindow(),
               _T("No file selected."),
               _T("Rename File"), MB_OK | MB_ICONWARNING);
    return ;
  }

  FileRenameDialog renameDialog(&m_ctrlThis);
  renameDialog.setFileName(fileInfo->getFileName());

  if (renameDialog.showModal() == IDOK) {
    StringStorage remoteFolder;
    getPathToCurrentRemoteFolder(&remoteFolder);

    StringStorage oldName(fileInfo->getFileName());

    StringStorage newName;
    renameDialog.getFileName(&newName);

    m_ftCore->remoteFileRenameOperation(FileInfo(0, 0, FileInfo::DIRECTORY, oldName.getString()),
                                        FileInfo(0, 0, FileInfo::DIRECTORY, newName.getString()),
                                        remoteFolder.getString());
  }
}

void FileTransferMainDialog::onMkDirRemoteButtonClick()
{
  NewFolderDialog folderDialog(&m_ctrlThis);
  if (folderDialog.showModal() == IDOK) {
    StringStorage remoteFolder;
    m_remoteCurFolderTextBox.getText(&remoteFolder);

    StringStorage fileName;
    folderDialog.getFileName(&fileName);


    m_ftCore->remoteFolderCreateOperation(FileInfo(0, 0,
                                                   FileInfo::DIRECTORY,
                                                   fileName.getString()),
                                          remoteFolder.getString());
  }
}

void FileTransferMainDialog::onRemoveRemoteButtonClick()
{
  unsigned int siCount = m_remoteFileListView.getSelectedItemsCount();

  if (siCount == 0) {
    MessageBox(m_ctrlThis.getWindow(),
               _T("No files selected."),
               _T("Delete Files"), MB_OK | MB_ICONWARNING);
    return ;
  }

  int *indexes = new int[siCount];
  FileInfo *filesInfo = new FileInfo[siCount];

  m_remoteFileListView.getSelectedItemsIndexes(indexes);
  for (unsigned int i = 0; i < siCount; i++) {
    FileInfo *fileInfo = reinterpret_cast<FileInfo *>(m_remoteFileListView.getItemData(indexes[i]));
    filesInfo[i] = *fileInfo;
  }

  if (MessageBox(m_ctrlThis.getWindow(),
                 _T("Do you wish to delete the selected files?"),
                 _T("Delete Files"),
                 MB_YESNO | MB_ICONQUESTION) != IDYES) {
    delete[] indexes;
    delete[] filesInfo;
    return ;
  }

  StringStorage remoteFolder;
  m_remoteCurFolderTextBox.getText(&remoteFolder);

  m_ftCore->remoteFilesDeleteOperation(filesInfo, siCount,
                                       remoteFolder.getString());
  delete[] indexes;
  delete[] filesInfo;
}

void FileTransferMainDialog::onRefreshRemoteButtonClick()
{
  refreshRemoteFileList();
}

void FileTransferMainDialog::onRenameLocalButtonClick()
{
  FileInfo *fileInfo = m_localFileListView.getSelectedFileInfo();

  if (fileInfo == NULL) {
    MessageBox(m_ctrlThis.getWindow(),
               _T("No file selected."),
               _T("Rename File"), MB_OK | MB_ICONWARNING);
    return ;
  }

  FileRenameDialog renameDialog(&m_ctrlThis);
  renameDialog.setFileName(fileInfo->getFileName());

  if (renameDialog.showModal() == IDOK) {
    StringStorage localFolder;
    getPathToCurrentLocalFolder(&localFolder);

    StringStorage oldName;
    StringStorage newName;

    oldName.setString(fileInfo->getFileName());
    renameDialog.getFileName(&newName);

    StringStorage pathToOldFile(localFolder.getString());
    StringStorage pathToNewFile(localFolder.getString());

    if (!localFolder.endsWith('\\')) {
      pathToOldFile.appendString(_T("\\"));
      pathToNewFile.appendString(_T("\\"));
    }

    pathToOldFile.appendString(oldName.getString());
    pathToNewFile.appendString(newName.getString());

    //
    // Logging
    //

    StringStorage message;

    message.format(_T("Renaming local file '%s' to '%s'"),
                   pathToOldFile.getString(), pathToNewFile.getString());

    insertMessageIntoComboBox(message.getString());

     // Rename local file
    File oldFile(pathToOldFile.getString());

    if (!oldFile.renameTo(pathToNewFile.getString())) {
      message.format(_T("Error: failed to rename local '%s' file"),
                     pathToOldFile.getString());

      insertMessageIntoComboBox(message.getString());
    }

    refreshLocalFileList();
  } // if dialog result is ok
} // void

void FileTransferMainDialog::onMkDirLocalButtonClick()
{
  StringStorage pathToFile;

  getPathToCurrentLocalFolder(&pathToFile);

  // Not allow user to create folders in our "fake" root folder
  if (pathToFile.isEmpty()) {
    MessageBox(m_ctrlThis.getWindow(),
               _T("It's not allowed to create new folder here."),
               _T("New Folder"), MB_OK | MB_ICONWARNING);
  }

  NewFolderDialog folderDialog(&m_ctrlThis);

  if (folderDialog.showModal() == IDOK) {
    StringStorage fileName;
    folderDialog.getFileName(&fileName);

    if (!pathToFile.endsWith(_T('\\'))) {
      pathToFile.appendString(_T("\\"));
    }
    pathToFile.appendString(fileName.getString());

    // Logging
    StringStorage message;

    message.format(_T("Creating local folder '%s'"), pathToFile.getString());

    insertMessageIntoComboBox(message.getString());

    // File system object
    File file(pathToFile.getString());

    // Failed to create local folder
    if (pathToFile.isEmpty() || !file.mkdir()) {
      message.format(_T("Error: failed to create local folder '%s'"),
                     pathToFile.getString());

      insertMessageIntoComboBox(message.getString());
    }

    refreshLocalFileList();
  } // if dialog result is ok
} // void

void FileTransferMainDialog::onRemoveLocalButtonClick()
{
  unsigned int siCount = m_localFileListView.getSelectedItemsCount();

  if (siCount == 0) {
    MessageBox(m_ctrlThis.getWindow(),
               _T("No files selected."),
               _T("Delete Files"), MB_OK | MB_ICONWARNING);
    return ;
  }

  int *indexes = new int[siCount];
  FileInfo *filesInfo = new FileInfo[siCount];

  m_localFileListView.getSelectedItemsIndexes(indexes);
  for (unsigned int i = 0; i < siCount; i++) {
    FileInfo *fileInfo = reinterpret_cast<FileInfo *>(m_localFileListView.getItemData(indexes[i]));
    filesInfo[i] = *fileInfo;
  }

  if (MessageBox(m_ctrlThis.getWindow(),
                 _T("Do you wish to delete the selected files?"),
                 _T("Delete Files"),
                 MB_YESNO | MB_ICONQUESTION) != IDYES) {
    delete[] indexes;
    delete[] filesInfo;
    return ;
  }

  StringStorage localFolder;
  getPathToCurrentLocalFolder(&localFolder);

  m_ftCore->localFilesDeleteOperation(filesInfo, siCount,
                                      localFolder.getString());

  delete[] indexes;
  delete[] filesInfo;
}

void FileTransferMainDialog::onRefreshLocalButtonClick()
{
  refreshLocalFileList();
}

void FileTransferMainDialog::onUploadButtonClick()
{
  unsigned int siCount = m_localFileListView.getSelectedItemsCount();

  if (siCount == 0) {
    MessageBox(m_ctrlThis.getWindow(),
               _T("No files selected."),
               _T("Send to remote"), MB_OK | MB_ICONWARNING);
    return ;
  }

  int *indexes = new int[siCount];
  FileInfo *filesInfo = new FileInfo[siCount];

  m_localFileListView.getSelectedItemsIndexes(indexes);
  for (unsigned int i = 0; i < siCount; i++) {
    FileInfo *fileInfo = reinterpret_cast<FileInfo *>(m_localFileListView.getItemData(indexes[i]));
    filesInfo[i] = *fileInfo;
  }

  if (MessageBox(m_ctrlThis.getWindow(),
                 _T("Send the selected items to the current folder on the remote PC?"),
                 _T("Send to remote"),
                 MB_YESNO | MB_ICONQUESTION) != IDYES) {
    delete[] indexes;
    delete[] filesInfo;
    return ;
  }

  StringStorage localFolder;
  getPathToCurrentLocalFolder(&localFolder);

  StringStorage remoteFolder;
  getPathToCurrentRemoteFolder(&remoteFolder);


  m_fileExistDialog.resetDialogResultValue();

  m_ftCore->uploadOperation(filesInfo, siCount,
                            localFolder.getString(),
                            remoteFolder.getString());
  delete[] indexes;
  delete[] filesInfo;
}

void FileTransferMainDialog::onDownloadButtonClick()
{
  unsigned int siCount = m_remoteFileListView.getSelectedItemsCount();

  if (siCount == 0) {
    MessageBox(m_ctrlThis.getWindow(),
               _T("No files selected."),
               _T("Receive on this PC"), MB_OK | MB_ICONWARNING);
    return ;
  }

  int *indexes = new int[siCount];
  FileInfo *filesInfo = new FileInfo[siCount];

  m_remoteFileListView.getSelectedItemsIndexes(indexes);
  for (unsigned int i = 0; i < siCount; i++) {
    FileInfo *fileInfo = reinterpret_cast<FileInfo *>(m_remoteFileListView.getItemData(indexes[i]));
    filesInfo[i] = *fileInfo;
  }

  if (MessageBox(m_ctrlThis.getWindow(),
                 _T("Receive the selected items into the current folder on this PC?"),
                 _T("Receive on this PC"),
                 MB_YESNO | MB_ICONQUESTION) != IDYES) {
    delete[] indexes;
    delete[] filesInfo;
    return ;
  }

  StringStorage remoteFolder;
  getPathToCurrentRemoteFolder(&remoteFolder);

  StringStorage localFolder;
  getPathToCurrentLocalFolder(&localFolder);

  m_fileExistDialog.resetDialogResultValue();

  m_ftCore->downloadOperation(filesInfo, siCount,
                              localFolder.getString(),
                              remoteFolder.getString());

  delete[] indexes;
  delete[] filesInfo;
}

void FileTransferMainDialog::moveUpLocalFolder()
{
  StringStorage pathToFile;
  getPathToParentLocalFolder(&pathToFile);
  tryListLocalFolder(pathToFile.getString());
}

void FileTransferMainDialog::moveUpRemoteFolder()
{
  StringStorage parent;
  getPathToParentRemoteFolder(&parent);
  tryListRemoteFolder(parent.getString());
}

void FileTransferMainDialog::onRemoteListViewDoubleClick()
{
  FileInfo *selFileInfo = m_remoteFileListView.getSelectedFileInfo();
  if (selFileInfo == 0)
    return;

  if (!selFileInfo->isDirectory())
    return;

  int si = m_remoteFileListView.getSelectedIndex();

  // Fake ".." folder - move one folder up
  if ((si == 0) && (selFileInfo != 0) && (_tcscmp(selFileInfo->getFileName(), _T(".."))) == 0) {
    moveUpRemoteFolder();
    return ;
  }
  if (si == -1) {
    return ;
  }
  StringStorage pathToFile;
  getPathToSelectedRemoteFile(&pathToFile);
  tryListRemoteFolder(pathToFile.getString());
}

void FileTransferMainDialog::onLocalListViewDoubleClick()
{
  // FIXME: removed duplicate code (see onRemoteListViewDoubleClick)
  FileInfo *selFileInfo = m_localFileListView.getSelectedFileInfo();

  if (selFileInfo == 0)
    return;

  if (!selFileInfo->isDirectory())
    return;

  int si = m_localFileListView.getSelectedIndex();

  // Fake ".." folder - move one folder up
  if ((si == 0) && (selFileInfo != 0) && (_tcscmp(selFileInfo->getFileName(), _T(".."))) == 0) {
    moveUpLocalFolder();
    return ;
  }
  if (si == -1) {
    return ;
  }

  StringStorage pathToFile;
  getPathToSelectedLocalFile(&pathToFile);
  tryListLocalFolder(pathToFile.getString());
}

void FileTransferMainDialog::onRemoteListViewKeyDown(UINT key)
{
  switch (key) {
  case VK_RETURN:
    onRemoteListViewDoubleClick();
    break;
  case VK_DELETE:
    if (m_removeRemoteButton.isEnabled()) {
      onRemoveRemoteButtonClick();
    }
    break;
  case VK_BACK:
    if (IsWindowEnabled(GetDlgItem(m_ctrlThis.getWindow(), IDC_FT_UP_REMOTE))) {
      moveUpRemoteFolder();
    }
    break;
  }
}

void FileTransferMainDialog::onLocalListViewKeyDown(UINT key)
{
  // FIXME: removed duplicate code (see onRemoteListViewKeyDown)
  switch (key) {
  case VK_RETURN:
    onLocalListViewDoubleClick();
    break;
  case VK_DELETE:
    if (m_removeLocalButton.isEnabled()) {
      onRemoveLocalButtonClick();
    }
    break;
  case VK_BACK:
    if (IsWindowEnabled(GetDlgItem(m_ctrlThis.getWindow(), IDC_FT_UP_LOCAL))) {
      moveUpLocalFolder();
    }
    break;
  }
}

bool FileTransferMainDialog::hasFileSelection(FileInfoListView &list)
{
  // The parent-folder row is navigation, never a file operation target.
  return list.getSelectedItemsCount() != 0 &&
         !(list.getItemData(0) == reinterpret_cast<LPARAM>(m_fakeMoveUpFolder) &&
           (ListView_GetItemState(list.getWindow(), 0, LVIS_SELECTED) & LVIS_SELECTED));
}

void FileTransferMainDialog::updateFolderActions()
{
  if (!m_layoutReady || !m_ftCore->isNothingState()) {
    return;
  }
  HWND dialog = m_ctrlThis.getWindow();
  bool localFolder = GetWindowTextLength(m_localCurFolderTextBox.getWindow()) != 0;
  bool remoteFolder = GetWindowTextLength(m_remoteCurFolderTextBox.getWindow()) != 0;
  bool localSelection = localFolder && hasFileSelection(m_localFileListView);
  bool remoteSelection = remoteFolder && hasFileSelection(m_remoteFileListView);
  const OperationSupport &ops = m_ftCore->getSupportedOps();

  EnableWindow(GetDlgItem(dialog, IDC_FT_UP_LOCAL), localFolder);
  EnableWindow(GetDlgItem(dialog, IDC_FT_UP_REMOTE),
               GetWindowTextLength(m_remoteCurFolderTextBox.getWindow()) > 1);
  EnableWindow(m_mkDirLocalButton.getWindow(), localFolder);
  EnableWindow(m_mkDirRemoteButton.getWindow(), remoteFolder && ops.isMkDirSupported());
  EnableWindow(m_renameLocalButton.getWindow(),
               localSelection && m_localFileListView.getSelectedItemsCount() == 1);
  EnableWindow(m_renameRemoteButton.getWindow(),
               remoteSelection && m_remoteFileListView.getSelectedItemsCount() == 1 && ops.isRenameSupported());
  EnableWindow(m_removeLocalButton.getWindow(), localSelection);
  EnableWindow(m_removeRemoteButton.getWindow(), remoteSelection && ops.isRemoveSupported());
  EnableWindow(m_uploadButton.getWindow(), localSelection && remoteFolder && ops.isUploadSupported());
  EnableWindow(m_downloadButton.getWindow(), remoteSelection && localFolder && ops.isDownloadSupported());
}

void FileTransferMainDialog::setStatus(const TCHAR *text)
{
  SetDlgItemText(m_ctrlThis.getWindow(), IDC_FT_STATUS, text);
}

void FileTransferMainDialog::insertMessageIntoComboBox(const TCHAR *message)
{
  m_logComboBox.insertItem(0, message);
  m_logComboBox.setSelectedItem(0);
}

void FileTransferMainDialog::enableControls(bool enabled)
{
  EnableWindow(m_refreshLocalButton.getWindow(), enabled);
  EnableWindow(m_refreshRemoteButton.getWindow(), enabled);
  EnableWindow(m_localFileListView.getWindow(), enabled);
  EnableWindow(m_remoteFileListView.getWindow(), enabled);
  EnableWindow(m_cancelButton.getWindow(), !enabled);
  if (enabled) {
    updateFolderActions();
    return;
  }

  HWND dialog = m_ctrlThis.getWindow();
  const UINT actions[] = {
    IDC_FT_UP_LOCAL, IDC_FT_UP_REMOTE, IDC_MKDIR_LOCAL_BUTTON, IDC_MKDIR_REMOTE_BUTTON,
    IDC_RENAME_LOCAL_BUTTON, IDC_RENAME_REMOTE_BUTTON, IDC_REMOVE_LOCAL_BUTTON,
    IDC_REMOVE_REMOTE_BUTTON, IDC_UPLOAD_BUTTON, IDC_DOWNLOAD_BUTTON
  };
  for (UINT id : actions) {
    EnableWindow(GetDlgItem(dialog, id), FALSE);
  }
}

void FileTransferMainDialog::layout()
{
  HWND dialog = m_ctrlThis.getWindow();
  RECT client;
  GetClientRect(dialog, &client);
  auto units = [dialog](int x, int y) {
    RECT rect = { 0, 0, x, y };
    MapDialogRect(dialog, &rect);
    return POINT{ rect.right, rect.bottom };
  };
  auto place = [dialog](UINT id, int x, int y, int width, int height) {
    SetWindowPos(GetDlgItem(dialog, id), 0, x, y, (std::max)(0, width), (std::max)(0, height),
                 SWP_NOACTIVATE | SWP_NOZORDER);
  };

  int padding = units(14, 0).x;
  int gap = units(6, 0).x;
  int right = client.right - padding;
  int width = right - padding;
  int paneWidth = (width - padding) / 2;
  int listTop = units(0, 72).y;
  UINT dpi = DpiUtils::getDpiForWindow(dialog);
  int scrollWidth = DpiUtils::getSystemMetrics(SM_CXVSCROLL, dpi);
  int folderBar = client.bottom - units(0, 100).y;
  int transferRow = client.bottom - units(0, 76).y;
  int activityRow = client.bottom - units(0, 48).y;
  int footer = client.bottom - units(0, 25).y;
  int buttonHeight = units(0, 18).y;
  place(IDC_FT_HEADING, padding, units(0, 10).y, width, units(0, 20).y);

  const UINT panes[][8] = {
    { IDC_FT_LOCAL, IDC_LOCAL_CURRENT_FOLDER_EDIT, IDC_FT_UP_LOCAL, IDC_LOCAL_FILE_LIST,
      IDC_MKDIR_LOCAL_BUTTON, IDC_RENAME_LOCAL_BUTTON, IDC_REMOVE_LOCAL_BUTTON, IDC_REFRESH_LOCAL_BUTTON },
    { IDC_FT_REMOTE, IDC_REMOTE_CURRENT_FOLDER_EDIT, IDC_FT_UP_REMOTE, IDC_REMOTE_FILE_LIST,
      IDC_MKDIR_REMOTE_BUTTON, IDC_RENAME_REMOTE_BUTTON, IDC_REMOVE_REMOTE_BUTTON, IDC_REFRESH_REMOTE_BUTTON }
  };
  int remoteLeft = padding + paneWidth + padding;
  int left = padding;
  for (const auto &pane : panes) {
    int upWidth = units(32, 0).x;
    int pathTop = units(0, 49).y;
    place(pane[0], left, units(0, 35).y, paneWidth, units(0, 13).y);
    place(pane[1], left, pathTop, paneWidth - gap - upWidth, buttonHeight);
    place(pane[2], left + paneWidth - upWidth, pathTop, upWidth, buttonHeight);
    place(pane[3], left, listTop, paneWidth, folderBar - listTop - units(0, 5).y);
    int actionWidth = (paneWidth - 3 * gap) / 4;
    for (int i = 0; i < 4; ++i) {
      int x = left + i * (actionWidth + gap);
      place(pane[4 + i], x, folderBar, i == 3 ? left + paneWidth - x : actionWidth, buttonHeight);
    }

    HWND list = GetDlgItem(dialog, pane[3]);
    int columnSpace = paneWidth - scrollWidth - DpiUtils::scale(4, dpi);
    int sizeWidth = units(46, 0).x;
    int dateWidth = units(94, 0).x;
    ListView_SetColumnWidth(list, 0, (std::max)(0, columnSpace - sizeWidth - dateWidth));
    ListView_SetColumnWidth(list, 1, sizeWidth);
    ListView_SetColumnWidth(list, 2, dateWidth);
    left += paneWidth + padding;
  }

  int transferWidth = units(114, 0).x;
  place(IDC_UPLOAD_BUTTON, padding + paneWidth - transferWidth, transferRow,
        transferWidth, units(0, 21).y);
  place(IDC_DOWNLOAD_BUTTON, remoteLeft, transferRow,
        transferWidth, units(0, 21).y);

  int activityLabel = units(45, 0).x;
  place(IDC_FT_ACTIVITY, padding, activityRow, activityLabel, buttonHeight);
  place(IDC_LOG_COMBO, padding + activityLabel, activityRow, width - activityLabel, units(0, 100).y);

  int closeWidth = units(52, 0).x;
  int cancelWidth = units(82, 0).x;
  int statusWidth = units(86, 0).x;
  int progressLeft = padding + statusWidth;
  int cancelLeft = right - closeWidth - gap - cancelWidth;
  place(IDC_FT_STATUS, padding, footer, statusWidth, buttonHeight);
  place(IDC_TOTAL_PROGRESS, progressLeft, footer + units(0, 5).y,
        cancelLeft - progressLeft - gap, units(0, 8).y);
  place(IDC_CANCEL_BUTTON, cancelLeft, footer, cancelWidth, buttonHeight);
  place(IDCANCEL, right - closeWidth, footer, closeWidth, buttonHeight);
}

void FileTransferMainDialog::initControls()
{
  HWND hwnd = m_ctrlThis.getWindow();

  m_renameRemoteButton.setWindow(GetDlgItem(hwnd, IDC_RENAME_REMOTE_BUTTON));
  m_mkDirRemoteButton.setWindow(GetDlgItem(hwnd, IDC_MKDIR_REMOTE_BUTTON));
  m_removeRemoteButton.setWindow(GetDlgItem(hwnd, IDC_REMOVE_REMOTE_BUTTON));
  m_refreshRemoteButton.setWindow(GetDlgItem(hwnd, IDC_REFRESH_REMOTE_BUTTON));

  m_renameLocalButton.setWindow(GetDlgItem(hwnd, IDC_RENAME_LOCAL_BUTTON));
  m_mkDirLocalButton.setWindow(GetDlgItem(hwnd, IDC_MKDIR_LOCAL_BUTTON));
  m_removeLocalButton.setWindow(GetDlgItem(hwnd, IDC_REMOVE_LOCAL_BUTTON));
  m_refreshLocalButton.setWindow(GetDlgItem(hwnd, IDC_REFRESH_LOCAL_BUTTON));

  m_uploadButton.setWindow(GetDlgItem(hwnd, IDC_UPLOAD_BUTTON));
  m_downloadButton.setWindow(GetDlgItem(hwnd, IDC_DOWNLOAD_BUTTON));

  m_cancelButton.setWindow(GetDlgItem(hwnd, IDC_CANCEL_BUTTON));

  m_copyProgressBar.setWindow(GetDlgItem(hwnd, IDC_TOTAL_PROGRESS));
  m_copyProgressBar.setRange(0, 1000);

  m_logComboBox.setWindow(GetDlgItem(hwnd, IDC_LOG_COMBO));

  m_localCurFolderTextBox.setWindow(GetDlgItem(hwnd, IDC_LOCAL_CURRENT_FOLDER_EDIT));
  m_remoteCurFolderTextBox.setWindow(GetDlgItem(hwnd, IDC_REMOTE_CURRENT_FOLDER_EDIT));

  m_localFileListView.setWindow(GetDlgItem(hwnd, IDC_LOCAL_FILE_LIST));
  m_remoteFileListView.setWindow(GetDlgItem(hwnd, IDC_REMOTE_FILE_LIST));

  m_fileExistDialog.setParent(&m_ctrlThis);
}

void FileTransferMainDialog::raise(Exception &ex)
{
  MessageBox(m_ctrlThis.getWindow(), ex.getMessage(),
             _T("Exception"), MB_OK | MB_ICONERROR);
  throw ex;
}

void FileTransferMainDialog::refreshLocalFileList()
{
  StringStorage pathToFile;
  getPathToCurrentLocalFolder(&pathToFile);
  tryListLocalFolder(pathToFile.getString());
}

void FileTransferMainDialog::tryListLocalFolder(const TCHAR *pathToFile)
{
  try {
    vector <FileInfo> *localFileList = m_ftCore->getListLocalFolder(pathToFile);


    // Add to list view
    m_localFileListView.clear();
    if (!localFileList->empty()) {
      FileInfo *fileInfo = &localFileList->front();
      m_localFileListView.addRange(&fileInfo,
                                   localFileList->size());
    }

    bool isRoot = (_tcscmp(pathToFile, _T("")) == 0);

    // Add ".." folder and if not root
    if (!isRoot) {
      m_localFileListView.addItem(0, m_fakeMoveUpFolder);
    }
    // Set label text
    m_localCurFolderTextBox.setText(pathToFile);
    updateFolderActions();

  } catch (...) {
    StringStorage message;

    message.format(_T("Error: failed to get file list in local folder '%s'"),
                   pathToFile);

    insertMessageIntoComboBox(message.getString());
    return;
  }
}

void FileTransferMainDialog::refreshRemoteFileList()
{
  StringStorage currentFolder;
  m_remoteCurFolderTextBox.getText(&currentFolder);
  tryListRemoteFolder(currentFolder.isEmpty() ? _T("/") : currentFolder.getString());
}

void FileTransferMainDialog::tryListRemoteFolder(const TCHAR *pathToFile)
{
  m_lastSentFileListPath.setString(pathToFile);
  m_ftCore->remoteFileListOperation(pathToFile);
}

void FileTransferMainDialog::getPathToCurrentLocalFolder(StringStorage *out)
{
  m_localCurFolderTextBox.getText(out);
}

void FileTransferMainDialog::getPathToParentLocalFolder(StringStorage *out)
{
  getPathToCurrentLocalFolder(out);
  size_t ld = out->findLast(_T('\\'));
  if (ld != (size_t)-1) {
    out->getSubstring(out, 0, ld);  
  } else {
    out->setString(_T(""));
    return;
  }
  if (out->endsWith('\\') && (out->getLength() > 2)) {
    out->getSubstring(out, 0, out->getLength() - 2);
  }
}

void FileTransferMainDialog::getPathToSelectedLocalFile(StringStorage *out)
{
  StringStorage *pathToFile = out;
  getPathToCurrentLocalFolder(pathToFile);

  if (!pathToFile->isEmpty() && !pathToFile->endsWith(_T('\\'))) {
    pathToFile->appendString(_T("\\"));
  }

  const TCHAR *filename = m_localFileListView.getSelectedFileInfo()->getFileName();
  pathToFile->appendString(filename);
}

void FileTransferMainDialog::getPathToCurrentRemoteFolder(StringStorage *out)
{
  m_remoteCurFolderTextBox.getText(out);
}

void FileTransferMainDialog::getPathToParentRemoteFolder(StringStorage *out)
{
  getPathToCurrentRemoteFolder(out);
  size_t ld = out->findLast(_T('/'));
  if (ld != (size_t)-1) {
    out->getSubstring(out, 0, ld);  
  } else {
    out->setString(_T("/"));
    return ;
  }
  if (out->endsWith('/') && (out->getLength() > 2)) {
    out->getSubstring(out, 0, out->getLength() - 2);
  }
}

void FileTransferMainDialog::getPathToSelectedRemoteFile(StringStorage *out)
{
  StringStorage *pathToFile = out;
  getPathToCurrentRemoteFolder(pathToFile);

  if (!pathToFile->endsWith(_T('/'))) {
    pathToFile->appendString(_T("/"));
  }

  const TCHAR *filename = m_remoteFileListView.getSelectedFileInfo()->getFileName();
  pathToFile->appendString(filename);
}

void FileTransferMainDialog::setNothingState()
{
  m_lastReceivedFileListPath = m_lastSentFileListPath;
  m_remoteCurFolderTextBox.setText(m_lastReceivedFileListPath.getString());

  m_remoteFileListView.clear();
  vector<FileInfo> *fileRemoteList = m_ftCore->getListRemoteFolder();
  if (!fileRemoteList->empty()) {
    FileInfo *filesInfo = &fileRemoteList->front();
    m_remoteFileListView.addRange(&filesInfo, fileRemoteList->size());
  }

  bool isRoot = m_lastSentFileListPath.isEqualTo(_T("/"));

  // Add fake ".." folder if not root
  if (!isRoot) {
    m_remoteFileListView.addItem(0, m_fakeMoveUpFolder);
  }
}

void FileTransferMainDialog::onFtOpError(const TCHAR *message)
{
  insertMessageIntoComboBox(message);
}

void FileTransferMainDialog::onFtOpInfo(const TCHAR *message)
{
  insertMessageIntoComboBox(message);
}

void FileTransferMainDialog::onFtOpStarted()
{
  setStatus(_T("Working..."));
  enableControls(false);
}

void FileTransferMainDialog::onFtOpFinished(int state, int result)
{
  PostMessage(m_ctrlThis.getWindow(), WM_OPERATION_FINISHED, state, result);
}

void FileTransferMainDialog::onRefreshLocalFileList()
{
  refreshLocalFileList();
}
void FileTransferMainDialog::onRefreshRemoteFileList()
{
  refreshRemoteFileList();
}
