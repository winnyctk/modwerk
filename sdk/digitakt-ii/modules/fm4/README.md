# FM4
An original four-operator FM synthesizer by @winnyctk for Digitakt II. This experimental branch requires the private FM4B base with slot 10. The browser demo covers the original four algorithms. On hardware, knob D controls detune from 0 to 50 cents.

Open prototype/index.html locally. Choose Sub bass and hold A. Increase depth for bite, then shorten decay for a pluck. Choose Glass bell and try a ratio just above 3.5. Hold a note while changing feedback. Use the octave buttons before playing the next note.

In the browser, A tunes in semitones. B selects a routing. C adds feedback around operator 4. D is reserved and unused. E sets the ratio of operators 2 and 4 relative to 1 and 3. F sets depth in radians. G sets its exponential decay time in seconds. H sets output gain. Operator 3 is an octave above 1. The browser has its own short amplitude attack and release.

- Stack chains 4 into 3 into 2 into 1.
- Pair mixes 2 into 1 and 4 into 3.
- Fan sends 2, 3 and 4 into 1 in parallel.
- Fork sends 4 into both 2 and 3, then their average into 1.

Target access after integration is FUNC + SRC, select FM4 after GRID and confirm with YES twice. Verified with the virtual panel. Slot 8 remains reserved for Analog Drums. Reassign older FM4A kits manually in an emulator copy.

## Digitakt II FM4 0.1.4

Press SRC again while viewing FM4's first SRC page. A through D set operator levels 1 through 4 (LEV1–LEV4). E through H blend each operator toward its second harmonic (HRM1–HRM4). Each control runs from 0 to 15. For the original tone, set levels to 15 and harmonic blends to 0. These are temporary per-track settings shared across kit changes. Saving a kit does not save them.

## 0.1.5 private preview
On SRC 1 turn B clockwise beyond FORK. The four additional routings use temporary per-track state and revert to FORK on reload. Changing the underlying algorithm away from FORK clears the extension.

- WAVE chains 4 into 3, then sends 3 to both 2 and 1.
- DUAL averages 4 and 3 into 2, which modulates 1.
- TRIO mixes 4-modulated 3 with independent 2 and 1.
- MIX averages all four in parallel. Depth and modulation decay have no effect here.
