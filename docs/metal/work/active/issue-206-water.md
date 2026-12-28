# Water surface readiness during teleport

[Issue 206](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/206) investigates PPD-900. From origin/main 55b890b790b5251305f61184f96f527812f0c5bc, the isolated branch fast-forwarded to c1c02bedf0a5cd7e7b7bdaca025079760a139a64 to preserve the [70511 review](issue-205-build-tools.md) with its earlier Metal work.

## Reproduction on 28 December 2026

On M1 Max, macOS 27.3.1 and Xcode 27.3, the owner started at Home and travelled to the same private destination. Source 373a4292cb520e41e65499e0164610d94135a925 ran with Spatial, HDR and interpolation. A warm revisit could succeed. Exclude an earlier 60-second external sample timeout, which coincided exactly with a process pause and produced no sample. The fresh process used built-in asynchronous telemetry and warning records only. Executable SHA-256 833c7ed99d1a8a8c3db1e6a2dbbf3bbdd0f347998bd9e07abc5d1ed09b2ce47a. Both startup and actual pixel decode confirmed PNJ2K 0.3.0. The watcher started from byte zero, saw Goodbye and lost process identity during exit. The process was absent and the retained stream matched the entire final log byte for byte.

During the owner-confirmed stall the last valid world was 1205. All UI inputs from 1206 to 1316 used 1205. Frames 1317 to 1361 used the cleared backing. World output resumed at 1362 after 9.62852 seconds. Each UI input record is present. The interval contains 179 app iterations, 3770 observed successful command completions and 21 missing telemetry sequence numbers. No scanout inference. The main and ordinary probe warnings reached 100 rejections at pipeline.cpp line 8590. The later retention observer reported missing opaque post-processing after resetCompleteness erased the original rejection. Build 70315 at 7d8fb726fe7cfc80848d34feb62e883f27b07c97 also showed this guard at line 8594. The decode queue rose from zero to 1341 waiting but queue length does not identify a failed input. Private telemetry extract SHA-256 7d0b75d4620d0d41551724b8c28b6fdb28a67e909f6f12c75441e0405cfef52d.

## Scope and acceptance

Identify the first rejected input before the world draw is encoded. Trace LLSettingsVOWater, LLDrawPoolWater, ALWaterSurface and LLPipeline through the UI source. Preserve water rendering, blending, waves, haze, reflections, refraction, per-view validity, resource leases and all existing completeness checks. Keep diagnostics private and out of the shipping build. Exercise the failure and controls in focused tests and the physical Metal suite. Owner review requires a cold-process visit and a repeat visit.
