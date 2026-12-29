# Issue 203 · HDR output and invalid input tests

[Issue 203](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/203) covers PPD-847. The isolated test branch starts from 55b890b790b5251305f61184f96f527812f0c5bc, the merge of PR 202. Its tree equals 1771f8011e. No viewer or shader change is planned.

## Baseline on December 28, 2026

On the Apple M1 Max under Metal API validation, the unchanged almetal_tests executable with SHA-256 5d66a80ae9255fa6132e7eb99d73ae3e8bedabad2907a4822da2b071534e215c reproduced all four cases and eight failures across 78 cases in the GPU, reference format, finalization admission and legacy post-chain admission groups. Three were visible in the earlier narrow GPU group. The fourth expected reference capture to reject an RGBA16F source in the lifetime test.

## Scope

Keep invalid-input checks using a real unsupported format. In almetal_gpu_test.mm verify normalized legacy glow in linear storage, HDR scope encoding and exact reference content. In almetal_finalize_admission_test.mm verify lifetime including cancellation and reuse under allocation pressure. Run the entire ordinary almetal label serially and distinguish any other failing suites. Keep raw logs private.

## Wider baseline and scope adjustment

Before editing, the retained build was also run with Metal API validation across the ordinary almetal_tests file groups. Of 133 entries, 125 passed and eight failed. This was an API-only baseline. Three groups explicitly require shader validation too (interpolation pressure, native surface resources and spatial HDR). Temporal foliage stability missed its image-quality limits. The two PPD-847 groups, the developer buffer group and the stray-case guard also failed.

The developer buffer group had the same obsolete rejection for output. Its Metal pipeline stores the original normalized visualization in linear RGBA16F. Added a positive readback and kept the submission-count rejection checks. PPD-913 tracks the separate registration gap. The former unowned file now has its own entry. Its three guarded-visibility tests and the included fragment entries stay active. No test exclusion or tolerance on a pre-existing check changed.

## Local implementation

The repaired suite is at 71320d79333265537d18fd0adb482eaa9ad1e178. Production renderer and shader sources are unchanged. Only the test translation units and the almetal test source list changed outside the ledgers.

- Glow uses two authored half-float texels. Check the linear and nonlinear parts of the sRGB transfer, encoded-space addition, exact normalization of a bright value and direct alpha addition. Interior values allow one half step against independently computed results.
- Display samples compare a 1× and 4× range against the CPU sRGB function, checking black and white endpoints, highlights and fractional alpha. The original 2-to-1 point sampling case now checks the selected pixel.
- Presentation capture must preserve every half bit across a 16 × 12 image with an adjacent-value ramp above 4, the first half above 1, the minimum normal half and fractional coverage. The separate SDR-only presentation call must still reject the float input. The batch test cancels, retries, releases the source before submission and creates a same-size zeroed replacement before checking exact content.
- Developer buffer output checks the clamped channels, one sRGB decode of 0.25 and the original half alpha. All five obsolete negative calls use RG16F in the unsupported position. The developer buffer accepts RG16F for input but rejects it for output.

## Verification

Apple M1 Max. The canonical tests profile used tools/metal/doctor.sh, tools/metal/build.sh bootstrap with four jobs, configure and build with six jobs. Built almetal_tests, almetal_rigged_depth_invariance_tests, almetal_presented_fps_tests, almetal_light_map_normal_tests and almetal_ao_blur_equivalence_tests. The linker reported duplicate libraries. The test binary SHA-256 is cae134b815dba94a9c66e957dea366504488182778c2f1300dbd7c9b95bdde2b. Its builtin Metal library is 93049055cdfa3ea068b59b4946feca00d285b9445ed370306d1e5418b3483d03, matching review 70492. Configuration verified pinned PNJ2K. These synthetic GPU textures exercise no JPEG2000 decoder or viewer session.

The focused run with MTL_DEBUG_LAYER=1 and MTL_SHADER_VALIDATION=1 reported both validation layers active. All 21,257 assertions in ten cases passed. The full command is `AL_METAL_MODE=tests MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1 tools/metal/build.sh test -L '^almetal$' --parallel 1`. Its ordinary population includes all file entries and support targets. The separate manual combined-process rerun duplicates ordinary cases. Hidden benchmark and external-input research cases are outside this correctness run.

### Results on the reviewed test source

The full command ran for 2,557.72 seconds and returned 8. Its JUnit report matches all 140 ordinary entries in CTest discovery. There were 133 passing entries, three failed groups, three timeouts and one skipped group. Some passing entries include individual skips. These counts describe the original invocation. The targeted checks below are separate and do not replace that receipt.

