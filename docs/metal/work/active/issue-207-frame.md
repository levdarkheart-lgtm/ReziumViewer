# Dense views and arrival latency

[Issue 207](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/207), part of [175](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/175). The isolated branch started at origin/main 55b890b790b5251305f61184f96f527812f0c5bc and fast-forwarded through 904d6c753602be46aeb626ba63c4c8cdca5d3655, preserving prior review builds. The [70515 evidence](issue-206-water.md) covers a fresh process, a successful owner teleport without freezing, a slow view and its turned control. No location or account data in the ledger.

- PPD-918 investigates shadow traversal and submission, dynamic mirror updates, point and projector lighting and realized presentation with interpolation. Preserve all supported features, reconstruction, complete views, ordering, animation, lighting, resource generations and presentation boundaries. Retain the guards in PPD-492, 841, 842, 845, 855 and 861.
- PPD-919 investigates startup and teleport texture service. Preserve ordinary progress, decode policy, native budget, cancellation, publication age, ordering requirements and output quality. Do not remove the PPD-900 readiness repair.
- Before a change, isolate redundant work from necessary scene content. Verify equivalence, regressions, CPU and real Metal results. Use the same owner scene, settings and control after the change before any speedup claim.

## 70515 investigation on 28 December 2026

The complete viewer log matched the private byte-zero watcher copy through normal Quit at 19:36 UTC. The watcher recorded 10,177 lines, 219 warnings, no errors or fatal/crash indication, and process exit. Four Metal warning lines came from LLHeroProbeManager::generateRadiance. The current update had completed and the owner existed. Publication also requires the matching complete six-face cube. The first successful publication was logged at 19:17:52 and later trace data includes publication commands. No filter failure or rejected face was logged. Individual warm-up causes remain unproved. The 22 texture aborts at LLTextureFetchWorker::doWork after failed retrieval were separate from decoded upload backlog. No asset-level proof connects them to the normal pair. No blanket waiver of other session warnings.

Two later owner-authorized Metal System Trace intervals supplement the earlier [foreground camera comparison](issue-206-water.md). Instruments first had an interrupted save following a recorder status mismatch. That result was unusable. The shorter retry exceeded the finalization timer. Importing the saved trace data using xctrace import recovered the first interval below. The second finalized normally with a longer deadline. No third-party data or raw recordings are attached. Both targeted the verified 70515 PID. Time Profiler samples were resolved against the exact executable using a load address inferred from the recurring SDL iteration, LLAppViewer::frame and doFrame call chain. Treat sample counts as attribution clues.

| UTC range | First capture | Mirror active |
| --- | ---: | ---: |
| Interval | 19:30:26.507–30.555 | 19:35:45.372–50.450 |
| Main post command buffers | 39 | 27 |
| Hero face G-buffer encoders | 0 | 18 |
| Union of active GPU intervals per main encoder | 55.56 ms | 72.56 ms |
| Combined main base, sky, point and projector encoder | 8.42 ms | 29.58 ms |
| Streamed shadow encoder | 9.08 ms | 8.26 ms |
| Main-thread stacks including sun shadow generation | 1,343 / 3,090 | 2,214 / 4,187 |

The exported target GPU intervals use the union of active top-level ranges, including overlapping channels only once. Labels can cover fused passes. Do not sum rows, infer a per-light cost, or attribute the difference solely to the mirror. Boundary frames may be partial. The first capture had no hero faces despite the requested slow view. Neither capture is the earlier matched comparison. Private exports include submissions, encoder timeline, GPU intervals, CPU samples and display swaps. The short high-detail viewer telemetry window had already ended.

- In the earlier held views the slow direction had 684,442 capacity evictions across 300 frame IDs, compared with 334,331 across 325 after turning. All 31 slow cache samples hit the 8,192-entry ceiling. Neither interval added any byte-only or combined capacity rejections. Snapshot counters at 19:35:39 and 19:35:55 show 73,955 additional material buffers and 381,128 additional capacity evictions. Material table creation accounted for 201 of 308 innermost resolved viewer buffer-creation samples in the second trace. Shadow submission repeatedly declared the same backing on geometry attributes and on the padded coverage texture slots.
- In the slow interval 198 of 314 UI-source gaps exceeded 98 ms, compared with 69 of 337 after turning. These are proxies, not individual MetalFX inputs or display timestamps. A true half interval over 49 ms cannot fit a 1 ms native lead and the existing 50 ms hold after real-copy completion. The previous path could replay UI and seek a drawable even when that opportunity was mathematically impossible. No speedup or scanout improvement is inferred from this count.

## Local review implementation

Source 3e5359ef96b418faf21a8158916196c95f5f3ce2, preview 26.4.0.70519. No setting, shader, feature, cadence, reconstruction or resolution change.

- Give sources actually touched after publication one subsequent traversal under entry-only pressure. Keep byte pressure, age, mutation, reentrancy, lifetime and the 8,192-entry cap. Preserve small immutable native uniform tables across adjacent viewer frames in the existing device cache. Exact mapped-byte comparison remains mandatory. Only tables of at most 4 KiB qualify and the 4,096 existing slots limit retained table contents to 16 MiB, excluding driver overhead. Standalone use stays weak. Overflow publishes normally. No texture, geometry, scene or CPU copy is pinned by this table cache.
- Reuse command declarations across repeated geometry and texture bindings within a pass only when owner registry, command, pass epoch, allocation, generation and access all match. Retain every native binding and the first write. Both the main and hero-probe paths use these owners. Preserve all shadow views, visibility boundaries, dynamic content, requested face cadence and six-face publication.
- Intersect point and projector scissor boxes with projected sphere tangents from the actual certified receiver inverse, with outward floating-point and pixel padding. Preserve the existing bounds for uncertain cases. Keep native lamp order, distances, cookies, shadows, saturation and complete batches. Set the pipeline once per point run and rebind slot 1 only when the light count changes.
- In the deferred path ingest every eligible MetalFX history pair as before. Omit only the replay and optional copy of an impossible midpoint. Retain actual delta, lead, hold cap, content and native tail tests. Direct presentation stays unchanged. Remaining costs include FX history processing and rendering every real view.
- Give up to two already decoded, missing water endpoints a turn immediately behind the existing FIFO head. The prefix must drain before another grant. Preserve age, bytes, upload admission, retries, pressure, worker retirement, raw-image requests and fallback to resident water from PPD-900. Recovery counters distinguish fetching, queued and promoted observations. Two endpoints may be in different stages in one update. No asset IDs are logged. This addresses decoded waiting only. It cannot accelerate a network response. The backlog was empty during the sustained low FPS.

## Validation

M1 Max, 64 GB, macOS 27.3.1, Xcode 27.3. The native doctor passed. AL_METAL_JOBS=4 tools/metal/bootstrap_native.sh succeeded. In AL_METAL_MODE=tests the pre-change configure and seven-job build passed. With AL_METAL_JOBS=9 the implementation passed tools/metal/build.sh configure, build --target alchemy-bin and build --target almetal_tests llrender_tests alrender_tests llcommon_tests alworldretentioninputs_test. Duplicate library linker warnings remained.

The build tree is build-Darwin-ninja-os-arm64-tests/newview/Release/Rezium Viewer.app in the isolated worktree. Bundle ID io.github.levdarkheart-lgtm.rezium-viewer.preview. Executable UUID D32FBC8C-DCBF-32E1-9E6F-8B031AB239EA, SHA-256 38e6cdd6f7e7b17e09d6e9542f557efcbda9dee20a12a6f89394d5586b68fa87. Built-in metallib 724a684c52e9d39f713667fa42fd1bb30f0c05f69a1908a2e77cc9473d615938 matches the prior bundle byte for byte. No adjacent dSYM. tools/metal/verify_app.sh checked 12 arm64 slices. codesign --verify --deep --strict passed ad hoc. tools/metal/verify_release.py passed with the source SHA, pinned PNJ2K receipt and verifier-only tag 26.4.0.70519-alpha1. All 241 checked Studio and layout resources match. No signing for distribution, notarization or release.

A private AddressSanitizer and UndefinedBehaviorSanitizer driver used the production light helper, LLMatrix4a, water queue helper and LLPointer. With 100,000 synthetic matrices and spheres, all 7,038,536 visible sample points stayed covered. 92,951 input full-screen rectangles narrowed. A 3,537-item queue drained with 2,357 forced promotions in the continuous-contention case and all reference counts returned to zero. This exercises bounds and ownership, not frame rate. The strict graphics audit scanned 3,706 files, zero blocking or scan errors.

## Corrections after the first build

70519 is superseded. The first 86 CTest groups ran serially with MTL_DEBUG_LAYER=1 and MTL_SHADER_VALIDATION=1. The run exited 1 in 560.42 seconds with 84 passes, two failures and no skips. All comparisons against the unbounded GPU light draws passed. Two corrections were required.

- The new CPU geometry test converted a point on the edge of a full viewport to a tiny negative pixel coordinate. The first private change divided back to NDC, which still rounded incorrectly at +1. The final assertion cross-multiplies against exact integer edges. All 458 assertions passed in the isolated rerun. No tolerance, production scissor or pixel oracle changed.
- Both motion branches of the existing 160 ms late-snapshot case require access to the completed generated texture. The first change withdrew access for every deferred producer. Keep the existing composited-image contract intact. Only the unfinished ordered UI replay path may withhold an impossible midpoint after FX encoding. Add a real GPU case for the withheld replay and immediate next 20 ms source. The original 160 ms assertions remain.

A separate private comparison compiled the actual previous and revised working-set implementations with the same native publication object. Each of 32 frames visits the same 8,192 producers twice. The rotating-prefix workload first visits a rotating group of 2,048 additional producers from the second frame onward. The replacement workload changes the entire view halfway through. Checksums, resource limits and packet contents matched in every arm. These counts describe the synthetic traversal only.

| Workload | Prior publications | 70519 | Revised |
| --- | ---: | ---: | ---: |
| Rotating prefix, 587,776 calls | 204,800 | 71,680 | 83,968 |
| Stable at capacity, 524,288 calls | 8,192 | 8,192 | 8,192 |
| Entire view replaced, 524,288 calls | 16,384 | 32,768 | 16,384 |

The initial protection doubled publications during replacement. Requiring observed entry overflow alone restored the replacement control but also returned the rotating prefix to 204,800 publications. The revised policy requires actual entry overflow and protects the prior scan until the first hit when there were hits the previous frame. After a hit, single-use residents are eligible again. This reduced capacity evictions in the rotating case from 69,632 to 10,240. Stale entries remain eligible after a one-frame grace, so a camera cut directly out of an overloaded view can still incur an extra traversal. The new persistent tests cover rollover, pressure and changing scan order. All 5,505 assertions in 29 working-set cases passed in the isolated rerun.

## 70520 candidate

On the intermediate 70519 test rebuild, all 24 added and repeated groups passed including the corrected CPU edge oracle, rendered direct and shadowed light checks, EDR, projection, publication and source recipe cases. This run did not include the unresolved FX case.

The second product commit b6588005de2579402fcbcc0ae5c84de06f1fb014 includes the overflow protection, composited snapshot correction, new replay case and NDC oracle. The canonical configure, app and test builds above passed again. Preview 26.4.0.70520 has executable UUID F5B388B3-E57C-3983-B1D9-4C976FD534FE, SHA-256 3cb308c85fb7d19df474853f7a819854af81bb4b80f384002d3101be4341d03e, unchanged metallib. The source and dependency checks passed with the verifier-only tag 26.4.0.70520-alpha1. Both the built app and the standalone review copy at artifacts/metal/issue-207/final/review-70520/Rezium Viewer.app passed 12-slice and ad hoc signature checks. Compared 7,754 file hashes and symlink targets, all identical. No new viewer process or account connection. The app preserves the owner's installed copy and settings.

