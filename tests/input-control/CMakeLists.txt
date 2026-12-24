# input-control-test: console test program (no PCH) for the input control of
# FarSightVNC (local activity notice and "Block user input"): the decisions of
# the server session (rfb-sconn/InputControlSession.h, header only, so the
# server libraries are not linked), the counted lock of the desktop
# (desktop/LocalInputLockCount.h) and the viewer side
# (viewer-core/InputControlCapability) against a fake server in memory.
add_executable(input-control-test
  InputControlTest.cpp
  ServerSessionTest.cpp
  ViewerSessionTest.cpp)

fsv_configure_executable(input-control-test)
target_include_directories(input-control-test PRIVATE ${FSV_INCLUDE_ROOTS})
target_link_libraries(input-control-test PRIVATE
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

add_test(NAME input-control-test COMMAND input-control-test)
