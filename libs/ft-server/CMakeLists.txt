# ft-server: static library, ported from ft-server-lib.vcxproj (no PCH, like the project).
add_library(ft-server STATIC
  FileTransferRequestHandler.cpp
  FileTransferSecurity.cpp)

fsv_configure_target(ft-server)
target_compile_definitions(ft-server PRIVATE _LIB __WIN32__ _WINSTATIC)
target_include_directories(ft-server PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${FSV_INCLUDE_ROOTS})
target_compile_options(ft-server PRIVATE /FC)