The new replay test initially seeded the composited UI descriptor, then switched to ordered UI for its long interval. This starts fresh native history, so generated and withheld counters were both zero. The original composited case passed. The fixture correction supplies ordered UI and spatial disposition on both seeds and following packets. It preserves the counter, timing, real-copy, generated-copy and next-frame assertions.

For owner verification, launch only the 70520 review copy with the same normal profile and a log watcher from startup to Quit. Verify runtime PNJ2K identity. Start at Home and repeat cold and warm visits. Record water recovery, backlogs and fresh world output. After settling, keep the same foreground display, Spatial input, output size, HDR, lighting, mirror, motion and interpolation settings. Hold each earlier view for at least 300 fresh frames. Compare actual displayed real and generated frames, source evictions, material retention, CPU shadow costs, mirror cadence, shaded area, scene appearance and any new warnings. An in-world comparison, owner acceptance, issue publication and release remain outstanding.

## Local check results

70520 initially passed 87 of 88 focused groups, exit 1, with the new ordered UI seed mismatch as the only failure. After the test-only change 5d9dde9e4ad85439c30b61c24bfa12351e168753, the canonical almetal_tests rebuild and 12-group rerun passed, exit 0. Across the two JUnit reports all 88 distinct groups now have passing results and none were skipped. 63 groups reported Metal API and shader validation enabled. The native light rectangle group passed 6,219 assertions in nine cases with the original zero-difference pixel checks. Interpolation pressure passed 4,796 assertions in six cases. Material publication passed 2,949 in eight. Working-set residency passed 5,505 in 29. This is targeted coverage. Standalone physical scanout, manual and combined-pending groups and an exhaustive product suite were outside this run.

Reproduction filters in run order, with AL_METAL_MODE=tests, MTL_DEBUG_LAYER=1 and MTL_SHADER_VALIDATION=1. Each run also wrote private JUnit evidence using --output-junit. The extra target almetal_presented_fps_tests was built before the second run.

```sh
tools/metal/build.sh test --parallel 1 -R '^llcommon_tests/alnative(sourceworkingset|publication|framebudget)_test$|^alrender_tests/al(spotshadowcache|water.*)_test$|^llrender_tests/(allight_screen_rect_native_test|alnative_(generation_leases_metal|texture_publication|ui_texture_binding)_test|alimagegl_metal_test|llimagegl_test|altexture.*_test|alpipeline_(hero_capture_readiness|buffer_publication_metal|shadow_.*)_test|alshadow_.*test)$|^newview/world_retention_inputs_|^almetal_tests/almetal_(gpu_test|hdr_finite_test|spatial_hdr_test|.*water.*|.*probe.*|hero_overwrite_test|ssr_.*|temporal_.*|ui_submission_transaction_test|submission_owner_test|resource_plan.*|main_lighting_.*|base_lighting_.*|zero_lighting_test|.*shadow.*_test|.*present.*_test|.*interpolat.*_test|world_(material_source|resources|inputs|source_owner)_test)$'
tools/metal/build.sh test --parallel 1 -R '^llrender_tests/(allight_screen_rect_native_test|almetal_buffer_storage_test|alpipeline_(local_light_values|source_cache_lifetime|source_miss_census|source_recipes|shadow_membership)_native|alpipeline_sun_shadow_projection_test)$|^almetal_tests/almetal_(encoder_cache|avatar_resources|completion|edr_(output|grading|quality|reconstruction)|material_sampling|resource_plan|resource_plan_native|main_lighting_renderpass|world_material_source|paired_presentation_policy)_test$|^almetal_presented_fps_tests/almetal_presented_fps_test$|^alrender_tests/alwaternormalpair_test$|^llcommon_tests/alnativesourceworkingset_test$'
tools/metal/build.sh test --parallel 1 -R '^llcommon_tests/alnative(sourceworkingset|publication|framebudget)_test$|^alrender_tests/al(spotshadowcache|water.*)_test$|^llrender_tests/(allight_screen_rect_native_test|almetal_buffer_storage_test|alnative_(generation_leases_metal|texture_publication|ui_texture_binding)_test|alimagegl_metal_test|llimagegl_test|altexture.*_test|alpipeline_(hero_capture_readiness|buffer_publication_metal|shadow_.*|sun_shadow_projection)_test|alpipeline_(local_light_values|source_cache_lifetime|source_miss_census|source_recipes|shadow_membership)_native|alshadow_.*test)$|^newview/world_retention_inputs_|^almetal_presented_fps_tests/almetal_presented_fps_test$|^almetal_tests/almetal_(gpu_test|spatial_hdr_test|water_.*|.*probe.*|hero_overwrite_test|temporal_(history|presentation|orchestration)_test|ui_submission_transaction_test|submission_owner_test|resource_plan.*|main_lighting_.*|base_lighting_.*|zero_lighting_test|.*shadow.*_test|.*present.*_test|.*interpolat.*_test|encoder_cache_test|avatar_resources_test|completion_test|material_sampling_test|world_(material_source|resources|inputs|source_owner)_test)$'
tools/metal/build.sh test --parallel 1 -R '^almetal_tests/almetal_(interpolation_pressure|deferred_presenter|frame_interpolator|paired_presentation_policy|ui_submission_transaction|resource_plan|resource_plan_native|world_material_source|main_lighting_renderpass)_test$|^llrender_tests/allight_screen_rect_native_test$|^llcommon_tests/alnativesourceworkingset_test$|^alrender_tests/alwaternormalpair_test$'
```

The strict graphics audit passed on the final product source. The review executable and shader hashes were rechecked after the tests. The only indra difference after the 70520 build is the ordered UI regression fixture. Investigation records, review app and test evidence stay local. No claim of an owner-observed frame rate improvement.

## 70520 owner retest and trace, 28 December 2026

The owner started the exact 70520 review copy. Its executable and shader hashes matched the review receipts. The verified writer opened the normal profile log. The watcher began at 20:18:43 UTC after scanning from byte zero. The first 155 seconds were covered retrospectively. The full copy matched through normal Quit at 20:45:17 with 4,490 info records, 260 warnings and no logged errors or crash indication. PNJ2K 0.3.0 was identified at startup and in the actual pixel decode. The Spatial path used 2592 by 1626 input and 3456 by 2168 output with EDR and interpolation. Fullscreen and environment were not independently confirmed.

The water pair became ready after 38 field updates with no missing usable map. One queued upload was promoted. Creation backlog reached 4,548 and drained before the camera comparison. The arrival rejected one hero face at pipeline.cpp line 17481 (the shared PBR terrain failure lambda, PPD-125). A complete cube was published in the same second. Operand and warm-up causes remain unresolved. The late outbound disconnect is tracked in [issue 208](issue-208-handoff.md) and its progress display in [issue 200](issue-200-teleport.md). HTTP and material fetch errors also occurred. The matched long-poll timeouts have a reissue handler. No blanket classification of warnings.

Means of the periodic short FPS snapshots follow. Each log line is a recent estimate, so these numbers do not cover every displayed frame. The owner confirmed turning immediately after the recorded interval. Instruments was saving during the turned view. Camera direction and workload differed. No controlled gain over 70515 is established.

| UTC window | Samples | Original FPS | Displayed FPS |
| --- | ---: | ---: | ---: |
| 20:18:27 to 20:19:43, slow | 7 | 11.07 | 13.65 |
| 20:20:16 to 20:20:56, turned | 5 | 13.15 | 20.98 |

The owner authorized one 3 second Metal System Trace. xctrace finalized normally. The container spans 20:19:55.596 to 20:20:00.959. Viewer GPU events span offsets 1.173 to 5.361 s. The command submission, encoder, active GPU, CPU sample, GPU state, surface-swap and completion exports all succeeded. The private timing analysis identified 41 separate main opaque-and-optical post command buffers and 29 hero face G-buffer encoders. The earlier table's main counts also use distinct main post command buffers. The active GPU union divided by 41 is 63.99 ms. The combined main base, sky, point and projector label accounts for 22.70 ms per main. Temporal motion and rejection measured 12.95 ms, streamed shadows 9.07 ms and FX interpolation 8.59 ms. These are overlapping, potentially fused command labels with partial boundary coverage. No unique surface-swap attribution or hardware occupancy claim.

Between successive main post encoder starts, 28 intervals containing a hero encoder had median spacing 95.09 ms and 12 others 66.07 ms. Median viewer GPU active time inside these intervals was 68.02 and 59.13 ms. Streamed shadow CPU encoder intervals without a concurrently recorded active viewer GPU interval had medians 14.14 and 2.35 ms. The first measurement includes worker encoding. This comparison does not isolate a causal mirror cost.

The five recurring SDL and viewer anchors resolved with atos against the exact executable. Sun shadow generation appeared on 2,208 of 4,109 main stacks. Of 1,726 worker stacks with viewer code, 1,328 included renderSpotShadow and 252 included prepareDirect. Of those 252, 66 ended in a resource view constructor, 28 in assignment and 26 in destruction. Material cache publication was the caller for 42 of 180 innermost resolved viewer buffer creation samples. These are running sample counts. They cannot establish mutex wait time or an FPS delta. The shader profile still requires an actual frame.

## Shadow validation and 70524

The validation loop takes one resource view for each distinct backing. Both direct and indirect preparation then copied that vector into a slot, taking another registry lock per backing. A rejected packet also kept partial scratch aliases until some later validation. In the new real-device regression both paths reported 17 aliases instead of 13 after a four-backing packet and prevented the rejected positions backing from changing generation. The old implementation failed six assertions. Local ff51d469134326629bff0c76e2ac01c0355cd1fe transfers the vector to an unleased completed slot, clears old or rejected views on scope exit and reserves direct storage before replacement. The native owners, command declarations, completion boundary and all draws remain unchanged.

Doctor and canonical configure, app and focused test builds passed. The corrected ownership fixture passed, then passed five times with replacement coverage. The 39 focused CTest groups all passed in 104.69 seconds, no skips. Preview 26.4.0.70524 executable c0d67ecb63f5b2a7d95e6bff16803d6fb7076b64bef544f066c948ada0e1ec44 and unchanged metallib passed the 12-slice, deep ad hoc signature and release receipt checks. The review copy matched the build tree. No publication.

The authorized normal-profile 70524 session ran from 20:49:36 through normal Quit at 20:52:51. Actual PNJ2K 0.3.0 decode, executable, source header, writer and byte-identical watcher log checked. 2,690 info records, 165 warnings and no logged errors or crash indication. Two mirror warm-up warnings and texture and material fetch failures remain distinct from the sustained measurement. The teleport started at 20:50:35 and reached arrival at 20:50:37. The water pair recovered after 58 updates, one queued upload promoted, none without a usable map. No inference about the failed outbound handoff from this successful arrival.

