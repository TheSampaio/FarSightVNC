# setup-helper: setup-helper.dll, the MSI custom actions of the server
# installer (packaging); ported from setup-helper.vcxproj (no PCH). The exports
# come from CustomAction.def.
add_library(setup-helper SHARED
  CustomAction.cpp
  MsiProperties.cpp
  setup-helper.rc
  CustomAction.def)

fsv_configure_executable(setup-helper)
target_compile_definitions(setup-helper PRIVATE NOMINMAX _USRDLL CUSTOMACTIONTEST_EXPORTS)
target_include_directories(setup-helper PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${FSV_ROOT})
# The project also lists $(WIX)sdk\inc; the sources only need the Windows SDK
# (msiquery.h), so it is added only when WiX is installed.
if(DEFINED ENV{WIX})
  target_include_directories(setup-helper PRIVATE "$ENV{WIX}sdk/inc")
endif()
target_link_libraries(setup-helper PRIVATE
  config-lib
  server-config-lib
  thread
  tvnserver-app
  util
  win-system
  msi
  shlwapi)
