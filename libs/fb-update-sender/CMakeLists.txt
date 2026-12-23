# fb-update-sender: static library, ported from fb-update-sender.vcxproj (no PCH, like the project).
add_library(fb-update-sender STATIC
  CursorUpdates.cpp
  UpdateSender.cpp
  UpdSenderMsgDefs.cpp
  ViewPort.cpp
  ViewPortState.cpp)

fsv_configure_target(fb-update-sender)
target_compile_definitions(fb-update-sender PRIVATE _LIB)
target_include_directories(fb-update-sender PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${FSV_INCLUDE_ROOTS})
