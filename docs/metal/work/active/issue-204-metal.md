# Metal suite follow-up

[Issue 204](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/204) follows [the full run](issue-203-hdr.md). Branch from origin/main 55b890b790 fast-forwarded to the four local issue 203 commits through dd535ea247. The earlier product inputs are unchanged. Doctor identified Apple M1 Max on macOS 27.3.1.

Keep the original physical RGB, motion, detail, coverage, history and positive presentation requirements. PPD-800 and [issue 88](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/88) cover Spatial HDR. PPD-610 covers Temporal foliage. PPD-914 tracks the standalone presentation witness alongside [issue 67](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/67). Use the existing native owners and tests in indra/almetal. Verify with the ordinary Metal suite, both validation layers, separate archive modes and visible surfaces.

A private #203 relink with separate mapping and native callbacks reached the reference successfully. The overlap case then found stale assumptions. Surface can reject the third reservation before the presenter counts a skip. Its worker can submit ordered copies while the GPU is blocked. The fixture omitted the Bridge schedule that proves generated-frame eligibility. Compare the current ordered copies, completed reads and scheduler identity directly. The first run lost window visibility after the first case.

## Local repairs and measured results

On 28 December 2026 the M1 Max ran macOS 27.3.1 and Xcode 27.3. The canonical tests profile used tools/metal/doctor.sh, tools/metal/build.sh bootstrap, configure and build with the five ordinary Metal targets. GPU source f7e4bcbcbf7defbf1398afe597771f619f31afdf retains the [issue 203 HDR and visibility cases](issue-203-hdr.md). Test executable SHA-256 15b67437bd7134b30ab202ccc10c368343c32696f1985991751fb6b293462a2d and built-in Metal library SHA-256 724a684c52e9d39f713667fa42fd1bb30f0c05f69a1908a2e77cc9473d615938 identify the run. The later CPU fixture change 4b59589f07 has no viewer, shader or GPU test inputs.

### Spatial HDR

Both native wrapper and direct Linear MetalFX reproduce the error on a constant channel. In physical scene units 6 yielded an absolute error of 0.0390625 against the 0.024 limit. The earlier normalization study ruled out a global gain. The existing display pass now bounds each scaled RGB channel to the original input's four local texels after restoring linear units at the actual distorted UV. It uses the same mirror boundary before display effects. The SDR, reference and coverage paths retain their existing behavior.

The GPU test reads the unmodified normalized output, checks exact equality against a separate encode and reads the final RGBA16F presentation. Raw MetalFX still misses 2,640 comparisons. Across the original constants the maximum physical error fell from 0.375 to 0.03125. Every final channel must satisfy the original maximum of 0.004 absolute or 0.4% relative error and highlights must stay above white. Odd and even dimensions, slopes and a sharp plateau check that in-range detail survives. These checks cover GPU textures before compositor and panel processing.

### Temporal foliage

Using identical textures, jitter and history on 144 worlds, a separate MetalFX invocation reproduced every raw RGB component. The plain glow-alpha resolve also had zero RGB differences. Exposure and jitter variations did not restore coverage. A preliminary replay with a structure layout mismatch was discarded. After correcting that mismatch the standalone replay reproduced the baseline. A wider reconstruction footprint missed the 75% settling gate at 0.004242, above 1/255. Tighter rejection alone also failed. Twelve private shader variants compared sample footprint, history weight and contrast bounds. The local renderer contains one rule and no tuning switches.

The MetalFX Temporal resolve integrates nearby stationary linear samples into one per-stream RGBA16F texture. Motion and reactive checks cover all four contributors. A reset discards the previous state. The original jitter-corrected alpha and optional sharpening contribution are preserved. The scaler checks the command, all four resource identities and jitter before admitting a single update. Existing command submission, cancellation and retention own this state. The history costs eight bytes per output pixel, about 63.3 MiB at 3840 × 2160. It adds texture traffic within the existing draw. No extra production pass, readback or CPU wait was introduced. Performance in a live world has not been measured.

