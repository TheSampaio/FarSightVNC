# desktop-ipc: static library, ported from desktop-ipc.vcxproj (no PCH, like the project).
add_library(desktop-ipc STATIC
  BlockingGate.cpp
  BlockingInputGate.cpp
  BlockingOutputGate.cpp
  ClientListener.cpp
  ConfigServer.cpp
  AssistClient.cpp
  AssistServer.cpp
  DesktopConfigClient.cpp
  DesktopServerProto.cpp
  DesktopSrvDispatcher.cpp
  GateKicker.cpp
  GateKickHandler.cpp
  ReconnectException.cpp
  ReconnectingChannel.cpp
  UpdateHandlerClient.cpp
  UpdateHandlerServer.cpp
  UserInputClient.cpp
  UserInputServer.cpp)

fsv_configure_target(desktop-ipc)
target_compile_definitions(desktop-ipc PRIVATE _LIB)
target_include_directories(desktop-ipc PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${FSV_INCLUDE_ROOTS})
