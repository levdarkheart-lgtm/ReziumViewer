# Water surface readiness during teleport

[Issue 206](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/206) investigates PPD-900. From origin/main 55b890b790b5251305f61184f96f527812f0c5bc, the isolated branch fast-forwarded to c1c02bedf0a5cd7e7b7bdaca025079760a139a64 to preserve the [70511 review](issue-205-build-tools.md) with its earlier Metal work.

## Reproduction on 28 December 2026

On M1 Max, macOS 27.3.1 and Xcode 27.3, the owner started at Home and travelled to the same private destination. Source 373a4292cb520e41e65499e0164610d94135a925 ran with Spatial, HDR and interpolation. A warm revisit could succeed. Exclude an earlier 60-second external sample timeout, which coincided exactly with a process pause and produced no sample. The fresh process used built-in asynchronous telemetry and warning records only. Executable SHA-256 833c7ed99d1a8a8c3db1e6a2dbbf3bbdd0f347998bd9e07abc5d1ed09b2ce47a. Both startup and actual pixel decode confirmed PNJ2K 0.3.0. The watcher started from byte zero, saw Goodbye and lost process identity during exit. The process was absent and the retained stream matched the entire final log byte for byte.

During the owner-confirmed stall the last valid world was 1205. All UI inputs from 1206 to 1316 used 1205. Frames 1317 to 1361 used the cleared backing. World output resumed at 1362 after 9.62852 seconds. Each UI input record is present. The interval contains 179 app iterations, 3770 observed successful command completions and 21 missing telemetry sequence numbers. No scanout inference. The main and ordinary probe warnings reached 100 rejections at pipeline.cpp line 8590. The later retention observer reported missing opaque post-processing after resetCompleteness erased the original rejection. Build 70315 at 7d8fb726fe7cfc80848d34feb62e883f27b07c97 also showed this guard at line 8594. The decode queue rose from zero to 1341 waiting but queue length does not identify a failed input. Private telemetry extract SHA-256 7d0b75d4620d0d41551724b8c28b6fdb28a67e909f6f12c75441e0405cfef52d.

## Scope and acceptance

Identify the first rejected input before the world draw is encoded. Trace LLSettingsVOWater, LLDrawPoolWater, ALWaterSurface and LLPipeline through the UI source. Preserve water rendering, blending, waves, haze, reflections, refraction, per-view validity, resource leases and all existing completeness checks. Keep diagnostics private and out of the shipping build. Exercise the failure and controls in focused tests and the physical Metal suite. Owner review requires a cold-process visit and a repeat visit.

## Water inputs and the repair

The last good world, sustained water rejection in both views and first new output localize the failure to CPU preparation of water before native drawing. No failing encoded water draw exists to profile in that interval. Build 70511 uses the same rejection line for several conditions. The following defect can reproduce that specific failure. Identifying the precise failed input on the original trip remains an inference.

- `LLSettingsVOWater::updateSettings` asks the pool for normal textures. A fetched handle can be non-null while its native Metal image is unavailable. The old pool replaced both handles immediately. Even a zero-weight incoming map could then fail preparation. Both view paths could submit an empty water surface, invalidate the world transaction and leave the UI with the previous image.
- In `lldrawpoolwater.{cpp,h}` the pool keeps requests separate from the selected inputs. `alwatersurface.cpp` prepares the pair once before calculating the wave displacement bounds. `alrender/alwaternormalpair.h` selects both resident endpoints with the authored blend, a single ready endpoint, or the previous usable pair with its own blend. Selection is reevaluated every water field update. A new request between views waits for the next field update.
- If there is no previous usable map, the pool can use the actual default normal already requested by `LLViewerTextureList::doPrefetchImages` if resident. If none are available, completeness still fails. Requested images continue accruing texture demand and can provide original pixels for height and mean computation. No permanent boost, new decoder, resource pin, texture copy or GPU wait. All retained handles are owned. Eviction and native validity are checked again.
- Wave bounds, map statistics, reflection views and the main water draw consume the same selection. Destination detail can appear after the scene starts moving. No water pass omitted, no scene replay added and no change to shadows, tessellation, HDR, refraction, filtering, resolution, numerical thresholds or shaders.
- The ordinary Water log summarizes consecutive waits of two or more field updates once at recovery. It counts updates with pending maps and how many had no usable map. This lets support distinguish a warm cache hit from an actual multi-update texture delay. It contains no location or asset identifiers and does not claim presentation. An absent summary does not prove a cache hit if the wait never ends. Private per-input tracing and injected test code remain outside the application.

## Local review build

Branch `codex/issue-206-water`. Implementation 8e4168aab59275af05abfbf0bad47e15f3920edb, then 7346a0131ca3221bb577e9f3ab6f4d19df4a1466 with recovery reporting and a native publication test. Local build 26.4.0.70515, `build-Darwin-ninja-os-arm64-tests/newview/Release/Rezium Viewer.app`. Executable SHA-256 `5e67362afcf86d51418a2ab3392b852a6f130938d73df58ab899de0382c6424c`. Built-in library `724a684c52e9d39f713667fa42fd1bb30f0c05f69a1908a2e77cc9473d615938` matches 70511 byte for byte. Same preview identity. No installation, settings edit, cache clearing, remote branch, tag or release.

