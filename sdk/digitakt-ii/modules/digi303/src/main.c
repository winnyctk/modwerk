// SPDX-License-Identifier: GPL-3.0-or-later
#include <mk2/machines.h>

/* Staged descriptor: core 1.1 currently accepts only types 7..10.
 * Do not register until the base and DSP dispatch both support type 11.
 * A remains TUNE, D remains sample slot, H remains level.
 * B borrows SAMPLE play mode; its exact value mapping needs ABI validation.
 */
const struct dt2_machine digi303_machine = {
    .type = 11,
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
