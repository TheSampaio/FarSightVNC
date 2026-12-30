# rfb-sconn: static library, ported from rfb-sconn.vcxproj (no PCH, like the project).
add_library(rfb-sconn STATIC
  CapContainer.cpp
  ChatExchange.cpp
  ClientInputHandler.cpp
  ClipboardExchange.cpp
  ClipboardFilesExchange.cpp
  EchoExtensionRequestHandler.cpp
  EncodeOptions.cpp
  Encoder.cpp
  EncoderStore.cpp
  InputControlExchange.cpp
  PrivacyExchange.cpp
  HextileEncoder.cpp
  JpegCompressor.cpp
  JpegEncoder.cpp
  RfbClient.cpp
  RfbCodeRegistrator.cpp
  RfbDispatcher.cpp
  RfbInitializer.cpp
  RreEncoder.cpp
  TightEncoder.cpp
  TightPalette.cpp
  ZrleEncoder.cpp)

fsv_configure_target(rfb-sconn)
target_compile_definitions(rfb-sconn PRIVATE _LIB)
target_include_directories(rfb-sconn PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${FSV_INCLUDE_ROOTS})
