# file: static library, ported from file-lib.vcxproj.
add_library(file STATIC
  EOFException.cpp
  File.cpp
  FileNotFoundException.cpp
  WinFile.cpp
  WinFileChannel.cpp)

fsv_configure_target(file)
target_compile_definitions(file PRIVATE _LIB)
target_include_directories(file PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${FSV_INCLUDE_ROOTS})

fsv_enable_pch(file)
