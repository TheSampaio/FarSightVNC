# tvnviewer: the FarSightVNC viewer (Windows subsystem), ported from tvnviewer.vcxproj.
add_executable(tvnviewer WIN32
  AuthenticationDialog.cpp
  BuildTime.cpp
  ConnectionData.cpp
  ConnectionListener.cpp
  ClipboardPasteDialog.cpp
  ClipboardFilePaste.cpp
  ControlTrayIcon.cpp
  DesktopWindow.cpp
  DialogTheme.cpp
  GpuPresenter.cpp
  FileExistDialog.cpp
  FileInfoListView.cpp
  FileRenameDialog.cpp
  FileTransferMainDialog.cpp
  FullScreenToolbar.cpp
  ReconnectDialog.cpp
  HelpDialog.cpp
  main.cpp
  MarkdownRichEdit.cpp
  NamingDefs.cpp
  NewFolderDialog.cpp
  OptionsDialog.cpp
  ResourceStrings.cpp
  ScaleManager.cpp
  TvnViewer.cpp
  UpdateController.cpp
  UpdateDialog.cpp
  UpdateHeaderView.cpp
  ViewerCmdLine.cpp
  ViewerCollector.cpp
  ViewerInstance.cpp
  ViewerMenu.cpp
  ViewerVncAuthHandler.cpp
  ViewerWindow.cpp
  shell/HomePage.cpp
  shell/Language.cpp
  shell/OnlineProbe.cpp
  shell/ProcessWindows.cpp
  shell/ShellPreferences.cpp
  shell/NameLookup.cpp
  shell/PasswordPanel.cpp
  shell/SessionStatusPanel.cpp
  shell/OptionsDrawer.cpp
  shell/ConnectionOptionsView.cpp
  shell/ConnectionOptionRows.cpp
  shell/SessionActionStrip.cpp
  shell/SessionTab.cpp
  shell/SessionToolbar.cpp
  shell/ShellWindow.cpp
  shell/TitleBar.cpp
  ConnectionOptionsForm.cpp
  shell/SettingsForm.cpp
  shell/SettingsNav.cpp
  shell/SettingsPage.cpp
  shell/SettingsSections.cpp
  tvnviewer.rc
  dpi-aware.manifest)

fsv_configure_executable(tvnviewer)
set_target_properties(tvnviewer PROPERTIES OUTPUT_NAME fsvncviewer)
target_include_directories(tvnviewer PRIVATE ${FSV_INCLUDE_ROOTS})

# The libraries of the ProjectReference items; comctl32 and the Direct2D,
# DirectWrite and DWM system libraries of the window chrome come from
# AdditionalDependencies.
target_link_libraries(tvnviewer PRIVATE
  client-config
  config
  file
  ft-client
  ft-common
  gui
  io
  libjpeg
  log-writer
  network
  region
  rfb
  thread
  updater
  util
  viewer-core
  win-system
  zlib
  comctl32
  d2d1
  dwrite
  dwmapi)

# Common Controls 6 dependency (AdditionalManifestDependencies); dpi-aware.manifest
# above is merged into the embedded manifest by mt.exe (AdditionalManifestFiles).
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
  set(FSV_PROCESSOR_ARCHITECTURE amd64)
else()
  set(FSV_PROCESSOR_ARCHITECTURE X86)
endif()
target_link_options(tvnviewer PRIVATE
  "/MANIFESTDEPENDENCY:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='${FSV_PROCESSOR_ARCHITECTURE}' publicKeyToken='6595b64144ccf1df' language='*'")

# BuildTime.cpp includes no SDK header, so it compiles without PCH.
fsv_enable_pch(tvnviewer
  SKIP BuildTime.cpp)