| Group | Cases passed | Assertions passed |
| --- | ---: | ---: |
| Main GPU | 66 | 129,655 |
| Finalization admission | 3 | 2,311 |
| Reference format | 4 | 174 |
| Developer buffer | 6 | 37,734 |
| EDR output | 11 | 6,719 |
| EDR reconstruction | 3 | 285 |
| EDR quality | 13 | 30,348 |
| EDR grading | 16 | 11,920 |
| World visibility | 3 | 617 |

The empty stray guard passed. The old and repaired binaries used the same builtin shader bytes. The focused run and the table overlap. The assertions measure GPU readback, format, transforms and ownership. No physical panel brightness measurement or in-world visual judgment is inferred.

Private negative controls compiled copies of the three changed test files with the same build commands, linking the original production objects. With seed 847 the clean five-case selection passed 4,022 assertions. Removing the bloom input, substituting 1× for 4× scope headroom, dropping a half-value increment above 1, replacing the retry input with zero and altering the developer-buffer green channel each failed its intended case (five failures, 14 failed assertions). Test executable and library hashes matched again after the controls. The private mutations are excluded from source.

### Unchanged failures and test modes

- PPD-800. The MetalFX Spatial fixed64 Linear uniform-color test missed its physical RGB limit. The earlier executable with both validation layers enabled reproduced all 2,640 failed comparisons with identical numerical values. A green component of 6 had absolute error 0.0390625 against a limit of 0.024. The wrapper and direct vendor parity case passed. Keep the 0.4% limit and the [Spatial investigation](issue-61-hdr-feature-compatibility.md) open.
- PPD-610. The same 54 checks in five temporal foliage cases failed in both runs. One measured settling error changed slightly. Coverage, edge stability and detail limits are unchanged. Keep image-quality follow-up separate from half-format support.
- PPD-332 and PPD-458. Instrumented pipelines bypass binary-archive persistence. The global validation run failed seven cache cases and skipped the selective test. Running the file in its intended partitions passed all ten. Eight disk cases with MTL_DEBUG_LAYER=1 and shader validation unset passed 13,121 assertions. The instrumented case with both layers enabled passed 882. Adding MTL_SHADER_VALIDATION_DEFAULT_STATE=none and MTL_SHADER_VALIDATION_ENABLE_PIPELINES=cache_selective_compute passed 98 in the selective case. A separate uninstrumented cache, encoder and library check passed 15 cases with two validation-specific skips.
- The initial foreground-independent run skipped five interpolation pressure cases and two surface presentation cases for lack of visible surfaces. Launching the exact test bundle in the foreground with both validation flags and seed 847 exercised all 19 cases including those seven. All 14 surface cases passed. Two interpolation cases received zero for the first drawable presentation timestamp in three sections. Keep the positive timestamp assertion intact.
- The initial harness check identified a missing citation in the PPD-913 evidence field. The corrected link passes. A private follow-up script attempted to activate a worktree-local Python environment which was absent. Its native test commands used absolute binaries, confirmed both validation layers where requested and produced independent Catch2 reports.

### Direct reruns and remaining work

The 300-second CTest bound expired in three groups. Executed each complete file directly with the unchanged Catch2 arguments and working directory from CTest discovery, retaining both validation layers. The original CTest timeouts remain in the report. No timeout or selection change is shipped.

| Full file | Direct time | Cases passed | Assertions passed |
| --- | ---: | ---: | ---: |
| Temporal water | 355.6 s | 19 | 59,096,146 |
| Temporal glass | 228.2 s | 16 | 515,297 |
| HDR finite values | 46.8 s | 2 | 1,488 |

All three processes returned 0 and logged both validation layers. Glass also logged two CoreAnalytics context warnings. These messages alone do not localize a resource leak. The three direct timings describe those runs only.

The two foreground interpolation failures were at the strict reference-frame assertion in almetal_interpolation_pressure_test.mm line 263. This matches the earlier [standalone presentation evidence](issue-67-presentation-lock.md). The reference callback arrived with time zero before testing interpolated frames. This does not establish a failure of in-world interpolation. In a subsequent comparison with seed 847 on the original and revised binaries, both runs skipped all five pressure cases because the windows were invisible while the Mac was locked. Only the earlier foreground run exercised these cases.

Keep PPD-847 and PPD-913 available for owner review. The strict Spatial HDR and temporal foliage findings need separate rendering work. Preserve the existing standalone presentation limitation. No changes were made to viewer configuration, shipping pixel formats, display algorithms or application packaging.
