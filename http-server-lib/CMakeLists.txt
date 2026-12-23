# http-server-lib: static library, ported from http-server-lib.vcxproj (no PCH, like the project).
add_library(http-server-lib STATIC
  AppletParameter.cpp
  ArgList.cpp
  HttpClient.cpp
  HttpReply.cpp
  HttpRequest.cpp
  HttpRequestHandler.cpp
  HttpServer.cpp)

fsv_configure_target(http-server-lib)
target_compile_definitions(http-server-lib PRIVATE _LIB)
target_include_directories(http-server-lib PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${FSV_ROOT})
target_link_libraries(http-server-lib PUBLIC util)
