# server-config-lib: static library, ported from server-config-lib.vcxproj (no PCH, like the project).
add_library(server-config-lib STATIC
  ConfigReloadListener.cpp
  Configurator.cpp
  IpAccessControl.cpp
  IpAccessRule.cpp
  PortMapping.cpp
  PortMappingContainer.cpp
  PortMappingRect.cpp
  RegistrySecurityAttributes.cpp
  ServerConfig.cpp)

fsv_configure_target(server-config-lib)
target_compile_definitions(server-config-lib PRIVATE _LIB)
target_include_directories(server-config-lib PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${FSV_ROOT})
