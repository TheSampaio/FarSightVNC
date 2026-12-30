# viewer-favorites-test: console test program, ported from viewer-favorites-test.vcxproj (no PCH).
add_executable(viewer-favorites-test
  FavoritesTest.cpp
  HomeLayoutTest.cpp
  TabModelTest.cpp
  FavoriteOrderTest.cpp
  TabStripLayoutTest.cpp
  FrameGeometryTest.cpp
  HostKeyTest.cpp
  HostDisplayTest.cpp
  TabClosePolicyTest.cpp
  TabColorsTest.cpp
  ShellShortcutsTest.cpp
  HostAddressTest.cpp
  HostMetadataTest.cpp
  OnlineProbeTest.cpp
  HomeCardTextTest.cpp
  HomeListsTest.cpp
  ThemeContrastTest.cpp
  ReconnectPromptStateTest.cpp
  UiTextTest.cpp
  LatencyDisplayTest.cpp
  FileTransferTextTest.cpp
  TabGroupsTest.cpp
  ListPagingTest.cpp
  SettingsSearchTest.cpp)

fsv_configure_executable(viewer-favorites-test)
target_include_directories(viewer-favorites-test PRIVATE ${FSV_INCLUDE_ROOTS})
target_link_libraries(viewer-favorites-test PRIVATE
  client-config
  config
  log-writer
  thread
  util
  win-system)

add_test(NAME viewer-favorites-test COMMAND viewer-favorites-test)
