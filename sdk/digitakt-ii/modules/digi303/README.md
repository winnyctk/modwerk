# Digi303 (development)

Original acid bassline synth prototype for Digitakt II OS 1.17, core 1.1.
Target machine ID 8. Do not install with another machine:8 package.

The portable reference voice is in reference/voice.c. The native SRC
descriptor is in src/main.c. The SHARC player and package are not yet
implemented; this directory intentionally has no active build manifest.

SRC mapping: A tune, B waveform, C cutoff, D sample slot (inherited),
E resonance, F envelope modulation, G decay, H level.
The inherited parameter ranges and note/gate transport need validation.
Accent and slide are reference-engine features, not yet native controls.

Design inspiration: https://github.com/mo0kid/DW-303 (GPL-3.0-or-later).
The current voice uses original approximate synthesis, not DW-303 code.

Host smoke test:
```sh
cc -std=c99 -Wall -Wextra -O2 reference/test_voice.c -lm -o /tmp/digi303-test
/tmp/digi303-test
```

Before enabling USB packaging: implement and assemble the SHARC player,
verify output format and per-voice state allocation, test note pitch,
retrigger, locks, accent, slide and release, and check coexistence with
other modules. No hardware verification has been performed.
