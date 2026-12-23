# screenhooks: screenhooks64.dll (screenhooks32.dll on Win32), the global hook
# DLL that desktop/HookInstaller.cpp loads; ported from screenhooks.vcxproj (no PCH,
# and, like the project, screenhooks.rc is not compiled).
add_library(screenhooks SHARED
  ScreenHooks.cpp)

fsv_configure_executable(screenhooks)
target_compile_definitions(screenhooks PRIVATE _USRDLL SCREENHOOKS_EXPORTS)
target_include_directories(screenhooks PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${FSV_INCLUDE_ROOTS})
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
  set_target_properties(screenhooks PROPERTIES OUTPUT_NAME screenhooks64)
else()
  set_target_properties(screenhooks PROPERTIES OUTPUT_NAME screenhooks32)
endif()
target_link_libraries(screenhooks PRIVATE
  region
  server-app)
