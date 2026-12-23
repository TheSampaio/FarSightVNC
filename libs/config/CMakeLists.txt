# config: static library, ported from config-lib.vcxproj.
add_library(config STATIC
  ConnectionHistory.cpp
  IniFileSettingsManager.cpp
  RegistrySettingsManager.cpp
  SettingsManager.cpp)

fsv_configure_target(config)
target_compile_definitions(config PRIVATE _LIB)
target_include_directories(config PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${FSV_INCLUDE_ROOTS})

fsv_enable_pch(config)
