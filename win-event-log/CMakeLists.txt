# win-event-log: static library, mirrors win-event-log.vcxproj (no PCH, like the project).
#
# MessageProvider.mc is compiled by the Message Compiler (mc.exe -U, the rule of
# MessageCompiler.targets) into MessageProvider.h, MessageProvider.rc and
# MSG00409.bin. They are generated in the build tree, not next to the .mc file:
# tvnserver-app includes "win-event-log/MessageProvider.h" through the PUBLIC
# include directory below, and tvnserver compiles MessageProvider.rc into its
# resources (FSV_WIN_EVENT_LOG_RC).
#
# mc.exe is next to rc.exe in the Windows SDK. With the Visual Studio generator
# CMAKE_RC_COMPILER is just "rc" and MSBuild runs custom commands with the SDK
# bin directory in PATH (that is how MessageCompiler.targets found "mc.exe"), so
# a plain "mc.exe" is used when no full path is found; a Ninja build runs in a
# developer prompt, which has it in PATH too.
get_filename_component(FSV_SDK_BIN_DIR "${CMAKE_RC_COMPILER}" DIRECTORY)
find_program(FSV_MC_COMPILER mc HINTS "${FSV_SDK_BIN_DIR}")
if(NOT FSV_MC_COMPILER)
  set(FSV_MC_COMPILER mc.exe)
endif()

set(FSV_WIN_EVENT_LOG_GENERATED "${CMAKE_BINARY_DIR}/generated")
set(gen_dir "${FSV_WIN_EVENT_LOG_GENERATED}/win-event-log")
add_custom_command(
  OUTPUT "${gen_dir}/MessageProvider.h" "${gen_dir}/MessageProvider.rc" "${gen_dir}/MSG00409.bin"
  COMMAND ${CMAKE_COMMAND} -E make_directory "${gen_dir}"
  COMMAND "${FSV_MC_COMPILER}" -U -h "${gen_dir}" -r "${gen_dir}" "${CMAKE_CURRENT_SOURCE_DIR}/MessageProvider.mc"
  MAIN_DEPENDENCY MessageProvider.mc
  COMMENT "Compiling MessageProvider.mc"
  VERBATIM)
add_custom_target(win-event-log-messages
  DEPENDS "${gen_dir}/MessageProvider.h" "${gen_dir}/MessageProvider.rc" "${gen_dir}/MSG00409.bin")
set(FSV_WIN_EVENT_LOG_RC "${gen_dir}/MessageProvider.rc" CACHE INTERNAL "")

add_library(win-event-log STATIC
  WinEventLog.cpp)

fsv_configure_target(win-event-log)
target_compile_definitions(win-event-log PRIVATE _LIB)
target_include_directories(win-event-log PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${FSV_ROOT})
target_include_directories(win-event-log PUBLIC "${FSV_WIN_EVENT_LOG_GENERATED}")
add_dependencies(win-event-log win-event-log-messages)
