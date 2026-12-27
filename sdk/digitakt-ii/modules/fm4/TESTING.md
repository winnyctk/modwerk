# FM4 0.1.0-experimental
Host checks. From this folder run

    node prototype/test.mjs
    clang -Wall -Werror -I../../../machines/digitakt-ii/include src/main.c prototype/slot.c -o /tmp/fm4-test && /tmp/fm4-test

Passed on Intel macOS with Node 24.24.0. Checked four different signal paths, 12 preset/pitch combinations, finite bounded output, release and A440. The isolated type 10 record passed name and knob checks and cross-compiled with m68k-elf-gcc. A simulated browser keyboard produced samples and returned to silence for all presets.

Private build: host admission and source-level DSP checks passed. See FM4.md at the source root for the paired Digikit test report and remaining checks.

## FM4B physical Digitakt II trial

Controller b4b2f45c, package 7194cc279c7852a2a98c786e57d5acb149b8365c63262c8d1a20d75ed0190f4d. The private host tool now interprets bit 2 of the pending machine mask as slot 10. USB RAM test acknowledged by DSP, 19 modules live during the 30-second trial. Rollback confirmed the original active hash, DSP readiness and identical 18 live and stored module entries. No persistent install. This check covers transfer and rollback only.

Owner listening and panel observations pending.

## 0.1.5 experimental
The compiled player passed the local eight-routing and operator checks. The host loader accepted the package. The Digitakt II reported the saved module live and DSP ready with 18 other modules unchanged. USB status does not verify sound. Package SHA-256 `62ff0afa90b2b99604526665a4e40bce84845fc7e7396e992102cfbe84abf6be`.
