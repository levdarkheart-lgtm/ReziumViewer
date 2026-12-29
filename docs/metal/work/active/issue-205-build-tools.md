# Studio Build Tools header

[Issue 205](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/205) tracks PPD-916 from the 28 December Build Tools screenshot. Keep the image and account information private. The isolated branch started at origin/main 55b890b790b5251305f61184f96f527812f0c5bc and fast-forwarded to 05695f26a466731c612c1c6844e66d30f3e4786e to retain the local [issue 204 GPU work](issue-204-metal.md) including the foreground retest.

The owner image shows Focus overlapping the three frame buttons. The toolbox has no expanded title, a localized short title, and legacy_header_height of 18. The inherited header is 25 points, so the existing XML receives just seven points of additional space. Studio moves the frame buttons into that first column. Retain the five original tool buttons, tool callbacks, status row and Classic geometry. Use the existing floater header layout in indra/llui and test both Studio palettes in the appearance checks. No change to world rendering or release jobs.

## Layout and regression coverage

On 28 December 2026, 373a4292cb520e41e65499e0164610d94135a925 reserved the complete 25-point header during Studio floater construction. The localized short title supplies the expanded title, with the existing English heading rules. The first toolbar button starts 29 points from the top, leaving four points below the header. The palette grows from 695 to 713 points and retains its internal spacing. Classic retains the 11-point inset. The change only applies to top-drag palettes that display a title, specify a legacy header and have just a short title. Build Tools is the only matching shipped layout. The palette saves position and is nonresizable, so saved dimensions cannot override its new height. There is no new per-frame work.

The appearance test instantiates the shipped layered XML through the status row. It checks all five tool buttons against close, minimize and collapse in scaled screen coordinates. It also checks the action names delivered to the test callback, ordering, status clearance, title, collapsed label and restored geometry. The test stops before the live selection editors. During test development, protected child removal failed to compile and an absent audio callback caused button and collapse failures in the standalone test process. The test now uses public XML child deletion and silent test callbacks. Viewer audio is unchanged.

A private relink of the final test with the preceding llfloater.cpp produced the original Focus versus Close overlap at 1×, 1.5×, 2× and 2.5× in Graphite and Midnight. Classic passed. The fixed library passed all three appearance checks. A separate local probe selected each of the 12 shipped floater_tools.xml languages and its expected titles with the same library. All 36 language and skin pairs passed at all four scales, including collapse and restore. These are geometry and callback checks. Owner review of the rendered palette in Edit mode remains open.

## Display and release checks

The [foreground GPU results](issue-204-metal.md) cover the seven cases previously skipped. Both full display test files passed 19 of 19 three consecutive times on this Mac with the Metal API and shader validation layers enabled. Combined with the preceding ordinary run, this covers 876 cases across two test binaries. The display setup waits for proof of a real presented drawable before the single measured frame. Its timestamp must be positive and strictly later. Existing image thresholds are unchanged.

At 55b890b790 the [release job](../../../../.github/workflows/tag-release.yaml) uses AL_METAL_MODE=release. The [build driver](../../../../tools/metal/build.sh) enables native tests only in tests mode. The [PR job](../../../../.github/workflows/native-pr.yml) selects CPU tests. Neither requests the foreground display fixtures. A hosted build needs no visible display for these seven tests. Keep foreground hardware verification on the local Mac. No workflow changed or ran remotely for this review.

The six translator tests passed. The initial Python tool run passed 321 with one optional serializer fixture absent. A verified local almetal_tests run of [diagnostic-cost] generated a private synthetic 96-command stream and passed 7,732 assertions. Repeating python3 -m unittest discover -s tools/metal/tests -v with AL_QUIET_DIAGNOSTIC_SERIALIZED_FIXTURE pointing to cost-native-0.jsonl passed all 322. The translator manifest, Python compilation, shell syntax and strict graphics source audit passed.

## Local review build 26.4.0.70511

On the Apple M1 Max with macOS 27.3.1 and Xcode 27.3, the canonical doctor, bootstrap, configure and build steps succeeded in AL_METAL_MODE=tests. The linker reported ignored duplicate libraries. The application and five selected tests completed successfully.

```sh
export AL_METAL_MODE=tests
tools/metal/doctor.sh
tools/metal/build.sh bootstrap
tools/metal/build.sh configure
tools/metal/build.sh build --target llui_libtest xui_overlay_check alchemy-bin
tools/metal/build.sh test --parallel 1 -R '^llui/appearance_|^xui_overlay_check$|^newview/studio_resources$'
```

The embedded source is 373a4292cb520e41e65499e0164610d94135a925. The executable SHA-256 is 833c7ed99d1a8a8c3db1e6a2dbbf3bbdd0f347998bd9e07abc5d1ed09b2ce47a. The Metal library SHA-256 is 724a684c52e9d39f713667fa42fd1bb30f0c05f69a1908a2e77cc9473d615938 and the file is byte-identical to the one exercised by the display tests. All 241 Studio skin and localized Build Tools resources matched source. tools/metal/verify_app.sh checked 12 arm64 slices. The deep strict ad hoc signature and tools/metal/verify_release.py checks passed, including the pinned PNJ2K 0.3.0 ABI 7 receipt and embedded source. The verifier received 26.4.0.70511-alpha1 solely for its required version syntax. No tag was created.

The tests-profile application remains in the issue worktree under build-Darwin-ninja-os-arm64-tests/newview/Release. The app has not been installed, launched or published. The owner can check the first tool, title and leading buttons in Edit mode and after collapsing and restoring the palette. The earlier Metal image and cost review also remains open.