Seed 847 with Metal API and shader validation gave the following GPU measurements. The original limits apply to the production resolve and independently calculated CPU resolves of both native and direct MetalFX output. The raw intermediate remains a separate control and still misses those quality limits. Each main world also checks direct CPU versus GPU mean RGB error within 1/1024.

| Palm sequence | Minimum area | Minimum recall | Edge change | Error after 18 worlds |
| --- | ---: | ---: | ---: | ---: |
| Raw MetalFX 67% | 0.71677 | 0.82695 | 0.004553 | 0.006022 |
| Resolved 67% | 0.95976 | 0.99145 | 0.001402 | 0.001964 |
| Resolved 75% | 0.96351 | 0.99305 | 0.001138 | 0.003620 |
| Resolved perspective with 360 warm worlds | 0.95980 | 0.99157 | 0.001381 | 0.002814 |
| Required | ≥ 0.85 | ≥ 0.90 | ≤ 1/255 | ≤ 1/255 |

Other gates include p95, precision, maximum area, energy, coverage changes, old history and 36-world settling. Motion, reaction, camera cuts and duplicate resolution with abandonment each restored the exact unsharpened native RGB after observing nonzero stationary correction. The 21-case focused run passed 28,343,413 assertions including sharpening, orchestration, HDR and foliage.

### Standalone presentation

The revised test observes layer mapping separately. For both drawables it compares the Surface timestamp directly with Metal and requires exactly one callback from each. Only the next positive timestamp qualifies as the reference. The pressure test exercises the actual presentation schedule and asserts that the third enqueue is skipped, both slots stay occupied and neither copy completes behind the GPU gate. Both accepted reads must retire. The hard cut and resize checks publish the ticket on either side of invalidation to require exactly zero or one previously admitted reader and zero stale presentations.

A preliminary foreground relink passed the two formerly failing cases with 1,104 assertions. After adding separate before/after invalidation cases, macOS locked. The first foreground attempt on the final binary passed 12 cases and skipped seven. A locked screen cannot prove display.

### CPU and packaging checks

The direct reconstruction_eligibility_test.py and interpolation_admission_test.py programs passed 1,012 and 4,688 checks. During the additional native_graphics_preferences_test.py check, the first invocation lacked Boost's include directory. With the canonical tests profile's vcpkg include path, the generated source on origin/main and f7e4bcbcbf was byte-identical and both failed at the missing ALProbeMips dependency. Including the whole native policy in isolation also hit an unrelated signedness diagnostic. The CPU fixture now provides the same controlled status boundary as its existing display inputs. The unmodified production draw method and packaged strings run through active, paused and disabled probe states alongside HDR headroom. All 1,388 checks and the graphics packaging checks passed under ASan and UBSan.

## Build and full run

The first development configure picked up b9f0d439b7 while the Temporal changes were in progress. After it finished, a second AL_METAL_MODE=development tools/metal/build.sh configure and build --target alchemy-bin embedded 4b59589f077a6c3ff159f622a55e6a1ad36071a8 in Rezium Viewer 26.4.0.70507. Executable SHA-256 a7b97ffa91070103b2326862ffc7cb34066f50b817f73b298cc6980481c322bb. The packaged shader library matches the tests byte for byte. tools/metal/verify_app.sh checked 12 ARM64 Mach-O files. Deep strict ad hoc signature and static verify_release.py checks passed, including SDK 27.3, deployment target 26.0, owned imports, PNJ2K 0.3.0 ABI 7 and embedded source. The verifier used the local version with the required alpha1 suffix. No tag or release was created.

The ordinary CTest inventory contains 140 groups. The combined manual entry duplicates the file groups and stays outside ordinary selection. The file groups ran serially under both validation layers in the tests profile. The archive group ran under each required instrumentation mode. R points to the private evidence directory.

