# http-server: static library, ported from http-server-lib.vcxproj (no PCH, like the project).
add_library(http-server STATIC
  AppletParameter.cpp
  ArgList.cpp
  HttpClient.cpp
  HttpReply.cpp
  HttpRequest.cpp
  HttpRequestHandler.cpp
  HttpServer.cpp)

fsv_configure_target(http-server)
target_compile_definitions(http-server PRIVATE _LIB)
target_include_directories(http-server PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${FSV_INCLUDE_ROOTS})
target_link_libraries(http-server PUBLIC util)
