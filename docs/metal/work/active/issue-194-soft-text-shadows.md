# Soft text shadows on Metal

[Issue 194](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/194) · Owner-approved default · 2026-12-27

Build 70355 uses source `a5a55a7c9f`, including implementation `87931db386` on top of `dce88d6cb4`. That build was opt-in. The owner subsequently selected the single-quad filter as the default. Set `RenderMetalSoftTextShadows` to false in Debug Settings to restore the five-quad shadow. An explicit saved override still takes precedence. Existing requests for ordinary drop shadows and unshadowed text stay on their original path, including avatar name tags.

## Scope

- `LLFontGL::renderBytes` draws a single expanded quad for an eligible black soft shadow. The Metal shader samples the bound atlas at the five original offsets. A space without a bitmap contributes no shadow. The foreground stays on its own pass. Scaled UI transforms, synthetic slant or bold, depth-tested text and nonstandard blending keep the existing geometry.
- `LLFontTextCache` rebuilds when eligibility changes. A captured underline stays out of the filter and keeps the foreground colour across hover and fade.
- The initial offscreen comparison caught a large opacity discrepancy. Combining the five opacities and applying SrcAlpha to alpha only once changes the result. The offscreen RGBA variant reads the destination in tile memory and applies the five blends in order. The layer and RGB-only paths use combined coverage. No added render target or pass.

## Qualification

The font fixture compares every RGBA8 channel on a coloured backdrop at standard and Retina scales. It covers small, medium and large text, regular and italic faces, emoji, underlines, cache replay, colour changes, fallbacks and switching the setting in both directions. The original filter rounds after each of five blends. The combined filter rounds at the end. The test allows at most three 8-bit levels per channel, and requires exact replay within each mode and unchanged masked alpha.

Release checks passed on M1 Max for the font and UI groups, ordered UI replay, the built-in shader list and native UI layout. The focused case also passed with Metal API and GPU validation. The first scale test leaked the test display scale and the initial RGB-only test set a mask before the previous capture restored it. Both fixture errors were corrected. The separate linear-display sample had a small half-float difference. Neither sample was bit-exact across modes.

Four local offscreen comparisons used the same twelve labels and draw count, in both A/B/B/A and B/A/A/B order. Direct CPU cost fell. Warm cache replay took slightly more CPU in all four runs. GPU variability prevents a reliable overall speed claim. The first development timing probe did not advance logical frames and was discarded. Scored runs use normal frame retirement. No viewer FPS result was collected.

## Default and rollback

Both the font initializer and the viewer setting enable eligible soft shadows by default. The runtime control remains for compatibility and immediate rollback if text looks wrong. The ellipsis regression covers both the default and the five-quad path. Offscreen checks cannot establish whole-viewer frame rate, direct window presentation or live interpolation quality.