- The frame controller remained in waiting_for_disarm. The benchmark requires current direct submission. Queued presentation does not set world_ui_last_submitted_frame. No benchmark or GPU frame file resulted. Keep the failed receipt. This launcher inherited nice 5 from the background shell. The capture hooks and command timing also affect workload. Do not rank builds by this session.
- The independent diagnostics reached their 64 MiB limit with 133 contention drops and 53 budget drops. From 20:51:50 to 20:52:35 the stream had 17 sequence gaps but all 408 consecutive world sources were fresh. Median interval 107.12 ms. 274 of 407 intervals exceeded 98 ms. A true half interval above 49 ms cannot fit a 1 ms scheduling lead and 50 ms hold after real-copy completion. The live status explicitly reported this limitation. At 20:51:53 and 20:52:33 the presented counter differences were 368 real and 20 generated. No change to hold or history.
- Main medians were 305 point lights, 95 projectors and 14,830 shadow batches. Intervals ending with a hero shadow invocation had median spacing 116.64 ms (270), other intervals 81.92 ms (137). Ordinary probe work also varied. All 408 main and 271 hero shadow invocation records were valid and uncancelled. Ordinary probe records included 22 cancellations. 10,020 observed command completions reported success. Across 399 frame IDs, 42 cache samples showed 201,657 capacity evictions. Entry pressure continues. The upload queue had drained. This is diagnostic evidence only.

One ordinary probe CPU span fit completely between each adjacent pair of the 408 fresh world sources. Here the hero shadow invocation is joined by the ending frame. The 20 ms split separates the two observed clusters of ordinary probe time for analysis only. It is not a scheduling control. Overlapping GPU work and waits prevent additive cost estimates. The intervals measure fresh UI world sources, not screen presentation.

| Hero invocation | Ordinary CPU span | Intervals | Median interval ms | Median probe ms | Over 98 ms |
| --- | --- | ---: | ---: | ---: | ---: |
| No | Under 20 ms | 91 | 77.87 | 1.28 | 0 |
| No | At least 20 ms | 46 | 115.26 | 42.71 | 43 |
| Yes | Under 20 ms | 127 | 102.27 | 1.79 | 88 |
| Yes | At least 20 ms | 143 | 135.06 | 42.05 | 143 |

All 274 intervals longer than 98 ms coincide with at least one of the two conditions. Even when neither occurs, median spacing is nearly 78 ms. Separate the cost of the main view from both reflection paths before assessing a remedy.

## Combined review 70534

Product commit 30be44701c545ebb3c994377e9d1c66dfbf6fc68 includes shadow ownership, [teleport progress](issue-200-teleport.md) and [handoff](issue-208-handoff.md) changes. It also includes cc587ba77a for a [one-frame owner cue](../../INSTRUMENTATION.md). The reader is ALMetalFrameCapture::createIfRequested. A diagnostic launcher explicitly supplies the existing mode variable and private capture directory. The caller allows an eligible normal world display under this specific trigger independently of strict current-drawable timing. Normal launches have no controller. Timing, benchmark and automatic modes cannot run with this trigger. A valid marker is required before starting and a distinct eligible display before stopping. The separate five-minute cue expiry, private file validation, no overwrite and terminal-state guards preserve the single-attempt limit.

The canonical tests-mode configure, app and almetal_tests, llrender_tests and alrender_tests builds passed with eight jobs. Preview 26.4.0.70534 has executable UUID 21DF0763-88EB-375E-9737-B6D759841A89 and SHA-256 71f295ee8b83aa34f0f262f526034c09a63c94b5b8784362ce53616f1fa72b1f. Metallib 724a684c52e9d39f713667fa42fd1bb30f0c05f69a1908a2e77cc9473d615938 remains unchanged. The configured and standalone copies passed 12-slice checks, deep strict ad hoc signature and file comparison. The source and PNJ2K receipt check used verifier-only tag 26.4.0.70534-alpha1. The standalone app is under artifacts/metal/issue-207/combined/review-70534 in this worktree. No distribution or upload.

The following combined selection passed all 32 CTest groups in 67.01 seconds with no skips. 24 groups reported Metal API and GPU validation. The separate Studio tests checked 27 cases and 233 layouts, and the standalone sanitizer handoff test passed. The strict graphics boundary audit reported 3,706 files, zero blocking or scan errors. For the device capture fixtures only, validation layers were unset and the two explicit fixture flags were enabled. The owner trigger passed 186 assertions, existing selected and benchmark modes passed 24,843 assertions in four cases and quiet capture passed 216 in two. These tests use synthetic GPU commands, no live content.

```sh
MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1 tools/metal/build.sh test --parallel 1 -R '^almetal_tests/almetal_(frame_capture|shadow_.*|resource_plan.*|completion|encoder_cache|submission_owner|world_material_source|hero_overwrite|main_lighting_renderpass)_test$|^llrender_tests/(alpipeline_(hero_capture_readiness|shadow_.*)_test|alshadow_.*test|alnative_generation_leases_metal_test)$|^alrender_tests/alspotshadowcache_test$|^newview/.*(teleport|studio|metalbenchmark|progress).*'
python3 indra/newview/tests/studio_resources_test.py
python3 indra/newview/tests/teleport_handoff_test.py
for selector in owner-display-gpu frame-capture-gpu quiet-frame-capture-gpu
do
  MTL_CAPTURE_ENABLED=1 ALCHEMY_METAL_RUN_FRAME_CAPTURE_TEST=1 build-Darwin-ninja-os-arm64-tests/almetal/Release/almetal_tests.app/Contents/MacOS/almetal_tests "[$selector]"
done
```

## 70534 owner capture and completed profile

The owner authorized one display interval. Review 70534 started at 21:02:25 UTC with the normal profile, nice 0, explicit log and independent telemetry. The decoder identified itself as PNJ2K 0.3.0 at initialization and first decode. The process held the correct log FD and executable. The watcher recorded 1,738 info rows and 154 warnings, no errors or crash indication. Normal Quit, process exit and byte comparison of the entire 501,445-byte stream passed. Material/texture failures and the transient mirror radiance warning at arrival remain separate from this steady-view issue. The teleport ran from 21:03:11 to 21:03:13 with both simulator finish and movement completion. This does not verify the previous failure or the layout visually.

Last rate before recording was 9.27 original and 9.95 displayed. Capture instrumentation and scene streaming were active. The display cue made one attempt at 725 and stopped at 726. One-frame metadata, 37,254 entries, 16,710,543,693 logical bytes. Start to stop request 4.54 s, stop call 17.27 s. These are capture costs. The independent stream closed with 166,309 records, 116 contention drops, no budget or queue drops. UI source 726 fresh. This interval includes regular probe work and no hero invocation. The main view uses 2592 × 1626, effective scaler 2, output 3456 × 2168.

On macOS 27.3.1 M1 Max Xcode 27.3 reached Frame ready. Summary showed 27 command buffers, 50 render encoders, 6 compute, 75 blit, 19,039 draws and 6 dispatches. Insights showed 9,465 API findings including late vertex buffer allocation, 6.83 GiB memory and 538.26 MiB bandwidth suggestions. These do not identify elapsed GPU costs. The first automatic profile stalled at 85% with the PPD-740 allocation/drain and postprocessing waits in the replay service. Stopped the workload. The owner reopened and completed profiling on the same saved copy. Their Xcode session remains open. Private analysis lives under artifacts/metal/issue-207/combined/live70534 and combined/profiling.

Xcode Performance showed 44.67 ms and a 48.80 ms timeline extent. The following percentages are overlapping profile sample allocations, distinct from elapsed command duration and FPS. The main encoder had 44.672% total with an ALU limiter of 67.00%, texture read limiter of 19.88%, 183,094,400 fragment invocations and 43.28 overdraw. The motion encoder showed 11.890%, 44,226,944 fragment invocations and 10.46 overdraw. These are encoder readings. The isolated draw counter collector was incomplete during inspection. Measurements at different granularities must stay separate.

| Main command | Draws | Profile share | Key bindings |
| --- | ---: | ---: | --- |
| Bounded tile SSR | 1 | 18.68% | 92201, reverse Z, scene history RG11B10Float and R32Float, 324 × 204 nearest bound, 25 iterations and four samples configured |
| Direct probe resolve | 1 | 4.71% | 92203, tile SSR, certified direct walk |
| Sky | 1 | Below display resolution | Ray sky composite |
| Point lights | 299 | 10.42% | 300 lights, 298 bounded, 299 certified depth draws |
| Projectors without shadows | 81 | 6.09% | Specialized fragment |
| Projectors with shadows | 2 | 4.76% | 93458 and 93461, High, 2048 × 2048 raw depth and 128 × 128 cookie |

Static gpudebug inspection of a separate local clone confirmed all 385 draws on cb10/re4. The pass clears and stores RGBA16Float, clears and discards tile-only RGBA32Float, and loads and stores main Depth32Float_Stencil8. The next steps consume the same lighting output and preserve opaque depth before forward work. Xcode shows read-only LessEqual far-side rejection on the sampled point and shadowed projector draws. Preserve derivative-sensitive cookie sampling, reverse-Z history, water and all sample budgets. The base shader is the largest single fragment; the lights together have the greater share.

### PPD-925 spill and coverage review

