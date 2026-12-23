# tvncontrol-app: static library, ported from tvncontrol-app.vcxproj (no PCH, like the project).
add_library(tvncontrol-app STATIC
  AboutDialog.cpp
  ConnectCommand.cpp
  ConnectStringParser.cpp
  ControlApplication.cpp
  ControlAuth.cpp
  ControlAuthDialog.cpp
  ControlAuthException.cpp
  ControlCommand.cpp
  ControlCommandLine.cpp
  ControlGate.cpp
  ControlMessage.cpp
  ControlPipeName.cpp
  ControlProxy.cpp
  ControlTrayIcon.cpp
  DisconnectAllCommand.cpp
  MakeRfbConnectionCommand.cpp
  NamedPipeTransport.cpp
  Notificator.cpp
  OutgoingConnectionDialog.cpp
  ReloadConfigCommand.cpp
  RemoteException.cpp
  RfbClientInfo.cpp
  SetPasswordsDialog.cpp
  ShareAppCommand.cpp
  ShareDisplayCommand.cpp
  ShareFullCommand.cpp
  SharePrimaryCommand.cpp
  ShareRectCommand.cpp
  ShareWindowCommand.cpp
  ShutdownCommand.cpp
  SocketIPv4Transport.cpp
  Transport.cpp
  TransportFactory.cpp
  UpdateLocalConfigCommand.cpp
  UpdateRemoteConfigCommand.cpp)

fsv_configure_target(tvncontrol-app)
target_compile_definitions(tvncontrol-app PRIVATE NOMINMAX _LIB)
target_include_directories(tvncontrol-app PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${FSV_ROOT})
