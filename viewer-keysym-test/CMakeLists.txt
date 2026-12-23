# viewer-keysym-test: console test program, mirrors viewer-keysym-test.vcxproj (no PCH).
add_executable(viewer-keysym-test
  KeySymTest.cpp
  viewer-keysym-test.cpp)

fsv_configure_executable(viewer-keysym-test)
target_include_directories(viewer-keysym-test PRIVATE ${FSV_ROOT})
target_link_libraries(viewer-keysym-test PRIVATE
  file-lib
  io-lib
  log-server
  log-writer
  rfb
  thread
  util
  win-system)

# Not a CTest test: it is the key sequence to keysym converter inherited from
# TightVNC (two file arguments, no pass/fail count), as in the solution.
