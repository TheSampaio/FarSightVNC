# client-config: static library, ported from client-config-lib.vcxproj.
add_library(client-config STATIC
  ConnectionConfig.cpp
  ConnectionFavorites.cpp
  HostMetadata.cpp
  ConnectionConfigSM.cpp
  ViewerConfig.cpp
  ViewerSettingsManager.cpp)

fsv_configure_target(client-config)
target_compile_definitions(client-config PRIVATE _LIB)
target_include_directories(client-config PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${FSV_INCLUDE_ROOTS})

fsv_enable_pch(client-config)
