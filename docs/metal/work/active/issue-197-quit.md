# Application Quit at login

[Issue 197](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/197) · Base 3abcb1b55f · PPD-877 and PPD-878

Scope is LLWindowSDL event dispatch. Preserve normal user confirmation, cleanup and last-window suppression. Check Dock Quit through process exit. The separate audio symptom requires observation without concurrent compiles. Keep the existing profile and app unchanged.

## 2026-12-27 · Paused for owner restart and OS update

Combined candidate [70369](issue-196-login.md) at f1c07914d1, issue-only code 621399c9d2. The Games category and LSSupportsGameMode=true are identical to origin/main. The owner requires Game Mode, native fullscreen and normal audio. Idle login pacing is limited to 60 Hz. In-world timing is unchanged. Pacing did not resolve PPD-878.

The existing Text Review viewer log was scanned from startup and followed from 11:38:26 UTC through normal exit at 11:49:09. No live coverage before attach. Sampling coincided with a temporary stall. Missing crash settings, review channel, HTTP summary and logout marker warnings recorded. Isolated runs had exact-path preflight, continuous log review through process absence, native Metal and actual PNJ2K 0.3.0 floating-point decode. Clean-profile settings, cache, proxy and favorites warnings, quit alerts, HTTP summary and logout marker warnings retained. The modal stack warning persisted on Quit and a pre-login asset request lacked a capability on cancel. No claim these are resolved. 70365 and both 70369 audio checks used the isolated session helper to close, with normal shutdown markers. Raw logs remain private.

After update, verify sw_vers and compare a blank seven-second AppKit fullscreen control against 70369 with normal FAudio and Game Mode enabled, Music playing, no concurrent builds. Compare WindowServer FullscreenGameMode transitions and Core Audio client timeouts with owner listening. Confirm Dock Quit, cancellation and repeated Quit on the final candidate. No automated acceptance or publication.
