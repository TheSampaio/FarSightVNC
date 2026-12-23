# tvnserver: the FarSightVNC server, tvnserver.exe (Windows subsystem); mirrors
# tvnserver.vcxproj (no PCH). It also runs the control interface
# (tvncontrol-app) and links every server library. The resources include the
# event log messages that win-event-log generates with mc.exe.
add_executable(tvnserver WIN32
  BuildTime.cpp
  tvnserver.cpp
  tvnserver.rc
  "${FSV_WIN_EVENT_LOG_RC}"
  DPIAware.manifest)

fsv_configure_executable(tvnserver)
target_include_directories(tvnserver PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${FSV_ROOT})
add_dependencies(tvnserver win-event-log-messages)

target_link_libraries(tvnserver PRIVATE
  config-lib
  desktop-ipc
  desktop
  fb-update-sender
  file-lib
  ft-common
  ft-server-lib
  gui
  http-server-lib
  io-lib
  libjpeg
  log-server
  log-writer
  network
  region
  rfb-sconn
  rfb
  server-config-lib
  win-event-log
  thread
  tvncontrol-app
  tvnserver-app
  util
  win-system
  wsconfig-lib
  zlib
  comctl32)
# The hook DLL is loaded at run time (desktop/HookInstaller.cpp), not linked;
# the project references it only to build it with the server.
add_dependencies(tvnserver screenhooks)

if(CMAKE_SIZEOF_VOID_P EQUAL 8)
  set(FSV_PROCESSOR_ARCHITECTURE amd64)
else()
  set(FSV_PROCESSOR_ARCHITECTURE X86)
endif()
target_link_options(tvnserver PRIVATE
  "/MANIFESTDEPENDENCY:type='Win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='${FSV_PROCESSOR_ARCHITECTURE}' publicKeyToken='6595b64144ccf1df' language='*'")
