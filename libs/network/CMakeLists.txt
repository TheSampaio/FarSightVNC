# network: static library, ported from network.vcxproj.
add_library(network STATIC
  socket/SocketAddressIPv4.cpp
  socket/SocketException.cpp
  socket/SocketIPv4.cpp
  socket/SocketStream.cpp
  socket/TcpRoundTrip.cpp
  socket/WindowsSocket.cpp
  RfbInputGate.cpp
  RfbOutputGate.cpp
  TcpClientThread.cpp
  TcpServer.cpp)

fsv_configure_target(network)
target_compile_definitions(network PRIVATE _LIB)
target_include_directories(network PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${FSV_INCLUDE_ROOTS})
target_link_libraries(network PUBLIC Ws2_32)

# socket/TcpRoundTrip.cpp sets a Windows 10 WINVER before <winsock2.h>
# (util/winhdr.h would fix 0x0501 first).
fsv_enable_pch(network
  SKIP socket/TcpRoundTrip.cpp)
