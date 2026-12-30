# session-assist-test: console test program (no PCH) for the chat and the
# privacy mode between a FarSight viewer and the FarSight server: the text
# rules of the chat (rfb/ChatText), the decisions of the server sessions
# (rfb-sconn/ChatSession.h and PrivacySession.h, header only, so the server
# libraries are not linked) and the viewer side (viewer-core/ChatCapability
# and PrivacyCapability) against a fake server in memory.
add_executable(session-assist-test
  SessionAssistTest.cpp
  ChatTextTest.cpp
  ChatSessionTest.cpp
  PrivacySessionTest.cpp
  ViewerAssistTest.cpp)

fsv_configure_executable(session-assist-test)
target_include_directories(session-assist-test PRIVATE ${FSV_INCLUDE_ROOTS})
target_link_libraries(session-assist-test PRIVATE
  file
  io
  log-server
  log-writer
  network
  region
  rfb
  thread
  util
  viewer-core
  win-system
  libjpeg
  zlib)

add_test(NAME session-assist-test COMMAND session-assist-test)
