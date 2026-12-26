# Apple video playback preview

[Issue 65](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/65) · 2026-12-26 · Local preview on `d097d81e8d`, including the CEF default from #191. No change to distribution defaults.

## Scope

The opt-in build tries a separate AVFoundation process only for direct `video/mp4` routed to VLC with the browser proxy off. The viewer keeps the existing media permissions, MIME discovery, volume calculation and controls. The helper accepts HTTP(S) MP4 paths, one H.264 video track with identity transform, square pixels and a full aperture, and zero or one AAC audio track. It checks declared colour information and limits dimensions to 4096 per side. Untagged video assumes SDR. Do not treat this as colour or HDR qualification.

The helper detaches its player before asking the viewer to retry the same request through VLC. The viewer checks the request generation and current destination outside the callback. VLC remains necessary for unsupported content. Direct playback, parcel music, CEF web media and voice have different owners. The preview changes only direct playback.

AVPlayer supplies timing. The helper samples BGRA, optionally resizes with Accelerate, then flips rows into the existing shared segment. It holds a single decoded image for redraw and allows one unacknowledged shared image. The viewer copies synchronously to Metal-owned storage before releasing the token. Shutdown and removal invalidate the mapping. This path costs a copy and can add main-thread work. It makes no promise of hardware decode or zero-copy transport.

## Reproduction on Apple Silicon

Use the pinned dependencies and environment in the [build guide](../../../../doc/BUILD.md). The optional test uses Python with llsd and a local ffmpeg with libx264 to create synthetic fixtures. Neither encoder is shipped. Build the viewer before testing so the compatibility helper can find its staged libraries.

```sh
export AL_METAL_MODE=tests AL_METAL_CONFIG=Release
export AL_METAL_CHANNEL='Rezium Viewer Video Review'
tools/metal/doctor.sh
tools/metal/build.sh configure -DAL_BUILD_AVFOUNDATION_PLUGIN=ON
tools/metal/build.sh build --target alchemy-bin media_video_roundtrip media_plugin_libvlc_tests llplugin_shutdown_handshake_contract_test almedia_zoom_tests
tools/metal/build.sh test -R '^(media/avfoundation_playback|media_plugin_libvlc_tests/|llplugin/shutdown_handshake_contract|newview/media_zoom)'
tools/metal/verify_app.sh 'build-Darwin-ninja-os-arm64-tests/newview/Release/Rezium Viewer Video Review.app'
```

Use a separate build directory for ordinary builds or configure with `-DAL_BUILD_AVFOUNDATION_PLUGIN=OFF` to restore ordinary routing.

## Evidence and remaining checks

- The helper test drives a moving 24 fps pattern over loopback HTTP. It checks orientation, colour channels, exact frame position against the player clock within 1.1 frames, seek, loop, stop, restart, hidden surfaces, resizing, stale acknowledgments, replacement, cancellation, invalid inputs, segment removal and exit. It uses a silent soundtrack.
- A paused resize initially produced no image. Retaining one decoder image lets the host redraw without waiting for time to advance. The media zoom fixture also needed its source extraction updated for the factory signature. Its 28 checks passed both with and without the preview definition.
- The real media parent accepts two successive native frames, observes rejection of a different MP4 codec and separately opens that file in VLC. Both paths passed RGB checks after uploading 320 × 192 into 512 × 256 native textures. An initial assertion interpreted raw BGRA as RGBA. The test now uses format-aware RGB readback. The fixture drives the compatibility handoff explicitly. The complete viewer navigation flow still needs in-world review.
- Preserve VLC and the default route. Confirm parcel and object permissions, timed audio, browser coexistence, live fallback including pause and seek, navigation, logout and simultaneous surfaces in an owner-approved session. Compare whole-viewer CPU, GPU time, frame age and memory before any wider rollout. Short local helper timings alone cannot settle that decision.
- Before including the settings update from #191, the Release build passed the staged helper, media zoom, VLC lifecycle and shutdown tests. The standalone Core Audio CTest skipped without a server. Running it with `tools/metal/tests/native_music_server.py` passed 271 assertions in 14 cases. The tooling suite ran 314 tests with one optional recording skipped. The ARM64 check found 347 valid Mach-O files, and the helper and app passed signature verification. Private test records stay local.
