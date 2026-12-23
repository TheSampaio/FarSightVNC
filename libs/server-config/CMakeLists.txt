# server-config: static library, ported from server-config-lib.vcxproj (no PCH, like the project).
add_library(server-config STATIC
  ConfigReloadListener.cpp
  Configurator.cpp
  IpAccessControl.cpp
  IpAccessRule.cpp
  PortMapping.cpp
  PortMappingContainer.cpp
  PortMappingRect.cpp
  RegistrySecurityAttributes.cpp
  ServerConfig.cpp)

fsv_configure_target(server-config)
target_compile_definitions(server-config PRIVATE _LIB)
target_include_directories(server-config PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${FSV_INCLUDE_ROOTS})
