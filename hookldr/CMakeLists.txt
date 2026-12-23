# hookldr: hookldr.exe (Windows subsystem), the hook loader process of the
# server; ported from hookldr.vcxproj (no PCH, and, like the project, hookldr.rc is
# not compiled).
add_executable(hookldr WIN32
  hookldr.cpp
  HookLoaderApplication.cpp
  ParentWatcher.cpp)

fsv_configure_executable(hookldr)
target_include_directories(hookldr PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${FSV_ROOT})
target_link_libraries(hookldr PRIVATE
  desktop
  log-server
  thread
  tvnserver-app
  util
  win-system)
