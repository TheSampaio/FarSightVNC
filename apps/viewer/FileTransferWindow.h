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
// Added for FarSightVNC on 2026-12-29: the file transfer window, a dual-pane
// file manager that replaces the TightVNC file transfer dialog
// (FileTransferMainDialog) and drives the same FileTransferCore.
//

#ifndef _FILE_TRANSFER_WINDOW_H_
#define _FILE_TRANSFER_WINDOW_H_

#include "util/CommonHeader.h"
#include "gui/Control.h"
#include "gui/d2d/ChromeRenderer.h"
#include "ft-client/FileTransferInterface.h"
#include "ft-common/FileInfo.h"

#include "FileExistDialog.h"
#include "FileTransferText.h"

#include <mutex>
#include <string>
#include <vector>

// The file transfer window of a session: "This PC" and the remote computer
// side by side, each with its path bar, its buttons (back, up, refresh, new
// folder) and its list (sortable columns, several items at once, drag and
// drop between the panes and from Windows Explorer into the remote pane), the
// send and receive arrows between them, and the transfers below, each with
// its progress, speed, time left, errors and a cancel button.
//
// The window only changes how the file transfer looks: every operation goes
// through FileTransferCore exactly as the TightVNC dialog sent it (same
// messages, same paths, same order, one operation at a time, the same
// overwrite prompt), so it works against any TightVNC server as before. The
// transfers the user asks for while another one runs wait in the list and
// start one after the other.
//
// A top-level window owned by the frame of the session (setOwner() follows
// the session to another frame when its tab moves).
class FileTransferWindow : public FileTransferInterface
{
public:
  FileTransferWindow(FileTransferCore *core, HWND owner, const TCHAR *sessionName);
  virtual ~FileTransferWindow();

  // Creates the window (the first time) and brings it forward.
  void show();
  bool isCreated() const { return m_hwnd != 0; }
  HWND getHwnd() const { return m_hwnd; }
  // The frame of the session changed (its tab moved to another window).
  void setOwner(HWND owner);

  // Closes the window; while an operation runs the user is asked first.
  // False when the user keeps it open.
  bool tryClose();

  // FileTransferInterface.
  virtual int onFtTargetFileExists(FileInfo *sourceFileInfo, FileInfo *targetFileInfo,
                                   const TCHAR *pathToTargetFile);
  virtual void setProgress(double progress);
  virtual void onFtBytesCopied(UINT64 totalBytesCopied, UINT64 totalBytesToCopy);
  virtual void onFtOpError(const TCHAR *message);
  virtual void onFtOpInfo(const TCHAR *message);
  virtual void onFtOpStarted();
  virtual void onFtOpFinished(int state, int result);
  virtual void setNothingState();
  virtual void onRefreshLocalFileList();
  virtual void onRefreshRemoteFileList();
  virtual void raise(Exception &ex);

private:
  FileTransferWindow(const FileTransferWindow &);
  FileTransferWindow &operator=(const FileTransferWindow &);

  enum Side { LOCAL = 0, REMOTE = 1 };

  // A clickable part of the chrome (drawn with Direct2D).
  enum PartKind
  {
    PART_NONE,
    PART_BACK,
    PART_UP,
    PART_REFRESH,
    PART_NEW_FOLDER,
    PART_CRUMB,      // index: the crumb, 0 is the root.
    PART_PATH,       // The empty part of the path bar: type a path.
    PART_SEND,
    PART_RECEIVE,
    PART_CLEAR,      // "Clear finished" of the transfers.
    PART_JOB_CANCEL  // index: the job.
  };
  struct Part
  {
    PartKind kind;
    int side;
    size_t index;
    D2D1_RECT_F rect;
    bool enabled;
  };

  struct Pane
  {
    Pane();
    HWND list;
    HWND edit;
    std::wstring folder;
    std::vector<std::wstring> back;
    std::vector<FileInfo> items;
    int sortColumn;
    bool ascending;
    // The remote listing that was asked for and is not there yet.
    bool loading;
    bool loaded;
    std::wstring pendingFolder;
    bool pendingPush;
    // Name to select once the folder is listed (the folder the user came up
    // from).
    std::wstring select;
    int hotItem;
    D2D1_RECT_F card;
    D2D1_RECT_F pathBox;
    std::vector<fsv::ft::Crumb> crumbs;
    std::vector<D2D1_RECT_F> crumbRects;
    size_t firstCrumb;
  };

  enum JobState { JOB_QUEUED, JOB_RUNNING, JOB_DONE, JOB_DONE_ERRORS, JOB_FAILED, JOB_CANCELLED };
  struct Job
  {
    unsigned id;
    bool upload;
    std::vector<FileInfo> files;
    std::wstring sourceFolder;
    std::wstring targetFolder;
    std::wstring title;
    JobState state;
    UINT64 copied;
    UINT64 total;
    fsv::ft::TransferRate rate;
    std::vector<std::wstring> errors;
    std::wstring detail;
    bool cancelRequested;
  };

