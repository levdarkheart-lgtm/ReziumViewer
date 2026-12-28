# Metal suite follow-up

[Issue 204](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/204) follows [the full run](issue-203-hdr.md). Branch from origin/main 55b890b790 fast-forwarded to the four local issue 203 commits through dd535ea247. The earlier product inputs are unchanged. Doctor identified Apple M1 Max on macOS 27.3.1.

Keep the original physical RGB, motion, detail, coverage, history and positive presentation requirements. PPD-800 and [issue 88](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/88) cover Spatial HDR. PPD-610 covers Temporal foliage. PPD-914 tracks the standalone presentation witness alongside [issue 67](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/67). Use the existing native owners and tests in indra/almetal. Verify with the ordinary Metal suite, both validation layers, separate archive modes and visible surfaces.

A private #203 relink with separate mapping and native callbacks reached the reference successfully. The overlap case then found stale assumptions. Surface can reject the third reservation before the presenter counts a skip. Its worker can submit ordered copies while the GPU is blocked. The fixture omitted the Bridge schedule that proves generated-frame eligibility. Compare the current ordered copies, completed reads and scheduler identity directly. The first run lost window visibility after the first case.