Of 125 exposed shader rows Xcode reports positive Spilled Bytes on four. Blank entries are unknown, consistent with PPD-343. Follow [Apple's register pressure discussion](https://developer.apple.com/videos/play/tech-talks/10580/) and keep allocated registers distinct from actual spill traffic.

| Fragment | Share | Allocated registers | Spilled bytes |
| --- | ---: | ---: | ---: |
| Object and skin motion | 6.97% | 82 | 32 |
| Legacy glass motion | 1.43% | 228 | 32 |
| Probe single-tap flat above water | 0.07% | 254 | 48 |
| Custom blend pre-water fullbright | 0.00% rounded | 82 | 32 |

The replay command list on cb11/re15 has 1,567 draws. Joined all 1,565 indexed draws with the actual frame data by tracking fragment buffer and offset changes at slots 1 and 13 and reading coverage at byte 448. Of 1,505 general motion draws, 915 are solid unmasked (2,096,284 submitted triangles), 193 masked opaque and 397 forward. 60 additional legacy draws retain lighting-dependent alpha. Two fullscreen draws are separate. Texture alpha is unnecessary on solid surfaces. Retain the original explicit 2e-6 depth test and draw order including near-depth ties. An integrated depth-winner shortcut cannot meet that requirement. Preserve water occlusion, masks and alpha composition. Scope changes to the existing native motion owner, shader and tests.

The combined Python suite ran 322 tests, one opt-in retained-stream skip. Live FPS validation, error-free spill results and owner acceptance remain open. No publication.

## 70536 motion candidate

Source `f6a9561859e92b3f40005e89b513577c7079429c` preserves the 70534 combined lineage. No new controls. The material-independent path handles opaque surfaces without an alpha mask, excluding legacy material mode 2. It shares the transform, previous-pose, depth-match and water-visibility code with the full path. The smaller instance needs no material UV, color, lookup table, diffuse textures, sampler or blend input. In the retained frame the classification removes 29,280 host diffuse setter calls from 915 indexed draws. This counts host calls before any encoder deduplication. No geometry, light, reflection, coverage or sample count changed.

The remaining coverage shaders select a texture handle using constant subscripts in a balanced tree before the original sample. The 8-slot diffuse, normal and specular tables in the shared legacy color and motion helper and both pre-water fullbright owners use the same pattern. Slot limits, derivatives, bias and lighting-dependent alpha remain in the original owners. The tiny above-water probe row is unchanged. Motion is just one part of PPD-918.

### Compiler and device checks

Private generated-input workload on the same M1 Max. Dynamic indexing in the 70534 general motion fragment produced 82 allocated registers and 32 spilled bytes. A forced slot zero gave 79 and 0 but cannot represent the viewer. A two-entry direct prefix retained 82 and 32. The unrolled scan grew to 142 and 304. The balanced selector gave 79 and 0. The final shader source and private fixture source matched byte for byte. Compiled AIR text matched after normalizing source paths, file name and the derived global constructor name. The actual packaged library is verified separately.

| Isolated pipeline | Vertex registers | Vertex spilled bytes | Fragment registers | Fragment spilled bytes |
| --- | ---: | ---: | ---: | ---: |
| 70534 general | 188 | 0 | 82 | 32 |
| Solid only prototype | 200 | 0 | 34 | 0 |
| Candidate solid | 200 | 0 | 34 | 0 |
| Candidate general | 196 | 0 | 79 | 0 |

Xcode reported these rows on synthetic draws. Actual 70536 world variants, including legacy glass, fullbright and probe shading, have no post-change spill reading. The attempt to open shader details during collection on the synthetic workload crashed Xcode itself on 27.3 at 21:31 UTC. The IPS reports SIGSEGV in the GTAGX2ShaderProfilerResult MCA binary lookup. The viewer had exited at 21:04. The synthetic retry completed after waiting in Summary. The restored world replay again stayed at 85%. The owner authorized Stop GPU workload. Xcode confirmed Finished and offered Replay on the intact capture. The owner closed Xcode. Its stalled service exited before any process signal. The prior successful world readings above remain the baseline.

The first new all-slot test used the wrong C++ fill idiom for the fixed array. Rebuilt with its member fill. With Metal API and shader validation the three new tests passed 647 assertions covering motion, reactive output, depth, animated transforms, both depth conventions, adjacent layers just inside and outside 2e-6 and unique coverage through all 32 texture indices. A private compute cross-check used the production selector with 56 distinct handles and 32 lanes. All 128 channel values matched across the three 8-slot tables and the 32-slot table. The first ten temporal groups passed on the earlier solid-only prototype. Separate final checks follow.

The M1 Max doctor and tests-mode configure, build --target almetal_tests and build --target alchemy-bin passed. The duplicate library linker warning remains. Receipt and review copy under artifacts/metal/issue-207/combined/profiling and combined/review-70536 respectively. tools/metal/verify_app.sh checked 12 arm64 slices on both copies. Recursive diff, deep strict ad hoc signature and static verify_release.py using the pinned PNJ2K receipt and verifier-only 26.4.0.70536-alpha1 passed. Executable SHA-256 `adf06a604a060c6a6816b30b15530cc5e9a4823899b4835e2858854369ec2630`, packaged library `84e0f93f09325a2043cd6e1e89b844fd13da8ee12cddbebe13106378bcf70b5a`. Strict graphics audit scanned 3,706 files with zero blocking findings or scan errors.

`tools/metal/build.sh test` with MTL_DEBUG_LAYER=1 and MTL_SHADER_VALIDATION=1 passed all 39 selected groups serially in 516.44 s with no skips. Both layers reported active in 34 groups. Five CPU groups did not initialize Metal. Motion alone passed 54,397 assertions in 21 cases. The run covered temporal water, glass, motion, history, foliage, presentation and orchestration, HDR, lighting, probes, material, water and GPU regressions. This is a focused run.

### Isolated motion costs

The first timings are excluded from conclusions. In particular one early general-selector run was slower (0.47937 vs 0.42015 ms), another was faster and the initial packaged run overlapped the stalled replay service. After the owner closed Xcode and the validation jobs completed, checked the process table before and after the repeats. No active replay or test process. AC power. Five older helpers remained idle. No capture, validation or Instruments during the timings.

Two runs of six alternating-order blocks per path with eight warmups and 50 measured commands per block. Each command drew ten fullscreen triangles at 1280 × 800. Kept all 300 samples per path per run including the slower first block of the first run. The separate masked workload bound a covered texture at index 31 and transparent at all other indices. Command buffer GPU start/end medians in ms on M1 Max follow. All three outputs matched the control across 9,216,000 bytes per readback with positive motion and depth checks.

| Workload | 70534 run 1 | 70536 run 1 | 70534 run 2 | 70536 run 2 |
| --- | ---: | ---: | ---: | ---: |
| Solid | 0.42304 | 0.21158 | 0.42165 | 0.21058 |
| Masked | 0.42100 | 0.36973 | 0.42169 | 0.36988 |

These are synthetic command durations. They do not measure vertex throughput in the mixed scene, register spill traffic, whole-frame time or displayed FPS. The isolated production-shaped masked run also passed with validation.

## 70537 bounded reflection candidate

Source `c3f43e2144f45243ed04de2d26170c3b27dde10d` includes the motion changes above. PPD-926 targets redundant arithmetic in the most heavily sampled individual fragment of the 70534 frame. The existing depth bound eligibility proves infinite reverse-Z, clip W = −Z and the inverse axial rows for the retained history camera. The new path also requires **exactly zero** projection entries 1, 4, 8, 9, 12 and 13. Only the bounded producer can use the new function constant. The renderer prepares the additional optional pipeline for each output format before use. Missing specialization or any XY coupling, translation or jitter retains the original bounded shader. Other projection families retain their existing handling. No sample, iteration, texture format, roughness, ray, lighting, history, interpolation or feature setting changed.

Private frozen replay adapted from the [four-ray study](issue-46-ssr-four-ray-execution.md). All arms use the bounded producer, the same history and the same base entry. The first legacy replay driver lacked the current Metal function constant specialization and failed descriptor validation. Rebuilt the driver with the current constant API and attachment write masks. The private checks include the retained ordinary and prepared 2592 × 1626 inputs, the current stratified selection on copies of both and the older 39-draw lighting workload. They are distinct from the captured 385-draw scene.

- Axial-only math and a second version also simplifying W had small gains in short trials. A uniform projection guard reduced the benefit. The coarse-step simplification was inconsistent. None of these trials shipped as separate branches.
- Folding the shift into the reduced expression changed 506 HDR pixels even on the first input. Rejected without changing tolerances. An intentional zero-reflection control changed 531,097 and 537,185 pixels and the byte gate rejected both. These negative controls failed as intended and stayed private.
- The selected specialization uses the exact centered scale, divide, scale and offset order. The production renderer test binds shifted history independently on X and Y, proves the shifted result changes, compares against serial HDR and observes a different native pipeline. Restoring centered history restores both the pipeline and pixels. The isolated run passed 24,690 assertions with Metal API and shader validation.
- The native private replay compared 70536, the actual new library with certified projection selection, the new library with its general bounded path and restored 70536. HDR, depth and stencil matched exactly on the ordinary full lighting tail and both stratified inputs. All 31 ordered states also matched, including three shifted projections. Sequences covered camera/projection, lighting, reflected geometry, articulated occluders and material boundaries. Depth and stencil also matched the frozen inputs. The shader hash used for these tests was verified against the packaged app.

### Packaged GPU timing

No viewer or Xcode recording. AC power on the same M1 Max, validation off. The prior replay helpers accumulated no measurable CPU time over the interval. Each of six rounds used 70536, 70537, then restored 70536 with the same inputs. Each block included 16 warmups followed by 50 measured commands after 30 initial warmups. The table shows medians of the six block medians for GPU command durations in ms, with 300 samples per column per workload. Timings include depth bound construction. No GPU frequency trace or Maximum state qualification. These are local observations only.

| Stratified workload | 70536 | 70537 | Restored 70536 | Paired reduction range |
| --- | ---: | ---: | ---: | ---: |
| Ordinary with sky and light tail | 18.3643 | 17.9966 | 18.3728 | 0.89–2.53% |
| Prepared base and reflections | 13.7411 | 13.3950 | 13.5753 | 1.12–3.42% |

The packaged 70537 motion repeat retained bit-exact output. Solid 0.21179 vs 0.42240 ms and masked 0.36915 vs 0.42154 ms for 70534. Keep the two slower middle solid blocks in the distribution. No extrapolation to owner FPS.

### Local identity and review

The canonical tests-mode configure and build with targets alchemy-bin and almetal_tests passed. The review copy is artifacts/metal/issue-207/combined/review-70537/Rezium Viewer.app. Binary SHA-256 `1a012a866a328d50d81d8d8fa558a0013a2598e9fc7d18f4d7be183c15f25ffc`, packaged metallib `eb1ac473cc3b835eddebf6e5b96bae82c95d2216e5e571ed5b8f8e6a85d24dcb`. Both 12-slice checks, recursive copy comparison, strict deep ad hoc signature and static PNJ2K release verification passed. The tag argument 26.4.0.70537-alpha1 was for local verification only. Strict graphics source audit had zero blocking or scan errors in 3,706 files. Private evidence under combined/profiling/ssr. No distribution or acceptance.

Final tests-mode serial selection on 70537 passed all 34 groups in 203.63 seconds. No skips or disabled cases. Both validation flags were set and 29 groups initialized GPU validation. The selected coverage includes tile quality and parity, SSR, function constants, temporal motion and history, probes, material, water, lighting, lamp depth, GPU and HDR tests. This was a targeted recheck after the reflection change. The first harness pass caught the incorrect next-defect marker. Corrected to 927 and regenerated the index. The 51-file harness, production audit against origin/main and whitespace checks then passed.

### 70537 owner session

At 21:56:42 UTC the owner authorized an ordinary normal-profile comparison. Exact review executable, priority zero, normal settings loaded, matching log FD, runtime PNJ2K 0.3.0 at initialization and first decode. No capture, validation layers, timing overlay or diagnostic overrides. Private continuous watcher under combined/live70537. In-world at 21:57:11, effective scaler 2, motion 2592 × 1626, output 3456 × 2168. The missing previous duration is from a new explicit log path. User crash settings are optional in settings_files.xml. LLMediaDataClient::Handler::onSuccess logged a response to an already dead request and returned. The first minute included 12 failed texture GETs with HTTP 403 plus failed material callbacks. Keep PPD-774 separate. No link to GPU execution is established.

### Held foreground views

The first trip reached simulator finish and movement completion at 21:57:59 UTC. The owner signalled Ready, then Turned at the same spot. The independent watcher covered a single log segment throughout. No Xcode or new recording. The owner confirmed unrelated movement or application switching after the holds. Exclude 22:00:56 onward from both views. The next teleport had movement completion at 22:01:27. These successful trips cannot establish that the earlier failed handoff is fixed.

`display_stats` reports **one-second snapshots about ten seconds apart** (ALMetalFrameTiming::window_seconds). The four observations are arithmetic snapshot means, not continuous rates. Size and effective reconstruction agree with the prior recorded view. Foreground, position and direction follow the owner cues. No separate proof of exact pose, population, fullscreen state or environment, so avoid a build-to-build performance claim.

| UTC on 28 December | Original FPS | Displayed FPS | Mean original | Mean displayed |
| --- | --- | --- | ---: | ---: |
| 21:59:15, 26, 36, 46 | 11.80, 12.43, 12.34, 11.13 | 16.84, 16.72, 17.74, 16.00 | 11.93 | 16.83 |
| 22:00:16, 26, 36, 46 | 11.43, 14.48, 11.62, 13.40 | 15.13, 25.42, 15.13, 24.83 | 12.73 | 20.13 |

A separate consistency check followed 400 consecutive world output readiness increments over roughly 32 s vs 30 s at whole-second log resolution. The logical main counter advanced from group 2041 to 2401 and 2761 to 3121. Cumulative older-group waits stayed at 58 and 671.733 ms across these holds. Main failures, cancellations and width denials remained zero in these snapshots. This excludes a continuing wait at that specific admission gate. Other GPU dependencies and CPU waits are still possible.

The reported history-only midpoint state occurred at 21:59:17, 21:59:48 and 22:00:13. A real interval above 98 ms cannot fit a half interval plus the 1 ms lead into the 50 ms real-frame hold limit. The stale epoch text referred to a previous interruption. The current average original interval can be under 98 ms while individual gaps exceed it. The status log is rate-limited and cannot count all skipped opportunities. No hold limits or display behavior were changed for this check.

At entry, two throttled mirror warming lines appeared with a complete update and owner ready, plus the first successful six-face publication at 21:58:00. No native filter error. This does not certify every subsequent mirror refresh. The log also contained HTTP 403 responses on 20 texture GETs, 27 material callback failures and one exhausted material through the second hold. These are counts, not unique assets. Event-poll Core_3 is from the cancellation branch. Individual Easy_28 holds are unproved. No blanket timeout waiver. Watcher still active at 22:02:06 UTC, 1,678 info and 223 warning rows, no errors or fatal/crash indication, no observed segment break. The owner is using the viewer. Quit and final warning review remain pending.

PPD-918 remains reproduced. The next discriminating measurement is a same-build split of ordinary vs mirror refresh work and the individual light and reflection costs on long original-frame intervals. Check actual shader rows for PPD-925 on a separately authorized current frame. The earlier saved capture only identifies 70534 variants. Preserve all quality settings and the display hold limit. No owner acceptance or publication.

## 70537 Metal System Trace and 70541 candidate

### Owner-assisted recording on 28 December 2026

The owner returned to the slow view and authorized one three-second Metal System Trace. Exact executable and log FD, normal profile, native Apple M1 Max renderer, PNJ2K 0.3.0 and actual decoding were confirmed. Recording reached its time limit at 22:08:19 UTC. Instruments saved the trace locally and exported the command buffer, encoder, GPU, presentation and CPU sample tables. The viewer quit normally. All 5,303 watched lines match the actual log byte for byte, with 3,251 info and 382 warning lines. No critical family or crash. Texture failures, material callbacks, event-poll and unassigned timeouts remain separate. No blanket waiver.

The recording has 35 main post commands and 34 complete intervals between consecutive encoder starts. One interval was 456.89 ms during instrumentation. Do not equate trace FPS to uninstrumented performance. No hero-face encoder was present. Ordinary probe work was present. A mirror penalty cannot be estimated from this sample.

| Measure | Milliseconds |
| --- | ---: |
| Median spacing between main post encoder starts | 84.60 |
| Median union of viewer GPU active time within those intervals | 54.72 |
| Median shadow encoding time, union across CPU threads | 29.36 |
| Median shadow encoding with no active viewer GPU interval | 16.43 |
| Main thread alone for that last measure | 4.39 |

The combined base, sky, point and projector encoder averaged 14.10 ms GPU per main command, motion 9.96, frame interpolation 9.93 and streamed shadows 9.48. Overlapping GPU stages and asynchronous work preclude adding these times or attributing a speedup to a single stage. The recording does not split individual lights. The five recurring viewer and SDL frame anchors resolve against the exact 70537 executable. Sun shadow generation appears on 1,389 of 2,585 main-thread stacks. Spot shadow rendering appears on 350 main and 1,113 worker stacks. 217 of 290 viewer leaf samples for useCached were at the first line following the registry acquisition. These include calls into system code and are not a lock wait duration.

### Resource declarations, PPD-927

In one of six populated shadow passes in the earlier saved frame, 4,578 indexed draws use 4,407 distinct index buffers. A larger last-read cache cannot eliminate most of those declarations. Source e43df74320 groups contiguous, validated packet reads in chunks of up to 32. Both the indirect and direct packet owners use the same per-view validation and read accounting under the registry lock. The ordinary draw path is unchanged. Earlier uses stay tracked on rejection. A failing encoder invalidates the command. No generation, completion, native residency or scene ordering changes.

A standalone CPU test based on the production resource plan compared individual reads with grouped reads over 8,192 distinct shared buffers per worker and command. Each block used ten commands per worker including creation, declaration, submission and retirement. After two warmup pairs, 12 alternating-order pairs favored grouped reads in all 12 pairs for both workloads. Single-worker medians were 0.198 and 0.144 ms per iteration. Four concurrent workers took 8.610 and 4.403 ms wall time per iteration. These are isolated costs under synthetic contention. A separate local allocation-fault harness hit 273 throwing points with another command holding overlapping reads. It checked the remaining command's counts on every unwind and zero uses after final retirement. The maintained test covers group boundaries, deduplication, read/write escalation, late invalid or foreign views, submission and cancellation.

### Spill investigation, PPD-925

Replayed generated native Metal draws in Xcode using the recorded fragment and vertex functions, attachment types, blending and probe single-tap setting. Control libraries came from the local review bundles. Register and spilled-byte columns below are measurements on Apple M1 Max. Each cell gives allocated registers / spilled bytes. Missing Xcode rows were treated as unknown and rechecked with isolated draws.

| Fragment and draw | 70534 | 70537 | Candidate |
| --- | ---: | ---: | ---: |
| Custom blend pre-water fullbright | 82 / 32 | 76 / 0 | 76 / 0 |
| Legacy glass motion | 228 / 32 | 228 / 32 | 233 / 0 |
| Flat above-water probe, single tap | 254 / 48 | 254 / 48 | 198 / 0 |

Source 0e3d876666 retains the previous shared texture selector for fullbright. The water owner specializes only when the existing eligible single-tap draw binds both inactive reflection inputs. The shader omits two zero-weight history blends and two identity hero finishes. Both the ordinary probe contribution and rim remain. Either supplied input selects the complete path, with separate cache keys for HDR and for flat and tessellated surfaces. The GPU test alternates those bindings and checks the actual PSO, exact color, depth and stencil.

Legacy motion consumes the full material coverage including glare. Single-slot assumptions, moving the material and inlining alone did not remove the spill. Diagnostic removal of directional lighting isolated the pressure. No reduced shader was retained. A simple cascade loop failed 32 existing byte comparisons. A first version of the shared filter with separate accumulation still differed at overlaps. A compact Gaussian loop also failed the new comparison. The retained motion shader runs the existing filter for every built, active cascade in the original order, then explicitly fuses the weighted additions to match the unrolled shader's rounding. The color and motion test wrappers share the projector branch so only cascade evaluation varies. Both the unchanged control and selected candidate passed 5,083 assertions across the two- and four-cascade test, both depth directions, overlap and contact cases, and all four quality levels. Existing checks and tolerances remain. No shader spill measurement here is a frame-time estimate or a new world capture.

### Interval breakdown and packaged identity

In the 70537 trace, 25 of the 34 intervals were at most 98 ms, eight between 98 and 200 ms, and one 456.89 ms outlier. The 98 ms boundary is the existing interpolation hold constraint. In the eight longer non-outlier spans, main-thread probe update samples averaged 46.88 per interval vs 9.92 in the 25 shorter ones. Sun shadow generation was on the same stack for 195 of those 375 samples vs 168 of 248. Median shadow encoder time with no viewer GPU work was 22.77 vs 10.78 ms. These are associations within a short instrumented sample, not additive frame costs. The 456.89 ms outlier had only 61 main-thread samples and one in probe update. Its origin is undetermined. No mirror updates, probe publication, culling, lighting, interpolation or hold limits were removed or reduced.

Canonical tests-mode build 26.4.0.70541 is from 0e3d876666c3ca2fd8f07e70b4d461b2030f4d84 on codex/issue-207-frame. M1 Max doctor and configure passed. The build of alchemy-bin and almetal_tests passed with existing duplicate-library linker warnings. The local review copy under artifacts/metal/issue-207/combined/review-70541 matches the build output recursively. Both verify_app checks covered 12 Mach-O files with zero invalid slices. Strict deep signature and local verify_release identity checks passed, including the pinned PNJ2K receipt. Executable SHA-256 `15a6d3ccdbbf887d34f6748e2062bc1b0abe476c48bc7d3ab59e94f77a61828b`, packaged library SHA-256 `985849e7cd4b4f4706632738a2522780f37e57c45a2d873a50e5201e969be01a`. The differently named standalone candidate used for Xcode yielded identical compiler IR after normalizing source paths and the filename-derived static initializer symbol. The review app contains the same metallib as the canonical test app. The recordings and test inputs remain private.

All 52 selected CTest entries passed with Metal API and shader validation on the M1 Max (670.48 s, none skipped). This is focused renderer coverage. The complete release gate was not run. The duplicate-library warning remains. No quality, resolution, test threshold or frame budget change.

```sh
export AL_METAL_MODE=tests AL_METAL_JOBS=8
tools/metal/doctor.sh
tools/metal/build.sh configure
tools/metal/build.sh build --target alchemy-bin almetal_tests
MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1 tools/metal/build.sh test --parallel 1 -R '^almetal_tests/almetal_(temporal_motion|temporal_glass|temporal_water|temporal_history|gpu|alpha_contact_fog|function_constants|material_sampling|ssr_.*|water_.*|world_material_source|main_lighting_.*|.*probe.*|hero_overwrite|shadow_.*|resource_plan.*|completion|encoder_cache|submission_owner|tile_sampling|lamp_depth.*)_test$'
python3 tools/metal/audit_gl.py --mode strict
python3 tools/metal/validate_harness.py
python3 tools/metal/audit_production.py --base origin/main
```

The owner authorized launching the normal profile with ordinary logging only. The review executable opened at 22:54:16 UTC with nice 0. Kernel identity, actual log FD and the byte-zero watcher agree. AlchemyNext settings, M1 Max, PNJ2K 0.3.0 and actual decode were confirmed by login readiness at 22:54:19. The fresh log's previous-duration stat and absent settings_crash_behavior.xml were the two initial warnings.

### 70541 held views on 28 December 2026

The owner returned to the scene and confirmed both directions. The normal log shows simulator movement completion at 22:55:24 UTC. Requested 4, effective 2 Spatial, scene 2592 × 1626, output and shadow reference 3456 × 2168 match 70537. Both holds used only the ordinary log. Original and displayed rates are four one-second snapshots per hold, with arithmetic means rounded to two decimals.

| UTC window | Snapshot seconds | Original FPS | Displayed FPS | Original mean | Displayed mean |
| --- | --- | --- | --- | ---: | ---: |
| 22:56:05–45, slow | 08, 18, 28, 38 | 11.57, 13.54, 11.54, 11.93 | 13.44, 24.51, 16.00, 14.88 | 12.15 | 17.21 |
| 22:57:07–47, turned | 09, 19, 29, 39 | 14.52, 13.77, 12.95, 14.60 | 23.61, 24.30, 19.24, 24.49 | 13.96 | 22.91 |

The independent final-world availability log advanced 1,200 to 1,600 in 33 s and 1,900 to 2,400 in 38 s, at whole-second precision. This is a production count, separate from scanout. Logical main groups 1,321–1,681 and 2,041–2,521 showed zero failures and cancellations. Older-group waits stayed at 66 and 721.815 ms. Midpoints exceeded the existing hold budget at 22:56:37 and 22:57:13. The log limits repeated reports.

At LLHeroProbeManager::renderProbes the dynamic mirror path advanced from occurrence 200 to 400 during the slow hold and from 100 at 22:56:03 to 500 at 22:56:46. The 70537 counter was bracketed by 50 at 21:58:21 and 100 at 22:01:03 across both holds. These are counts of entries to the face-update loop. They do not measure committed faces. Scene load differed materially, so the small difference from 11.93 original FPS on 70537 does not establish a speedup. Later movement and the separate instrumented interval are excluded.

### 70541 owner-authorized Metal System Trace

One three-second attach to the same executable and PID with the camera returned to the slow view. Recording reached its time limit and saved, 102 MiB. All seven exports completed. The instrument run spans 22:59:03.260 to 22:59:07.140 UTC. Within it, viewer CPU samples run from 315.5 to 3884.9 ms, 2,500 encoder starts from 322.9 to 3824.6 ms and 4,448 GPU interval starts from 323.8 to 3872.8 ms. Largest start gaps were 19.0, 338.6 and 310.4 ms respectively. No explicit drop or truncation marker found. One 429.52 ms interval remains unattributed. Five recurring stack addresses resolve to the expected SDL and viewer frame chain. These are sample counts, without CPU wait durations. There is no per-frame join to display scanout.

There were 29 distinct main post commands, 23 hero G-buffer encoders and 46 shadow encoders inside hero face transactions. Group complete intervals between main post encoder starts by presence of a hero encoder. Values are within-interval medians in milliseconds. Use unions across channels for top-level active GPU time and across threads for encoder time.

| Hero encoder present | Intervals | Above 98 ms | Spacing | Viewer GPU | Hero GPU | Streamed shadow CPU | Shadow CPU outside viewer GPU |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Yes | 22 | 19 | 106.82 | 64.98 | 6.34 | 34.12 | 20.77 |
| No | 6 | 0 | 82.77 | 57.97 | 0 | 32.54 | 10.66 |

The outlier is in the first row. Intervals also vary with ordinary probes and other work, and rows do not isolate a marginal mirror cost. Main base/sky/point/projector GPU activity averaged 17.57 ms per main post command, streamed shadows 12.69, motion 12.01 and interpolation 10.34. Costs overlap. The probe path and presentation deadlines are unchanged. Of 2,647 resolved main stacks, 1,581 include sun shadow generation, 660 shadow scene capture, 386 hero probe rendering and 378 ordinary probe update.

Of 1,463 resolved other-thread samples, 1,141 include renderSpotShadow, 190 prepareDirect, 101 executeDirect and 266 useCached. Grouped reads are present on the expected execution stacks. Scalar bindings still use a shared registry. The 70541 sample catches fallback index construction for existing rows and hash-node insertion beneath that lock. The 70537 and 70541 recordings differ in mirror coverage, work and frame count, so stack totals cannot certify the size of the change.

### Follow-up on the two long trace intervals

The 70541 viewer stopped starting encoders for 317.27 ms at 874.06–1191.33 ms into the trace, between two streamed shadow encoders. In 70537 the 380.67 ms gap at 841.32–1221.99 ms was between post encoders. Resolving the two dominant dispatch worker stacks against the local system shared cache gives the AGXMetalG13X signpost enablement callback on all 317 and 370 samples respectively. The stacks include IOGPU memory annotation enumeration. The main thread has one running sample across the first gap and none across the second. Library-load and thread information were also exported on 70541. Attribution rests on address resolution on the same host, without a recorded wait chain. The gaps coincide with instrumentation startup. Do not assign those gaps to the normal renderer or to an individual pass.

Keep the full table above. Removing only the 429.52 ms interval from that sensitivity check still leaves 18 of 21 hero intervals above 98 ms with median 104.51 ms. The median for the six other intervals remains 82.77 ms. The same effect cannot be assigned to any individual mirror face by these timings alone.

70541 closed normally at 23:05:11 UTC after a second teleport with movement completion. Watcher exit at 23:05:13, one segment, all 804,277 bytes match, 4,029 lines, 2,597 info, 235 warnings, no errors or crash indication. The log shows two mirror warm-up warnings at 22:55:25 and 29. Radiance publication was logged at 22:55:25 and the later trace includes publication commands. Observed 25 HTTP 403 responses in LLTextureFetchWorker::onCompleted, 41 material callbacks, 23 HTTP timeout lines and eight event poll warnings. Other inventory, capability, avatar, UI and teardown warnings are retained separately. The successful teleport and normal exit do not waive those warnings or establish acceptance of the handoff or Studio fixes.

## Overlapping commands, PPD-928

Commit 5074e734bb7031054acfa161089ab30366a6caba keeps the exact last-command and generation fast path. For interleaved commands, the index uses the repository's existing Boost flat map. It stores row numbers keyed by backing identity and generation. No references into the index survive an insertion. The append-only vector owns the leases. Rebuilding constructs the index privately until the last existing row is present. Insertion failure rolls back the new row. The original mutex still protects all mutations and retirement still destroys the index and leases after unlocking. No shader, memory cap, camera policy, mirror cadence or submission order change.

The preliminary three-way screen included an additional exclusive-owner guard. It did not consistently improve the flat index. That guard was omitted. A second private comparison exercised the exact selected implementation and the 70541 baseline. With the viewer running, four workers operating on overlapping commands over 8,192 backing views took median 4.225 vs 2.183 ms for grouped reads, 11.616 vs 5.890 ms for cached reads and reverse-order writes and 8.763 vs 4.811 ms for mixed packet and cached calls. All 12 paired iterations favored the candidate for each shared workload. Single-worker grouped time was 0.150 vs 0.150 ms. Four disjoint workers were 1.111 vs 1.100 ms with five pairs favoring the candidate. Keep this noisy initial screen separate from idle tests.

A private AddressSanitizer and UndefinedBehaviorSanitizer driver forced each operator new call in a 256-entry overlap to fail individually. With no prefix it reached 273 allocation sites in the baseline and 15 in the candidate. With 97 distinct rows recorded before overlap, the respective totals were 260 and 5. Both rejection with cancellation and successful retry with access escalation passed at every site. Counts and surviving owner uses were verified through final retirement. The maintained four-worker test exercises disjoint prefixes followed by full overlap, per-worker write stripes, canceled writer visibility, out-of-order submission, errors and last-reader retirement.

### Idle comparison and review build 70543

After the viewer, recorder and build exited, compared both production plan implementations again with the same compiler and optimization flags. Each block used ten commands per worker. Two warmup pairs and twelve alternating measured pairs per row. Wall milliseconds per iteration include thread synchronization, declaration, submission and retirement. The workload mixes 8,192 distinct 64-byte logical buffer descriptions per worker, with the exact same views across workers unless marked disjoint. The cached workload also upgrades every third resource in reverse order. Mixed visits the first half as a packet before recording the whole set through cached calls. These are isolated synthetic CPU costs.

| Workers and workload | 70541 median | 70543 median | Pairs faster out of 12 |
| --- | ---: | ---: | ---: |
| 1 grouped | 0.1437 | 0.1426 | 7 |
| 1 cached | 0.2394 | 0.2337 | 9 |
| 4 grouped disjoint | 0.8199 | 0.8432 | 4 |
| 4 grouped shared | 2.7340 | 1.6006 | 12 |
| 4 cached shared | 6.2003 | 3.4436 | 12 |
| 4 mixed shared | 5.3551 | 3.0179 | 11 |

All pairs are preserved locally. The third mixed pair regressed from 3.9242 to 5.0977 ms. Disjoint medians moved in the opposite direction between runs, with no overlapping index required. No claim for serial or independent commands. ThreadSanitizer reported no races in all four concurrent workloads. The four-owner case passed 4,134 assertions on its own and then 20 repeated runs.

The native tests-mode build 26.4.0.70543 at 5074e734bb7031054acfa161089ab30366a6caba passed doctor, configure and canonical alchemy-bin and almetal_tests builds. Duplicate-library linker warnings remain. Local review app in artifacts/metal/issue-207/combined/review-70543. Both verify_app runs checked 12 arm64 slices with no invalid files, recursive app comparison clean. Strict deep local signature and verify_release identity checks passed for the pinned PNJ2K receipt. Executable SHA-256 `537a21b13b717a444a53026c10731d54f49163f199b8ef5adb5834aaa74dff4f`. The built-in metallib is byte-identical to 70541. Strict graphics source audit found 923 informational rows across 3,706 files, zero blocking or scan errors.

The 70543 focused rerun passed all 38 selected CTest entries in 258.29 s. No skips, disabled cases or failures. Both Metal validation environment variables were set. 32 entries explicitly logged API validation. No separate shader validation activation message was present. The two settlement observer messages match the two intentional exceptions in almetal_shadow_extended_test at lines 282 and 289. The full release suite was not run. The first metadata check found the next-defect marker had not advanced after PPD-928. Corrected it to PPD-929 and revalidated all 51 required files.

```sh
export AL_METAL_MODE=tests AL_METAL_JOBS=8
tools/metal/doctor.sh
tools/metal/build.sh configure
tools/metal/build.sh build --target alchemy-bin almetal_tests
MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1 tools/metal/build.sh test --parallel 1 -R '^almetal_tests/almetal_(resource_plan.*|avatar_resources|completion|encoder_cache|submission_owner|surface_resource_native|surface_handoff|world_resources|world_source_owner|world_draws|world_material_source|command_timing|frame_admission|main_frame_admission|ui_submission_transaction|gpu|temporal_motion|temporal_history|main_lighting_.*|hero_overwrite|shadow_.*)_test$' --output-on-failure
```

### 70543 owner session

The owner authorized ordinary logging on the normal profile. The app launched at 23:12:51 UTC and reached login at 23:12:54. Verified executable, FD, version, nice 0, AlchemyNext settings, M1 Max and actual PNJ2K 0.3.0 decoding. The independent watcher covered startup from byte zero. No new capture or diagnostic switches. The same two startup warnings about the previous duration and missing crash settings file recurred.

The teleport reached simulator finish and movement completion at 23:13:41 UTC. The owner signalled Ready at the slow view. Excluded the FPS snapshot in the start second, 23:14:17, because its rolling window starts before confirmation. The four one-second snapshots for 23:14:18–57 were as follows.

| UTC | Original FPS | Displayed FPS |
| --- | ---: | ---: |
| 23:14:27 | 13.70 | 21.33 |
| 23:14:37 | 14.99 | 21.82 |
| 23:14:47 | 12.89 | 19.08 |
| 23:14:57 | 12.98 | 18.31 |
| Mean | 13.64 | 20.14 |

World availability rose from 1,100 at 23:14:22 to 1,500 at 23:14:52. Main groups 1,201 to 1,681 had zero failures and cancellations. Older-group waits held at 60 and 372.441 ms. A later hold-budget warning at 23:15:14 is outside the measurement. Effective Spatial 2 with 2592 × 1626 scene and 3456 × 2168 output matched both earlier builds. The ordinary log does not establish identical content, environment, exact camera or display mode. Only the first mirror update and one radiance warm-up warning appeared at arrival through the end of the hold. There was no tenth update marker or confirmed radiance publication in this interval. Visibility and cause are unverified. The 70541 hold had hundreds of updates. This is a material workload difference. The 70537 hold also had few updates. No controlled net FPS improvement or live spill counter result is established.

At 23:15:41 UTC, the private watcher copy matched all 341,009 bytes in the open log. One segment with 2,056 lines including 1,234 info and 160 warnings, no errors or crash indication. The 20 HTTP 403 texture responses, 26 material callbacks, ten HTTP policy timeouts and four event poll warnings remain distinct from the main command counters. No blanket waiver. The normal-profile session and independent watcher were left running for the owner. Later exit and log tail are pending.

Keep PPD-918 open. The next comparison needs equivalent mirror visibility and actual refresh activity. Separate work within ordinary and hero probe shadow capture from the per-view direct draws and main light pass. Do not reduce refresh rates, samples, lights or quality to establish a comparison. Confirm all four shader rows against a matching world profile and review water, moving glass and reflection edges when the owner authorizes that recording. The generated replays are preserved locally. Xcode's temporary preference was restored and replay stopped. Closing some generated replay windows timed out. No PR, push or release for this work.

## Ordinary reflection work on 70543, 28 December 2026

Three further owner-authorized three-second Metal System Traces on the same live build. Exclude the first at 23:16:52 UTC because the owner reported a visitor. Both replacement recordings have usable main post encoder boundaries, viewer GPU execution and symbolicated samples. Each complete interval contains a single ordinary face publication and no hero update. One interval in each coincided with AGX signpost enablement during attachment (409 and 461 ms). These remain in the raw results but are separate from the comparison.

| Start UTC | Complete spans | Spans above 98 ms after excluding attachment | Short / long median spacing ms | Viewer GPU active ms | Main thread probe samples | Of those in sun shadow generation | Other main thread sun shadow samples |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 23:18:50 | 32 | 10 of 31 | 85.32 / 109.22 | 62.18 / 65.63 | 2 / 26 | 1 / 20 | 30 / 28.5 |
| 23:19:50 | 27 | 12 of 26 | 87.65 / 120.99 | 54.97 / 66.03 | 6.5 / 38.5 | 4.5 / 32 | 32 / 34.5 |

The 98 ms grouping follows the prior comparison. It does not change interpolation policy. Samples are attribution clues, not timers. In the last export, interval 11 took 130.17 ms. The two early streamed shadow encoders ran on the main thread for about 0.7 and 13.08 ms. The second started 36.31 ms into the interval and the probe G-buffer bootstrap started at 61.29 ms. Intervals 16 and 19 show a similar second encoder at 14.00 and 12.87 ms. Main admission waits stayed at 60 and 372.441 ms with no main failure or cancellation. The renderer excludes every cube face from shadow encoding overlap, including ordinary faces with their own streamed commands. PPD-929 tracks this cost. The trace alone cannot establish recoverable frame time.

The 70543 owner session ended with normal Quit and process exit at 23:29 UTC. The watcher copy matched all 979,047 bytes, 4,079 lines, one segment and 210 warnings. The counts included 37 HTTP timeouts without an attributed endpoint, 27 material failures, one exhausted material retry, 24 texture HTTP failures and corresponding missing texture reports. These and the other lifecycle warnings are retained privately. No error or crash indicator. No blanket classification of warnings as harmless.

## Scheduled probe handoff on 70545, 28 December 2026

Commit 38bd3f4e36ecd552d2520eb285684d746f2a36f0 (PPD-929) gives the final query-free directional shadow map of an active scheduled reflection face the existing private CPU encoder. Both nonpersistent overlap and late join controls must already be enabled. Admission requires the same device, frame, updating probe, face and pass, an independently owned command and the existing minimum of 1,024 native batches. Borrowed commands, realtime, default, mirror, snapshot, readback and counter timing stay on their original paths. Existing budget denial, fallback, cancellation and retention apply. Sorting and constructing immutable scene inputs overlap the worker. The submission owner drains before G-buffer encoding or an early face exit. No change to shader code, quality controls, update cadence, interpolation limits or Metal command order.

On the M1 Max, doctor and the canonical tests-mode configure and build of alchemy-bin and almetal_tests passed. Existing duplicate-library linker warnings remain. Original and copied apps passed verify_app with 12 ARM64 slices, recursive diff, strict deep signature and local verify_release with the PNJ2K receipt. Binary SHA-256 8ece995659d141aed8e2264bba97aa1f0b124dafbee2de18b9a231d028dea960. The metallib SHA-256 matches 70543 at 985849e7cd4b4f4706632738a2522780f37e57c45a2d873a50e5201e969be01a.

All 50 focused entries passed in 237.33 s, none skipped or disabled. The new tests exercise eligibility with two and four cascades, query and projector exclusion, and serial versus adopted depth readbacks for both slices with forward and reverse Z. 41 explicit Metal API validation startup lines. Shader validation was requested without a separate startup receipt. This is a focused run.

```sh
MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1 tools/metal/build.sh test --parallel 1 -R '^almetal_tests/almetal_(resource_plan.*|avatar_resources|completion|encoder_cache|submission_owner|surface_resource_native|surface_handoff|world_resources|world_source_owner|world_draws|world_material_source|command_timing|frame_admission|main_frame_admission|ui_submission_transaction|gpu|temporal_motion|temporal_history|main_lighting_.*|hero_overwrite|shadow_.*|.*probe.*|reflection_policy|world_visibility|world.*shadow.*|world.*gbuffer.*|world.*lighting.*)_test$' --output-on-failure --output-junit "$R45/results.xml"
```

### Autonomous route and workload checks

The owner authorized login and the entrance-facing arrival direction followed by the reverse. Only the matching private arrival history item and region handle were used for navigation. Verified the executable, open log, normal profile, M1 Max, priority zero, PNJ2K 0.3.0 engine and actual pixel decode. The login panel remained visible on the first attempt. Used the normal saved login with a single Return directed at the verified viewer. A private observer initially compared a string-valued resolution control with an integer and requested normal Quit at Home. Excluded that 1,620-line run (89 warnings, including TextureFetch delete-list cleanup on the early exit). Fixed the observer's type handling before either comparison.

Both timing runs used the viewer's bounded local command and frame log with GPU capture off. No Instruments, API validation or shader validation during live testing. Each used the same saved controls including graphics quality 6, far clip 160, shadow detail 2, mirror resolution 256 and rate 6, reflection level 3, SSR, interpolation and both shadow switches on. Matched fullscreen 3456×2168, requested mode 4, effective Spatial 2, scene 2592×1626, shadow reference 3456×2168. Invoked the viewer's Midday menu action on each arrival. The hidden check item did not return its state, so the resulting environment is unconfirmed. Position stayed within 0.30 m of the recorded landing point. Direction, pitch and field of view matched, with eye positions differing by 0.29 m at entry and 0.24 m reversed. All recorded iteration flags in the 45-second holds were 1411 (active, visible, focused). No teleport or logout in the holds.

| Build and view | Main shadow invocations / mirror invocations | Large final cascades | Median main batches | Frame counter advances per second | p95 consecutive interval ms | Above 98 ms / consecutive intervals |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 70543 entrance | 653 / 316 | 303 serial | 10,725 | 14.51 | 109.99 | 67 / 645 |
| 70545 entrance | 644 / 313 | 323 worker | 11,673 | 14.31 | 106.59 | 59 / 639 |
| 70543 reverse | 631 / 0 | 416 serial | 10,666 | 14.07 | 123.56 | 95 / 630 |
| 70545 reverse | 642 / 0 | 427 worker | 10,472 | 14.29 | 116.30 | 91 / 639 |

Counter advances use the first and last observed display frame numbers and their monotonic timestamps. Intervals require adjacent frame numbers. Neither metric counts actual displayed images. Both telemetry footers had zero I/O, full-ring or byte-budget losses and zero committed commands pending. Contention dropped 183 records on 70543 and 174 on 70545. Use observed counts only. There were no shadow accounting declines. All observed large tails had encoded and submitted flags. Entry admission waits remained at 6 / 72.1305 ms on 70543 and 10 / 132.448 ms on 70545 through the reverse hold. No main failures or cancellations.

Pairing without replacement in the same direction and same 100-wide native batch and logical source bins gave 150 entrance and 213 reverse pairs. There were zero exact matches on both counts. In these approximate pairs, median owner wall time for probe shadow work fell from 10.85 to 7.80 ms at entry and 11.72 to 9.97 ms reversed. Median entire ordinary probe update time fell from 20.11 to 16.16 ms and 19.28 to 16.75 ms. The candidate's median waits for the worker were 0.67 and 1.97 ms. Bin membership cannot match specific geometry or cache state. The results show real off-thread work and less owner time in these samples. Sustained FPS improvement remains unproved.

During arrival a hero face reached the terrain capture failure handler once on 70545 and four times on 70543. The line records a shared handler, so the exact input remains unknown. Both builds published a complete six-face mirror on the following second. Both ended with two unsuccessful optional cohort compilations. That counter covers declined publication after admission, including changed sources or allocation failure. Required raw draws remain eligible. The last owner reports showed all submitted main shadow workers successful (7,300 and 7,313) and all recorded independent and borrowed probe maps encoded. No driver failure, main submission failure or shadow worker error in the console.

Grouping instead at consecutive ends of display() and display_end_frame() avoids conflating the deferred post-graphics turn before display with a second turn after display in the same outer loop. In 70545 intervals longer than 98 ms, median ordinary probe work reached 34.58 ms at entry and 47.61 ms reversed. The median for shorter intervals was 5.19 and 9.49 ms. The median main shadow owner time was similar or lower in the longer intervals. The median final cascade in those long intervals took 8.35 and 16.69 ms of CPU capture, 9.06 and 11.18 ms of worker encoding, and 1.03 and under 0.01 ms of owner wait. These are separate medians with overlap. No observed command completion in either log had a non-success status.

### Ordinary logs with fixed viewpoints

Repeated the route without detailed telemetry, using the viewer's session-local follow camera and removing it after each hold. Recorded eye coordinates, axis, pitch and field of view matched exactly across the two executions at each viewpoint. Within each 45-second hold the camera was stationary. The same fullscreen output, effective Spatial path, observed graphics controls, Midday action and environment verification limit applied. Used only snapshots fully inside the holds.

| Build | Entrance original / displayed FPS (5 samples) | Reverse original / displayed FPS (4 samples) | Main waits / ms during holds |
| --- | ---: | ---: | ---: |
| 70543 | 14.81 / 26.52 | 14.13 / 23.35 | 7 / 90.948 |
| 70545 | 14.35 / 23.63 | 13.48 / 20.59 | 14 / 176.309 |

Both measures were lower in this candidate run. The ordinary 70543 log recorded mirror warm-up but no first complete-cube publication. On 70545 four terrain capture exits at arrival preceded complete publication at 23:45:11 UTC. This is a material workload difference. Wait totals were fixed throughout each pair. The owner-reported 10–12 FPS entrance slowdown was not consistently reproduced during the automated tests. No overall speedup, visual parity, world spill count or release qualification inferred.

All five autonomous sessions had independent byte-zero continuous watchers and matching single-segment logs through normal Quit and process exit. Home-only run 244,194 bytes. Timing 70543 and 70545 respectively 796,279 and 812,604 bytes, 3,310 and 3,290 lines, 179 and 183 warnings. Ordinary logs 352,981 and 369,892 bytes, 2,245 and 2,342 lines, 172 warnings each. No critical watcher, error or crash indicator. The four complete trips each recorded 18–20 texture HTTP failures, 26–30 material failures and 10–11 unattributed HTTP timeouts, alongside startup, attachment, capability and shutdown warnings. The LEAP command produced a settings notation parser warning before its documented string handling in LLCommandLineParser. The private observer connected in each case. No blanket warning waiver. No additional GPU frame capture or Instruments session.

### CPU publication traffic

70543 and 70545 timing logs respectively reached 998,211 and 1,031,149 covered shadow restores. Source residency attempted 2,600,944 and 2,665,281 retains with 820,730 and 849,298 capacity evictions. All capacity pressure in these samples was by entry count. There was no byte pressure. Existing 70543 trace stacks include restoreShadowRecipe and publish during ordinary shadow capture. This does not isolate a duration for the underlying residency searches. Investigate redundant allocation-owner comparisons separately under the identical 8,192-entry, byte and age controls.

## Resource bookkeeping on 70547

Source 1705de022a2da7bf73c3dd8e6a43056554240650 on codex/issue-207-frame. ALNativeSourceWorkingSet uses the ordered map's allocation control-block comparison once to find the accounting node or insertion hint. Each capacity withdrawal can run owner callbacks, so the candidate resolves every resource again before reusing a result. Admitted references keep the accounting node valid through other insertions, rotations and erasures. The last reference erases its node directly. Clearing detaches the old list before notifications and never consults detached node iterators. Native wrappers retain the original weak ownership and all charge, pressure, age, reuse, invalidation and retirement rules. No added switch. The ARM64 record layout for a resource slot grows from 32 to 40 bytes of CPU metadata. Neither viewer draw selection nor retained pixel data changes.

### Isolated comparison and failure tests

A private C++23 ARM64 -O3 driver linked the same release publication implementation against the ce62b85de7 working set and the candidate. Each pair used the same seeded visit order over 12,000 producers, 13 scans, two geometry resources and two texture references unless otherwise stated. The normal bound was 8,192 entries and age two. Each timing included publication, hits, rejection, pressure, retirement and a final clear. Fifteen seeds per workload, alternating execution order. All 105 pairs matched the running result checksum, retain calls, successful retains, capacity evictions and touch hits. Every pair was faster for this isolated workload. A preliminary C++20 run of seven seeds per workload had the same direction. Do not extrapolate these times to the full renderer.

| Workload | Previous median ms | Candidate median ms |
| --- | ---: | ---: |
| Rotating full scan | 40.39 | 28.01 |
| Geometry and textures shared across 512 owners | 23.74 | 15.81 |
| 4 MiB byte limit | 87.68 | 63.13 |
| Nine texture references and a duplicate geometry reference | 84.39 | 60.20 |
| Repeating 4,096 producers | 5.09 | 3.27 |
| 9,100 visits with randomized retirement | 64.56 | 38.33 |
| Rotating disjoint sets of 4,000 | 79.32 | 43.99 |

A separate differential driver compared 600,000 operations at six entry limits including zero, frame wrap, aliases, conflicts, invalid/oversized resources, withdrawals, clear, trim, replacement and budget changes. All 6,000 cumulative checkpoints matched. A private fault driver threw on each successive admission allocation for 18 initial population sizes. All 470 injected exceptions left empty accounting and allowed a fresh retry. This does not cover the separate same-owner reentrant rescue defect PPD-857. The focused Catch2 suite passed 8,118 assertions in 31 cases natively and under AddressSanitizer plus UndefinedBehaviorSanitizer. Added cases clear the map inside a withdrawal callback, change a previously absent owner into a resident with matching or conflicting capacity, and interleave removal of 1,024 sources with shared aliased images and distinct geometry.

### Build and checks

M1 Max doctor, tests-mode configure and the canonical alchemy-bin, almetal_tests, llcommon_tests and llrender_tests build passed. Existing duplicate library warnings. Both built and copied apps passed verify_app with 12 ARM64 slices, recursive diff matched, strict deep signature and local verify_release passed with the PNJ2K receipt. Binary SHA-256 5a5e52c492ade484175aff02e8cf3e25b3fc0bfb82db7b56967174bc10843a56. Metallib unchanged from 70545. Local review only.

```sh
MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1 tools/metal/build.sh test --parallel 1 -R '^(almetal_tests/almetal_(resource_plan.*|avatar_resources|completion|encoder_cache|submission_owner|surface_resource_native|surface_handoff|world_resources|world_source_owner|world_draws|world_material_source|command_timing|frame_admission|main_frame_admission|ui_submission_transaction|gpu|temporal_motion|temporal_history|main_lighting_.*|hero_overwrite|shadow_.*|.*probe.*|reflection_policy|world_visibility|world.*shadow.*|world.*gbuffer.*|world_cohort.*|terrain_pass_publication|world.*lighting.*)_test|llcommon_tests/alnative.*_test|llrender_tests/(alpipeline_.*_native|alnative_texture_publication_test|alnative_vertex_publication_test|alvertex_publication_metal_test|alpipeline_buffer_publication_metal_test))$' --output-on-failure --output-junit "$R47/results.xml"
```

All 74 focused CTest entries passed in 318.58 s (53 almetal, 3 llcommon and 18 llrender). None skipped or disabled. Both validation flags set, with 61 explicit Metal API startup messages and no separate shader startup log. Coverage includes actual pipeline buffer publication, cache lifetime, source recipes, producer drain, static restoration, cohorts, native texture and vertex publication, shadow membership and worker output. No full release qualification.

### Autonomous route on 29 December 2026 UTC

The timing session began 23:59 UTC the preceding day. Same normal profile and live gates as 70545, including the same Midday command and unavailable independent environment readback. The session-local follow camera targeted the prior two poses. The recorded eyes matched with angle component errors below 0.000001. Each hold was 45 seconds. Both had only focused visible active flags on recorded iterations at 3456×2168. The arrival warning pointed to one incomplete mirror terrain capture at 00:00:06, followed by complete publication at 00:00:07. No additional main admission waits in either hold. All 47 waits (518.004 ms combined) had accrued by arrival. No new Instruments or GPU capture.

| Timing view | Main / mirror shadow invocations | Large final cascades | Median main batches | Frame counter advances per second | p95 consecutive interval ms | Above 98 ms / consecutive intervals |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Entrance | 647 / 345 | 338 worker | 11,344 | 14.40 | 104.14 | 54 / 643 |
| Reverse | 639 / 0 | 418 worker | 10,678 | 14.22 | 117.22 | 83 / 635 |

Every observed large final cascade encoded and submitted. No shadow accounting declines. No failed command completion in recorded events. Telemetry dropped 203 events to contention, no full-ring, byte-budget, I/O or pending committed commands at cutoff. Final periodic counters recorded 3,034 independent and 784 borrowed probe encodes for the same numbers of calls, no failed or canceled main shadow worker jobs, 1,138,822 recipe restores, 2,911,355 residency attempts including 2,261,306 successes and zero exceptions. Three optional cohort attempts failed to publish. Do not equate this with a missing required draw.

Using the same approximate matching method against 70545, 165 entry and 232 reverse pairs had median final cascade CPU capture of 5.22 → 5.16 ms and 6.12 → 4.75 ms. The full ordinary probe span moved from 16.29 to 15.95 ms and 17.13 to 15.73 ms. No exact count matches. In the 70547 intervals between display ends above 98 ms with one recorded main shadow invocation, 35 of 39 entrance and 61 of 63 reverse intervals contained a large probe tail. The respective ordinary update medians were 31.62 and 42.19 ms compared with 5.69 and 9.17 ms in shorter intervals. Main shadow owner medians were 19.68 and 15.08 ms compared with 20.31 and 16.59 ms. Large probe geometry remains costly even with encoding overlapped.

The 70547 driver allocation peaks sampled in the two holds were 16,243 and 14,501 MiB, versus 16,583 and 14,747 on 70545. The retained charged source estimates peaked at 416 and 484 MiB with at most 8,192 entries. These are overlapping allocation views, not process RSS or a leak test. Periodic samples cannot establish the true maximum or attribute a memory change to this patch.

For a second pacing measure, the first and last periodic reports wholly inside each timing hold give the following deltas. Timestamps have one-second resolution. These are counts reported by the viewer, not a hardware display measurement. The dropped counter did not advance in any of these spans.

| Build | Entrance real / generated presented | Reverse real / generated presented | Midpoints withheld at entrance / reverse |
| --- | ---: | ---: | ---: |
| 70543 | 584 / 413 over 40 s | 568 / 374 over 40 s | 25 / 48 |
| 70545 | 579 / 412 over 40 s | 571 / 388 over 40 s | 12 / 37 |
| 70547 | 581 / 437 over 40 s | 573 / 395 over 41 s | 13 / 25 |

The 70547 timing run reported a full deferred display and a previous-epoch interruption during arrival. One drop was already counted by the end. Both holds still reported intermittent history ingestion when a generated midpoint exceeded the real-copy hold budget. No threshold was changed. The repeated last failure during the holds is marked old epoch with native status 4 and error 0. No new main command failure, cancellation or worker failure observed.

A second 70547 session used ordinary logs and the same camera setup. It reached the intended destination at 00:02:52 UTC. Four terrain handler exits on arrival preceded complete mirror publication at 00:02:54. The 46 main waits totaling 363.075 ms were unchanged throughout the holds. All recorded camera positions and orientations matched the 70545 fixed-view run. Both 70547 runs reported the same 12 graphics controls and effective Spatial path as the previous pair.

| 70547 | Entrance original / displayed FPS (5 samples) | Reverse original / displayed FPS (4 samples) |
| --- | ---: | ---: |
| Local timing enabled | 14.22 / 23.76 | 13.54 / 21.30 |
| Ordinary log | 13.93 / 23.62 | 14.07 / 23.57 |

Each snapshot covers approximately one second. The ordinary-log entrance mean is slightly lower for original frames and nearly unchanged for displayed frames versus 70545. The reverse mean is higher for both. Overall improvement remains unproved. Timing and ordinary sessions both ended with normal Quit and process exit. Single-segment watcher copies matched all 838,486 and 356,280 bytes (3,360 / 2,097 lines, 154 / 147 warnings). No critical watcher, error or crash indicator. Both had 26 material failures, 14 / 13 texture HTTP failures and 11 / 7 unattributed timeouts. The ordinary session also logged a dropped plugin shutdown message when LLPluginMessagePipeOwner had no pipe during media startup. The embedded NULs were preserved in the raw log. Its user-visible significance is unconfirmed. No blanket waiver.

Keep PPD-918 open. The next comparison needs equivalent mirror visibility, ordinary probe geometry and environment verification. The measured remaining long intervals concentrate in the preparation of heavy faces, including geometry and material capture before the worker can start. Do not trade away coverage or raise the display budget. Verify spill counts for the live draw variants when a suitable owner-approved replay is available. The branch and all review builds remain local.

### Combined publication authorization · 29 December 2026 UTC

The owner explicitly requested push, merge to main and release of the combined 70547 work. Source 1705de022a follows 55b890b790 with the HDR and display fixtures, Spatial and Temporal repairs, Studio tools and travel UI, water transition, event dispatch and dense-scene changes (#203–208 and the travel portion of #200). Subsequent edits contain documentation and release notes only. Retain the open problems and individual review boundaries. Publication approval does not establish a uniform FPS gain, a successful handoff in the original failure case or visual acceptance.

The documented single-display cue preserves a repeatable way to diagnose deferred presentation under PPD-924. Strict same-call display admission cannot observe that path. The guarded opt-in has tests and no controller on an ordinary launch. Water wait summaries and teleport stage messages distinguish a delayed texture from missing simulator progress without recording message bodies. Private route drivers, samples, traces and packages stay outside the source tree.

The [previous Alpha 35 run](https://github.com/levdarkheart-lgtm/ReziumViewer/actions/runs/52265504787) never acquired a hosted runner and published no tag or release. The last published build was Alpha 34. Use the reviewed main merge SHA, its actual revision and the Rezium Viewer channel for the manual release. Check the workflow result and assets separately from source promotion.
