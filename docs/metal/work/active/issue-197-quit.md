# Application Quit at login

[Issue 197](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/197) · Base 3abcb1b55f · PPD-877 and PPD-878

Scope is LLWindowSDL event dispatch. Preserve normal user confirmation, cleanup and last-window suppression. Check Dock Quit through process exit. The separate audio symptom requires observation without concurrent compiles. Keep the existing profile and app unchanged.

## 2026-12-27 · Paused for owner restart and OS update

Combined candidate [70369](issue-196-login.md) at f1c07914d1, issue-only code 621399c9d2. The Games category and LSSupportsGameMode=true are identical to origin/main. The owner requires Game Mode, native fullscreen and normal audio. Idle login pacing is limited to 60 Hz. In-world timing is unchanged. Pacing did not resolve PPD-878.

The existing Text Review viewer log was scanned from startup and followed from 11:38:26 UTC through normal exit at 11:49:09. No live coverage before attach. Sampling coincided with a temporary stall. Missing crash settings, review channel, HTTP summary and logout marker warnings recorded. Isolated runs had exact-path preflight, continuous log review through process absence, native Metal and actual PNJ2K 0.3.0 floating-point decode. Clean-profile settings, cache, proxy and favorites warnings, quit alerts, HTTP summary and logout marker warnings retained. The modal stack warning persisted on Quit and a pre-login asset request lacked a capability on cancel. No claim these are resolved. 70365 and both 70369 audio checks used the isolated session helper to close, with normal shutdown markers. Raw logs remain private.

After update, verify sw_vers and compare a blank seven-second AppKit fullscreen control against 70369 with normal FAudio and Game Mode enabled, Music playing, no concurrent builds. Compare WindowServer FullscreenGameMode transitions and Core Audio client timeouts with owner listening. Confirm Dock Quit, cancellation and repeated Quit on the final candidate. No automated acceptance or publication.

## 2026-12-27 · Game Mode cycle on macOS 27.3.1 (26C91)

Reused the signed 70369 copy from f1c07914d1 with an isolated login, continuous log watch, preflight, native Metal, PNJ2K 0.3.0 and FAudio 26.10 at 48 kHz. Window was 3456×2168 in fullscreen. Core Audio logged 270 overloads in total before the cycle, including 264 in the first uninterrupted 58.7 seconds. There were none in the 6.26 seconds off. The owner operated Game Overlay manually after automated access timed out. The OS reported on again at 12:34:54.893 UTC and the owner confirmed normal playback. There were no overloads during the following minute. Post-update log messages truncate the client field, so counts refer to system Core Audio events. The [reported workaround](https://www.reddit.com/r/MacOS/comments/1o00a22/distorted_pops_on_apple_music_while_gaming/) uses [Apple’s Game Overlay controls](https://support.apple.com/en-us/105118). The app configuration remains unchanged. Check re-entry and relaunch before drawing conclusions about persistence.

## 2026-12-27 · Owner paused audio investigation

The owner requested the original automatic Game Mode behavior and a return to login work. [70384](issue-196-login.md) retains the source Info-AlchemySDL.plist from main. The signed review copy declares public.app-category.games and LSSupportsGameMode=true. No forced toggle, audio override or system setting change. Resume audio investigation only at owner request. This is not a resolution claim.

After the update 70382 produced a single visible Quit confirmation for two userQuit entries. It reached normal shutdown and process absence. The existing stopModal warning remained. 70383 was closed via the isolated viewer helper with shutdown marker and verified process absence. Both had exact preflight and continuous log watch. Favorites, HTTP summary and unopened logout marker warnings retained. Actual Dock Quit remains unverified.
