# server-app: static library, ported from tvnserver-app.vcxproj (no PCH, like the project).
add_library(server-app STATIC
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

fsv_configure_target(server-app)
target_compile_definitions(server-app PRIVATE _LIB)
target_include_directories(server-app PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${FSV_INCLUDE_ROOTS})
# WinEventLogWriter.cpp includes the header that mc.exe generates for win-event-log.
target_link_libraries(server-app PUBLIC win-event-log Winmm)
