# Issue 198 · Production controls and viewer housekeeping

[Owner review](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/198) ·
Base `3abcb1b55f3bfaad445789fe5aa4eba35fcd88e4` · local branch
`codex/issue-198-housekeeping`.

## Source and invariants

- A · `d8825d17a4`. Remove the unused avatar backlight branch from
  `LLPipeline::setupAvatarLights`, the freeze flag and request clamp from
  `LLViewerLODTexture::processTextureStats`, and the unused attachment marker
  from `LLViewerJointAttachment`. Preserve the edit light and ordinary light
  reset, texture discard bias, downscaling, callbacks, and the inherited
  zero-triangle joint draw.
- B · `390c3ff87d`. Keep `LLViewerWindow::updateWorldViewRect` on the full
  drawable. Remove the inactive sizing branch, unused argument, handle and
  empty XUI placeholder. Preserve scale-only pick updates, camera aspect and
  resize notifications.
- C · `6fc6733ca8`. `LLPipeline::markOccluder` checks the same partition
  eligibility as query submission before setting active bits or adding a group
  and its parent. `LLSpatialGroup::handleChildAddition` shares the partition.
  Occlusion modes remain off, read only and read/write. Remove the unreachable
  higher-mode override. Keep the final query check, probe and object-cache
  decisions and traversal intact. Terrain and bridge interiors stay excluded.
  Media mipmaps are unchanged.
- [Production policy](../../../QUALITY.md#production-controls). The repository
  instructions, contributor guide, PR checklist and changed-source check
  address new dormant code. Review still needs a caller and writer trace.

## Evidence and handoff

The expanded bridge fixture runs the production queue method. With
`python3 indra/newview/tests/lldrawable_bridge_camera_test.py --revision 3abcb1b55f`
the disabled group entered the queue and failed the new check. The same command
without the revision passed all 890 checks under address and undefined behavior
sanitizers. The policy test detects the removed declarations and disabled branch
and accepts an active settings writer. The first tooling run inherited a custom
build channel and found a missing script executable bit. After fixing the mode
and restoring the normal test environment, 321 tests passed. One optional
retained-stream fixture was unavailable.

Before acceptance, verify the ARM64 review app and focused window, attachment,
texture and query tests. Check ordinary avatar and attachment rendering, terrain,
picking after UI scaling, snapshots, mouselook and hiding the UI in the viewer.
No performance or live visual parity claim.
