# ft-server-lib: static library, ported from ft-server-lib.vcxproj (no PCH, like the project).
add_library(ft-server-lib STATIC
  FileTransferRequestHandler.cpp
  FileTransferSecurity.cpp)

fsv_configure_target(ft-server-lib)
target_compile_definitions(ft-server-lib PRIVATE _LIB __WIN32__ _WINSTATIC)
target_include_directories(ft-server-lib PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${FSV_ROOT})
target_compile_options(ft-server-lib PRIVATE /FC)