- `tools/metal/doctor.sh` succeeded. The dependency bootstrap rejected nine jobs. `AL_METAL_JOBS=4 tools/metal/bootstrap_native.sh` succeeded. With `AL_METAL_MODE=tests AL_METAL_JOBS=9`, `tools/metal/build.sh configure`, `tools/metal/build.sh build --target alchemy-bin` and `tools/metal/build.sh build --target alrender_tests alworldretentioninputs_test almetal_tests llrender_tests` exited 0. Existing SDK deprecation, Catch2 attribution and duplicate library warnings remain.
- `tools/metal/verify_app.sh "$A"` checked 12 arm64 slices. `codesign --verify --deep --strict "$A"` passed for the local ad hoc signature. `tools/metal/verify_release.py` with the source SHA, receipt and verifier-only label 26.4.0.70515-alpha1 passed. PNJ2K 0.3.0 ABI7 at 79ea20a8f5e14b0086538a2f9615972b3724b388 is required. All 241 Studio and tools layout resources compared byte for byte. This is static verification. Check decoder identity in the next live log.
- Private evidence is under `artifacts/metal/issue-206`. The 70511 private diagnostic relink first encountered a precompiled header mismatch. Relinking with its original build tree and verifying the bundle succeeded. That copy was never launched. No external sampler was attempted again.

## Verification

A private C++20 AddressSanitizer and UndefinedBehaviorSanitizer harness extracted the before and after binding code, the 70515 request and preparation functions, and the unchanged pipeline rejection gate. Texture, environment and GPU handles were controlled test doubles. Each test deliberately withheld the first, second or both images for 156 updates between ready controls. Main and direct reflection checks went from 156 rejections to zero for each injection. A published replacement restored the exact requested blend. Absent normals, an invalid cell map or a wrong draw count still rejected. The default resident map, missing asset, absent initial map and wait summary controls passed. This is deterministic injection, independent of the timing of the owner visit.

Physical Metal runs used `MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1 tools/metal/build.sh test --parallel 1` with focused CTest filters. The three directly affected groups passed all 1,273 assertions in nine cases on 70515.

| Group | Proof |
| --- | --- |
| alrender_tests/alwaternormalpair_test | 528 assertions cover both arrival orders, retention, blend weights, rapid replacement, eviction and release. |
| llrender_tests/alnative_texture_publication_test | 60 assertions include a real staged Metal upload, cancellation, retry, consistent selection between views, readback and lease survival after withdrawal. |
| almetal_tests/almetal_water_normal_filter_test | 685 assertions include changing the refraction background during a wait. The result differs from the frozen world and bare background, and matches an explicit water draw exactly. It matches the target and the two-map blend after publication in HDR and SDR with both depth conventions. |

On 70514 all 25 selected Metal groups passed. The wider command exited 1 with 44 of 45 groups passing. The one failure was the sky test recorded as PPD-917. At origin/main 55b890b790 the unchanged test expects a symbol retired in 24de2b2e99. The current shader indexes a buffer by runtime count. No assertion was removed.

On 70515 the expanded command exited 1 with 56 of 57 groups passing and none skipped. All 28 almetal groups, nine llrender groups and four viewer retention checks passed. Fifteen of sixteen alrender groups passed. Only PPD-917 failed again. The temporal water report measured zero static input and generated threshold mismatches, 520 generated region transitions, zero same-phase HDR difference and a nonzero normal animation difference. This was a targeted run. The manual presentation cases and the entire release suite were not run.

```sh
export AL_METAL_MODE=tests MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1
tools/metal/build.sh test --parallel 1 -R '^alrender_tests/|^llrender_tests/(alnative_(generation_leases_metal|texture_publication|ui_texture_binding)_test|alimagegl_metal_test|llimagegl_test|altexture.*_test|alpipeline_(hero_capture_readiness|buffer_publication_metal)_test)$|^newview/world_retention_inputs_|^almetal_tests/almetal_(gpu_test|hdr_finite_test|spatial_hdr_test|alpha_contact_fog_test|.*water.*|.*probe.*|hero_overwrite_test|ssr_.*|temporal_history_test|ui_submission_transaction_test|submission_owner_test|world_(resources|inputs|source_owner)_test)$'
```

`python3 tools/metal/audit_gl.py --mode strict` exited 0 with 3,706 files, zero blocking items and zero scan errors. Harness validation initially required a Markdown evidence link and rejected a source line anchor in the PPD-917 record. After correcting that reference, `python3 tools/metal/validate_harness.py`, `python3 tools/metal/audit_production.py --base origin/main` and `git diff --check origin/main` passed. No shipping source changes after 7346a0131c.

## Owner review pending

Live review on 70515 is **not_run**. Start a fresh process with the normal cache, Home, the same Spatial, HDR and interpolation settings and a continuous session log watch. Verify the app, actual decoder and frame source. Travel once to the same destination, watch for movement throughout arrival, wait at least 20 seconds, then return Home and repeat in the same process. Check water detail, reflections and the transition to the destination environment. Correlate any normal wait summary and first water rejection with the main output and UI source sequence if built-in telemetry is active. If the pause recurs, obtain a private per-input trace before changing other rendering paths. Keep PPD-900 open for owner verification.