  static bool registerClass();
  static LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
  static LRESULT CALLBACK listProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam,
                                   UINT_PTR id, DWORD_PTR data);
  static LRESULT CALLBACK headerProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam,
                                     UINT_PTR id, DWORD_PTR data);
  static LRESULT CALLBACK editProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam,
                                   UINT_PTR id, DWORD_PTR data);
  LRESULT onMessage(UINT message, WPARAM wParam, LPARAM lParam);
  LRESULT onListMessage(int side, HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam, bool *handled);

  void create();
  void createLists();
  void destroyLists();
  void applyTheme();
  void applyTexts();
  void updateFonts();
  void layout();
  void layoutPaneChrome(int side);
  void paint();
  void paintPane(int side);
  void paintCenter();
  void paintQueue();
  void paintStatus();
  void paintIconButton(const Part &part, int icon, bool accent);
  void paintListHeader(HWND header);
  void drawListItem(int side, const DRAWITEMSTRUCT *item);
  void paintEmptyList(int side, HWND list);

  const Part *partAt(float x, float y) const;
  void setHot(const Part *part);
  void onClick(const Part &part);
  void updateTooltip();
  void invalidate();
  void invalidatePane(int side);

  // Folders.
  void listLocal(const std::wstring &folder, bool push, const std::wstring &select);
  void listRemote(const std::wstring &folder, bool push, const std::wstring &select);
  void navigate(int side, const std::wstring &folder, bool push, const std::wstring &select = L"");
  void goBack(int side);
  void goUp(int side);
  void refresh(int side);
  void openSelected(int side);
  // select: the item to select; keep: the items selected before a refresh
  // of the same folder, selected again.
  void setItems(int side, const std::vector<FileInfo> &items, const std::wstring &select,
                const std::vector<FileInfo> &keep = std::vector<FileInfo>());
  void sortItems(int side);
  void beginPathEdit(int side);
  void endPathEdit(int side, bool apply);

  // Selection.
  std::vector<int> selectedIndexes(int side) const;
  std::vector<FileInfo> selectedFiles(int side) const;
  bool canTransfer(int side) const;
  bool canModify(int side) const;

  // Commands.
  void transferSelection(int side, const std::wstring &intoChild = L"");
  void enqueue(bool upload, const std::vector<FileInfo> &files, const std::wstring &source,
               const std::wstring &target);
  void renameSelected(int side);
  void deleteSelected(int side);
  void newFolder(int side);
  void copyPath(int side);
  void showContextMenu(int side, POINT screen, bool fromKeyboard);
  void onExplorerDrop(HDROP drop);

  // Transfers.
  void pumpQueue();
  void finishRunningJob();
  // Scrolls the transfers so that the job at index is in view.
  void ensureJobVisible(size_t index);
  void cancelJob(size_t index);
  void clearFinished();
  Job *runningJob();
  bool isBusy() const;
  void setStatus(const std::wstring &text, bool error);

  // Drag and drop between the panes.
  void beginDrag(int side);
  void updateDrag(POINT screen);
  void endDrag(bool drop);

  std::wstring itemText(int side, int index, int column) const;
  int iconIndex(int side, const FileInfo &info);
  std::wstring formatTime(UINT64 milliseconds) const;
  float queueHeight() const;
  bool comma() const;

  FileTransferCore *m_core;
  HWND m_hwnd;
  HWND m_owner;
  Control m_control;
  std::wstring m_session;
  ChromeRenderer m_chrome;
  HWND m_tooltip;
  HFONT m_listFont;
  HFONT m_headerFont;
  HBRUSH m_fieldBrush;
  HIMAGELIST m_icons;
  std::vector<std::pair<std::wstring, int>> m_iconCache;
  int m_folderIcon;
  int m_fileIcon;
  int m_rowHeight;
  Pane m_panes[2];
  std::vector<Part> m_parts;
  PartKind m_hotKind;
  int m_hotSide;
  size_t m_hotIndex;
  D2D1_RECT_F m_header;
  D2D1_RECT_F m_center;
  D2D1_RECT_F m_queue;
  D2D1_RECT_F m_status;
  int m_activeSide;

  std::vector<Job> m_jobs;
  unsigned m_nextJobId;
  unsigned m_runningJobId;
  size_t m_queueScroll;
  std::wstring m_statusText;
  bool m_statusError;
  bool m_isClosing;
  bool m_trackingMouse;
  bool m_endingEdit;
  // The part the left button went down on, until it is released.
  PartKind m_pressKind;
  int m_pressSide;
  size_t m_pressIndex;

  // Progress from the thread of the connection, read by the window.
  std::mutex m_progressLock;
  UINT64 m_progressCopied;
  UINT64 m_progressTotal;
  bool m_progressPosted;

  // Drag between the panes.
  int m_dragSide;
  int m_dropSide;
  int m_dropItem;

  FileExistDialog m_fileExistDialog;
};

#endif
