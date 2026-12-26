# -*- cmake -*-

add_subdirectory(base)

if(AL_BUILD_EXAMPLE_PLUGIN)
  add_subdirectory(example)
endif()

if(AL_BUILD_CEF_PLUGIN)
  add_subdirectory(cef)
endif()

if(AL_BUILD_VLC_PLUGIN)
  add_subdirectory(libvlc)
endif()

option(AL_BUILD_AVFOUNDATION_PLUGIN "Build the experimental macOS H.264 media helper" OFF)
if(AL_BUILD_AVFOUNDATION_PLUGIN)
  if(NOT DARWIN OR NOT AL_BUILD_VLC_PLUGIN)
    message(FATAL_ERROR "The AVFoundation preview requires macOS and the VLC compatibility handler")
  endif()
  add_subdirectory(avfoundation)
endif()

if(AL_BUILD_GSTREAMER_PLUGIN)
  add_subdirectory(gstreamer10)
endif()
