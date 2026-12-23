# tvnserver-app: static library, ported from tvnserver-app.vcxproj (no PCH, like the project).
add_library(tvnserver-app STATIC
  AdditionalActionApplication.cpp
  AuthTracker.cpp
  ControlAppAuthenticator.cpp
  ControlClient.cpp
  ControlServer.cpp
  CrashHook.cpp
  DesktopServerApplication.cpp
  DesktopServerCommandLine.cpp
  ExtraRfbServers.cpp
  NamingDefs.cpp
  OutgoingRfbConnectionThread.cpp
  QueryConnectionApplication.cpp
  QueryConnectionCommandLine.cpp
  QueryConnectionDialog.cpp
  RfbClientManager.cpp
  RfbClientManagerEventListener.cpp
  RfbServer.cpp
  ServerCommandLine.cpp
  ServiceControlApplication.cpp
  ServiceControlCommandLine.cpp
  SessionChangesWatcher.cpp
  TvnServer.cpp
  TvnServerApplication.cpp
  TvnServerHelp.cpp
  TvnServerListener.cpp
  TvnService.cpp
  WinEventLogWriter.cpp
  WsConfigRunner.cpp)

fsv_configure_target(tvnserver-app)
target_compile_definitions(tvnserver-app PRIVATE _LIB)
target_include_directories(tvnserver-app PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${FSV_ROOT})
# WinEventLogWriter.cpp includes the header that mc.exe generates for win-event-log.
target_link_libraries(tvnserver-app PUBLIC win-event-log Winmm)
