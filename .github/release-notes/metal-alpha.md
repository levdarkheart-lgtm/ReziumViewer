**Rezium Viewer** is an independent Second Life viewer for Apple silicon
on **macOS 26 or later**. It uses native Metal rendering.

## Native media playback

Rezium Viewer now uses Apple's AVFoundation for direct video and audio
streams. VLC is no longer bundled. Parcel music continues to use Core Audio,
and web pages and embedded players still use the Chromium browser.

Some older media may stop playing, including RTSP streams, WMV, FLV, MIDI
and some AVI files. The viewer now distinguishes unsupported media from a
stream it could not reach. If you manage a parcel, try H.264 video with AAC
audio in an MP4 file or an MP3 radio stream over HTTP or HTTPS.

## Upgrading from Alchemy Metal

Look for the blue and silver cube in Applications and the Dock. This is the
same project previously distributed as Alchemy Metal. Your existing settings
and saved logins use the same local profile. Quit the old viewer before
opening Rezium Viewer.

Find downloads, source code and issue reports in the
[ReziumViewer repository](https://github.com/levdarkheart-lgtm/ReziumViewer).

## Installation

Download the ARM64 application ZIP, extract it and copy the app to Applications.
The release also includes a SHA-256 checksum and build provenance. The preview
uses an ad-hoc signature. Developer ID signing and notarization are unavailable
for this package.

Frame interpolation remains an opt-in experiment for supported configurations
on macOS 27 or later. Standard rendering and SDR output remain the defaults.
