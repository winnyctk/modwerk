// SPDX-License-Identifier: GPL-3.0-or-later
#include <mk2/machines.h>

/* Slot 8 is within the existing core 1.1 machine range.
 * Do not install alongside another module claiming machine:8.
 * A remains TUNE, D remains sample slot, H remains level.
 * B borrows SAMPLE play mode; its exact value mapping needs ABI validation.
 * Registration awaits the native DSP player.
 */
const struct dt2_machine digi303_machine = {
    .type = 8,
    .stands_for = 0,
    .strings = { "Digi303", "D303", 0 },
    .knobs = {
        { "Waveform", "WAVE", 0 },
        { "Cutoff", "CUT", 0 },
        { "Resonance", "RESO", 0 },
        { "Envelope Mod", "ENV", 0 },
        { "Decay", "DEC", 0 },
    },
};