```sh
export AL_METAL_MODE=tests MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1
T=build-Darwin-ninja-os-arm64-tests/almetal/Release/almetal_tests.app/Contents/MacOS/almetal_tests
env -u MTL_SHADER_VALIDATION -u MTL_SHADER_VALIDATION_DEFAULT_STATE -u MTL_SHADER_VALIDATION_ENABLE_PIPELINES "$T" '[pipeline-cache-disk]' --rng-seed 847
"$T" '[pipeline-cache-instrumented]' --rng-seed 847
MTL_SHADER_VALIDATION_DEFAULT_STATE=none MTL_SHADER_VALIDATION_ENABLE_PIPELINES=cache_selective_compute "$T" '[pipeline-cache-selective]' --rng-seed 847
tools/metal/build.sh test -L '^almetal$' -E '/almetal_pipeline_cache_test$' --parallel 1 --output-junit "$R/full.xml"
```

All ten cache cases passed. Eight disk cases verified 13,121 assertions. Instrumented and selectively instrumented tests verified another 882 and 98. The 300-second timeout stayed in place for the remaining ordinary file groups. Water passed in 147.05 seconds and glass in 186.14 seconds. The 67%, 75%, raw and perspective palm measurements matched the focused run exactly.

### Final receipts and pending display check

The serial run finished in 925.09 seconds with exit 0. Of 139 CTest entries, 138 passed and the pressure group skipped. The full log also records two skipped cases in the passing surface group. Across the complete ordinary selection including the three archive invocations, 869 Catch2 cases passed, seven skipped and zero failed. Four stray-case guards passed separately. The complete log contains 134,148,636 passing assertions including setup assertions in skipped cases. No group timed out. HDR finite values passed in 48.91 seconds. The two settlement observer failure messages are deliberate exceptions in almetal_shadow_extended_test.mm, which checks both failure counts and continued delivery to the second observer.

Private negative controls used a byte-identical executable in a separate test bundle. A locally compiled library bypassed the spatial range correction and set the stationary blend to zero. With seed 847 and both validation layers, 22,604 final-color comparisons in the Spatial constant case and 22 checks across the two 67% and 75% foliage cases failed. The same three cases passed all 360,364 assertions in the original bundle. Production and test executable and shader hashes matched again. The auxiliary CTest run passed newview/native_graphics_preferences, newview/reconstruction_eligibility and newview/interpolation_admission. The first metadata validation found the PPD counter still at 915. Advancing it to 916 restored the contiguous index. The strict graphics audit scanned 3,705 files with zero blocking findings or scan errors.

The owner's existing 70492 session stayed open. The actual session log was scanned from startup and followed from 16:18 UTC to handoff. PNJ2K 0.3.0 floating-point decode was identified. Repeated HTTP timeouts were present. No ERROR, FATAL or nonzero main renderer failure count was observed. This session provides no runtime evidence for 70507. Startup predates this work and Quit has not been observed. No login, installation, private evidence upload or performance claim.

### Unlocked display follow-up

The existing 70492 log watch reached Goodbye and stopped at 17:23:02 UTC, without ERROR or FATAL. No viewer remained. On the first foreground run of the original suite binary the two surface cases and four of five pressure cases passed. The visible, active window had a zero native callback on its second drawable as well as a matching zero Surface callback. A fixed number of initial drawables was insufficient to prove layer mapping.

The pressure fixture now waits for a verified positive native mapping timestamp inside the existing three-second limit. Each mapping attempt still requires a successful GPU command, valid graph, one callback from each observer, identical native and Surface times and a visible window. The separate measured reference has a single attempt. It must be positive and strictly later than mapping. No renderer or release workflow changed.

Rebuilt the five test targets and launched both complete test files three times in the foreground with seed 847 and MTL_DEBUG_LAYER=1 and MTL_SHADER_VALIDATION=1. Each run passed all 19 cases with no skips (121,065, 121,065 and 121,044 assertions). Counts include the mapping observations. The new executable SHA-256 is b08b2d1a96ee64793846a50f7427a91f18762fb9abaa8eb79af4c87b4a7fb698 and the library hash is unchanged. The ordinary suite and these focused reruns cover all 876 cases, across two test binaries. The release workflow only builds and verifies the app and runs tooling checks. The native PR workflow selects separate CPU tests. Neither currently invokes these display cases. Keep this local foreground qualification separate from hosted builds. Owner image and cost review remains pending.
