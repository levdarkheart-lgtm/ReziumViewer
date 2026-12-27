# Direct media on Apple Silicon

[Issue 65](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/65) · 2026-12-26 · [PR 193](https://github.com/levdarkheart-lgtm/ReziumViewer/pull/193) based on `d097d81e8d`, including #191.

The owner requested removal of VLC and accepted compatibility gaps with a clear playback message. This supersedes the optional H.264 preview in `e9cc3793e2` and its fallback plan. The owner authorized merging and publishing this change as Alpha 34.

## Routing and ownership

- The macOS MIME table directs movies and direct audio to a separate AVFoundation helper. CEF handles web pages and embedded browser players. The existing Core Audio path handles parcel music independently. Voice is unchanged.
- The helper opens HTTP and HTTPS sources through AVPlayer. It rejects credentials in URLs and restricts external asset references. HTTP support in the new helper is scoped to AVFoundation. Direct playback uses system networking, without a browser session or its cookie store.
- AVPlayer owns the playback clock. Volume starts muted until the media is ready. Audio-only streams publish time without updating a texture. Video uses AVPlayerItemVideoOutput, BGRA conversion, scaling and vertical reflection. Source and target dimensions are limited to 4096 per side.
- The helper retains one decoder frame for paused resize. The viewer acknowledges each shared frame after copying into Metal-owned storage. It returns stale frames without displaying them. Load, seek and stop advance the request generation. Explicit navigation allows a retry after failure.
- Unsupported media and unavailable sources have different viewer notifications. Neither includes the source URL. There is no codec fallback. Packaging checks require the native host and CEF and reject VLC components.

## Local verification

The Release build at `d3478666da` (70351) passed the three focused suites, ARM64 inspection, signature and packaged-source validation. The tooling suite ran 317 tests with one optional fixture skipped. The graphics audit found no blockers. Public release verification uses the merge revision.

Use the normal build prerequisites, Python llsd and ffmpeg with H.264, AAC and MP3 encoders. The encoder supplies silent test fixtures only.

```sh
export AL_METAL_MODE=tests AL_METAL_CONFIG=Release
export AL_METAL_CHANNEL='Rezium Viewer Native Media'
tools/metal/doctor.sh
tools/metal/build.sh configure
tools/metal/build.sh build --target llplugin_shutdown_handshake_contract_test almedia_zoom_tests llaudio_coreaudio_tests media_video_roundtrip alchemy-bin
tools/metal/build.sh test -R '^(media/avfoundation_playback|llplugin/shutdown_handshake_contract|newview/media_zoom)'
tools/metal/verify_app.sh 'build-Darwin-ninja-os-arm64-tests/newview/Release/Rezium Viewer Native Media.app'
```

- The packaged helper test uses loopback HTTP. It checks frame orientation, RGB channels, the moving bar against the player clock, pause, seek, loop, stop, restart, hidden surfaces, resizing, stale acknowledgments, replacement, cancellation, audio-only MP3, invalid inputs, segment removal and exit. The real media parent recovers from malformed data and uploads two frames for Metal readback. The preview's paused-resize and format-aware readback corrections remain covered.
- On the M1 Max test host, additional local samples produced frames for H.264, HEVC, MOV, HLS, MPEG and Motion JPEG AVI. Playback time advanced for MP3, AAC, PCM, Vorbis and Opus, including an extensionless HTTP MP3 station without a content length. The independent parcel-music loopback tests passed 271 assertions across 14 cases.
- The RTSP scheme, WMV, both FLV samples, MPEG-4 Part 2 AVI and an empty MIDI fixture produced the unsupported result. The AVI initially stalled. Checking for a decodable video track now rejects that sample promptly. HTTP 404 produced the unavailable result. These samples do not establish format-wide support across macOS versions.
- In-world permission flow, notification appearance, audible sync, simultaneous surfaces, rotated and HDR content, protected or authenticated streams and logout still need owner review. No performance claim or live club playback claim.
