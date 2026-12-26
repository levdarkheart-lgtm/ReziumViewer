include(PluginAPI)

add_executable(media_plugin_avfoundation MACOSX_BUNDLE
  ${CMAKE_SOURCE_DIR}/llplugin/slplugin/slplugin.cpp
  ${CMAKE_SOURCE_DIR}/llplugin/slplugin/slplugin_static.cpp
  ${CMAKE_SOURCE_DIR}/llplugin/slplugin/slplugin-objc.mm
  media_plugin_avfoundation.mm
)
set_source_files_properties(media_plugin_avfoundation.mm PROPERTIES
  COMPILE_OPTIONS "-fobjc-arc" SKIP_PRECOMPILE_HEADERS TRUE)
target_link_libraries(media_plugin_avfoundation PRIVATE al::flags media_plugin_base
  llplugin llmessage llcommon ll::pluginlibraries "-framework AVFoundation"
  "-framework CoreMedia" "-framework CoreVideo" "-framework Accelerate"
  "-framework Foundation")
set_target_properties(media_plugin_avfoundation PROPERTIES
  MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/Info.plist.in"
  BUILD_WITH_INSTALL_RPATH 1 INSTALL_RPATH "@executable_path/../../../../Frameworks")
