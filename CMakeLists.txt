# FarSightVNC - CMake build of every project: the viewer (tvnviewer), the
# updater (farsight-updater), the server (tvnserver, hookldr, screenhooks,
# setup-helper), every library they link (including third_party/zlib and
# third_party/libjpeg) and the test programs. CMake is the only build system; the
# targets were ported from the .vcxproj files of tightvnc2017.sln (removed) and
# keep their settings.
#
# Minimum versions:
#   * 3.25 - target_precompile_headers needs 3.16, CMAKE_MSVC_DEBUG_INFORMATION_FORMAT
#            (policy CMP0141) needs 3.25, and CMakePresets.json "version": 6 needs 3.25.
#   * The "Visual Studio 18 2026" generator used by CMakePresets.json only exists in
#     recent CMake releases (4.2 and later); 3.25 is enough for the CMakeLists themselves.
cmake_minimum_required(VERSION 3.25)

project(FarSightVNC LANGUAGES C CXX RC)

if(NOT MSVC)
  message(FATAL_ERROR "FarSightVNC only builds with MSVC (Visual Studio generator).")
endif()

option(FSV_USE_PCH "Use precompiled headers (target_precompile_headers)" ON)

# C++20 for every C++ target (cl gets /std:c++20, never c++latest).
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Static CRT (/MT, /MTd), like the former .vcxproj files (CMP0091 is NEW since 3.15).
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# Debug information: /Zi everywhere, except /ZI (Edit and Continue) for Win32
# Debug, as in the former .vcxproj files. Release also has /Zi (+ /DEBUG at link time).
set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT
    "$<IF:$<AND:$<CONFIG:Debug>,$<EQUAL:${CMAKE_SIZEOF_VOID_P},4>>,EditAndContinue,ProgramDatabase>")

# CMake adds /D_WINDOWS to every compile by default; the former .vcxproj files
# only defined it for the executables (zlib's zconf.h would change behavior with it),
# so it is removed here and added back per executable target.
string(REPLACE "/D_WINDOWS" "" CMAKE_C_FLAGS "${CMAKE_C_FLAGS}")
string(REPLACE "/D_WINDOWS" "" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")

# Executables, DLLs and static libraries of every target land in
# build/bin/<platform>/<config>/ of the source tree (fsvncviewer.exe,
# fsvncupdater.exe, tvnserver.exe, the tests...), the folder that
# tools/release/*.ps1 and the docs use. The genex keeps the Visual Studio
# generator from appending another <config> and gives Ninja the same layout.
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
  set(FSV_PLATFORM x64)
else()
  set(FSV_PLATFORM Win32)
endif()
set(FSV_BIN_DIR "${CMAKE_CURRENT_SOURCE_DIR}/build/bin/${FSV_PLATFORM}/$<CONFIG>")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${FSV_BIN_DIR}")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${FSV_BIN_DIR}")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${FSV_BIN_DIR}")

set(FSV_ROOT "${CMAKE_CURRENT_SOURCE_DIR}")
# Include roots: the code includes headers by project folder, as in
# "network/socket/SocketIPv4.h" (libs/) or "viewer/resource.h" (apps/), so
# every folder that holds projects is a root. The repository root stays last
# for "third_party/zlib/zlib.h".
set(FSV_INCLUDE_ROOTS "${FSV_ROOT}/libs" "${FSV_ROOT}/apps" "${FSV_ROOT}")
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(FsvTargets)

enable_testing()

# Third-party libraries (C).
add_subdirectory(third_party/zlib)
add_subdirectory(third_party/libjpeg)

# Libraries shared by the viewer and the tests.
add_subdirectory(libs/util)
add_subdirectory(libs/io)
add_subdirectory(libs/thread)
add_subdirectory(libs/win-system)
add_subdirectory(libs/network)
add_subdirectory(libs/region)
add_subdirectory(libs/rfb)
add_subdirectory(libs/log-writer)
add_subdirectory(libs/log-server)
add_subdirectory(libs/file)
add_subdirectory(libs/config)
add_subdirectory(libs/client-config)
add_subdirectory(libs/ft-common)
add_subdirectory(libs/ft-client)
add_subdirectory(libs/gui)
add_subdirectory(libs/viewer-core)
add_subdirectory(libs/updater)

# Libraries of the server.
add_subdirectory(libs/server-config)
add_subdirectory(libs/wsconfig)
add_subdirectory(libs/ft-server)
add_subdirectory(libs/http-server)
add_subdirectory(libs/desktop-ipc)
add_subdirectory(libs/desktop)
add_subdirectory(libs/fb-update-sender)
add_subdirectory(libs/rfb-sconn)
add_subdirectory(libs/win-event-log)
add_subdirectory(libs/server-app)
add_subdirectory(libs/control-app)

# Applications.
add_subdirectory(apps/viewer)
add_subdirectory(apps/server)
add_subdirectory(apps/screen-hooks)
add_subdirectory(apps/hookldr)
add_subdirectory(apps/setup-helper)
add_subdirectory(tests/viewer-keyboard)
add_subdirectory(tests/viewer-input-queue)
add_subdirectory(tests/viewer-favorites)
add_subdirectory(tests/viewer-clipboard-files)
add_subdirectory(tests/viewer-security)
add_subdirectory(tests/input-control)
add_subdirectory(tests/session-assist)
add_subdirectory(tests/viewer-keysym)
# server-identity-test compiles the handful of server translation units that
# hold the identity constants and the default ports straight into the test
# executable (see its CMakeLists.txt).
add_subdirectory(tests/server-identity)
add_subdirectory(apps/updater)
add_subdirectory(tests/updater)
