# Issue 203 · HDR output and invalid input tests

[Issue 203](https://github.com/levdarkheart-lgtm/ReziumViewer/issues/203) covers PPD-847. The isolated test branch starts from 55b890b790b5251305f61184f96f527812f0c5bc, the merge of PR 202. Its tree equals 1771f8011e. No viewer or shader change is planned.

## Baseline on December 28, 2026

On the Apple M1 Max under Metal API validation, the unchanged almetal_tests executable with SHA-256 5d66a80ae9255fa6132e7eb99d73ae3e8bedabad2907a4822da2b071534e215c reproduced all four cases and eight failures across 78 cases in the GPU, reference format, finalization admission and legacy post-chain admission groups. Three were visible in the earlier narrow GPU group. The fourth expected reference capture to reject an RGBA16F source in the lifetime test.

## Scope

Keep invalid-input checks using a real unsupported format. In almetal_gpu_test.mm verify normalized legacy glow in linear storage, HDR scope encoding and exact reference content. In almetal_finalize_admission_test.mm verify lifetime including cancellation and reuse under allocation pressure. Run the entire ordinary almetal label serially and distinguish any other failing suites. Keep raw logs private.
