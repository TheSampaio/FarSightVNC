# FarSightVNC - CMake build of every project: the viewer (tvnviewer), the
# updater (farsight-updater), the server (tvnserver, hookldr, screenhooks,
# setup-helper), every library they link (including vendor/zlib and
# vendor/libjpeg) and the test programs. CMake is the only build system; the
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
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(FsvTargets)

enable_testing()

# Third-party libraries (C).
add_subdirectory(vendor/zlib)
add_subdirectory(vendor/libjpeg)

# Libraries shared by the viewer and the tests.
add_subdirectory(util)
add_subdirectory(io-lib)
add_subdirectory(thread)
add_subdirectory(win-system)
add_subdirectory(network)
add_subdirectory(region)
add_subdirectory(rfb)
add_subdirectory(log-writer)
add_subdirectory(log-server)
add_subdirectory(file-lib)
add_subdirectory(config-lib)
add_subdirectory(client-config-lib)
add_subdirectory(ft-common)
add_subdirectory(ft-client-lib)
add_subdirectory(gui)
add_subdirectory(viewer-core)
add_subdirectory(updater-lib)

# Libraries of the server.
add_subdirectory(server-config-lib)
add_subdirectory(wsconfig-lib)
add_subdirectory(ft-server-lib)
add_subdirectory(http-server-lib)
add_subdirectory(desktop-ipc)
add_subdirectory(desktop)
add_subdirectory(fb-update-sender)
add_subdirectory(rfb-sconn)
add_subdirectory(win-event-log)
add_subdirectory(tvnserver-app)
add_subdirectory(tvncontrol-app)

# Applications.
add_subdirectory(tvnviewer)
add_subdirectory(tvnserver)
add_subdirectory(screen-hooks)
add_subdirectory(hookldr)
add_subdirectory(setup-helper)
add_subdirectory(viewer-keyboard-test)
add_subdirectory(viewer-input-queue-test)
add_subdirectory(viewer-favorites-test)
add_subdirectory(viewer-clipboard-files-test)
add_subdirectory(viewer-security-test)
add_subdirectory(viewer-keysym-test)
# server-identity-test compiles the handful of server translation units that
# hold the identity constants and the default ports straight into the test
# executable (see its CMakeLists.txt).
add_subdirectory(server-identity-test)
add_subdirectory(farsight-updater)
add_subdirectory(updater-test)
