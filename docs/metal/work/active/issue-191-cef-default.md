# Accelerated CEF paint by default

The owner requested [issue 191](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/191)
and authorized the push, PR and merge. Base `5ca0d5a88e7603f94656ec654242bf35b319de0c`
includes the [issue 20 repairs](issue-20-cef-accelerated-paint.md).
Commit `9c939c0be7082d41362efb9b3e0b51ac995974a4` changes only the
`ALCefAcceleratedPaint` default and help text in `settings_alchemy.xml`.

The viewer should request GPU-shared browser frames when no override is saved.
A saved false value, unsupported Metal import or failed browser registration
selects CPU paint at startup. Changing the setting requires a restart.
The existing accelerated path does not switch to CPU paint after a later
frame delivery or import failure. Direct video and parcel music are unchanged.

## Local checks

- On M1 Max, macOS 27.3 and Xcode 27.3, `tools/metal/doctor.sh` passed with
  two deprecated device property warnings. The first configure could not
  reach GitHub for vcpkg. With network access, `tools/metal/build.sh configure`
  passed in tests mode using the pinned dependencies. The Release build of
  the five test targets passed with a duplicate-library linker warning.
- A byte comparison against the base found only the two expected XML edits.
  The generated CMake settings install rule staged the new file into a private
  copy of preview 70343. Its source at `0b785e101d` differs under `indra/`
  only in this XML. The staged resource matched the candidate. After ad hoc
  signing of the outer bundle, `codesign --verify --deep --strict` and
  `tools/metal/verify_app.sh` passed for all 346 ARM64 slices. This was a
  resource staging check using the existing viewer executable.
- A local test linked against the newly built `llxml` loaded the old and
  staged `settings.xml` files, including `settings_alchemy.xml`. All 18
  assertions passed, covering the changed default, saved opt-out, reload
  and reset. A separate test of the actual C++ initialization condition
  passed all 16 combinations of plugin, setting, import support and receiver
  registration using controlled inputs.
- Four focused CTests passed with Metal API and shader validation enabled.
  They cover `llxml_tests/llcontrol_test`, `newview/media_zoom`,
  `media_plugin_cef/mac_surface_snapshot` and `llplugin/shutdown_handshake_contract`.
  The two rendered Metal cases passed 170 assertions for IOSurface import,
  row orientation, padding and resize.
- `python3 tools/metal/audit_gl.py --mode strict` reported no blockers.
  The first documentation check exceeded the line limit in both state
  indexes by one line. Removing a blank line in each preserved all entries
  and `python3 tools/metal/validate_harness.py` passed.
- `python3 -m unittest discover -s tools/metal/tests -v` ran 314 tests.
  Two macOS fixtures for notifications and process inspection hit sandbox
  restrictions and passed on rerun with host access. In total 313 passed
  and one optional recording test was skipped.

Reproduce the focused checks after test-mode configuration with the pinned
dependencies available. Each build and test command below exited zero.

```sh
export AL_METAL_MODE=tests
tools/metal/build.sh build --target cef_mac_surface_snapshot_test \
  llplugin_shutdown_handshake_contract_test almedia_zoom_tests llxml_tests almetal_tests
export MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1
tools/metal/build.sh test -R '^(media_plugin_cef/mac_surface_snapshot|llplugin/shutdown_handshake_contract|newview/media_zoom|llxml_tests/llcontrol_test)$'
build=build-Darwin-ninja-os-arm64-tests
"$build/almetal/Release/almetal_tests.app/Contents/MacOS/almetal_tests" \
  '*IOSurface media ingress*,*odd browser frames*'
```

## Live checks still open

Compare moving in-world browser content with the setting on and off across
restarts. Check odd-sized resizes, pointer alignment, tab closure and texture
replacement. Keep PPD-092, PPD-128 and PPD-655 through PPD-657 open for
live review. No viewer launch, in-world assessment or speedup claim.
