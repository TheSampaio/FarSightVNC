# io: static library, ported from io-lib.vcxproj.
add_library(io STATIC
  BufferedInputStream.cpp
  BufferedOutputStream.cpp
  ByteArrayInputStream.cpp
  ByteArrayOutputStream.cpp
  Channel.cpp
  DataCopy.cpp
  DataInputStream.cpp
  DataOutputStream.cpp
  InputStream.cpp
  IOException.cpp
  OutputStream.cpp)

fsv_configure_target(io)
target_compile_definitions(io PRIVATE NOMINMAX _LIB)
target_include_directories(io PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${FSV_INCLUDE_ROOTS})

fsv_enable_pch(io)
