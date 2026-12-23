# wsconfig: static library, ported from wsconfig-lib.vcxproj (no PCH, like the project).
add_library(wsconfig STATIC
  AdministrationConfigDialog.cpp
  ChangePasswordDialog.cpp
  CommonInputValidation.cpp
  ConfigDialog.cpp
  EditIpAccessRuleDialog.cpp
  EditPortMappingDialog.cpp
  IpAccessControlDialog.cpp
  PasswordControl.cpp
  PortMappingDialog.cpp
  ServerConfigDialog.cpp
  TvnLogFilename.cpp
  UIDataAccess.cpp
  VideoRegionsConfigDialog.cpp)

fsv_configure_target(wsconfig)
target_compile_definitions(wsconfig PRIVATE _LIB _CRT_SECURE_NO_WARNINGS)
target_include_directories(wsconfig PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${FSV_INCLUDE_ROOTS})
target_compile_options(wsconfig PRIVATE /FC)
