/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <assert.h>
#include <stdio.h>
#include "voice.c"

int main(void) {
    for (int wave=0; wave<2; ++wave) {
        digi303_voice v = {0};
        digi303_note(&v, 45, 1, 0);
        float energy=0;
        for(int i=0;i<48000;++i) {
            float y=digi303_sample(&v,48000,wave,500,.8f,3,.2f,.06f);
            assert(isfinite(y) && fabsf(y)<=.701f);
            energy+=y*y;
        }
        assert(energy>1.f);
        float old=v.pitch;
        digi303_note(&v,57,0,1);
        assert(v.pitch==old);
        for(int i=0;i<48000;++i)
            digi303_sample(&v,48000,wave,500,.8f,3,.2f,.06f);
        assert(fabsf(v.pitch-v.target)<.1f);
        digi303_release(&v);
        for(int i=0;i<24000;++i)
            digi303_sample(&v,48000,wave,500,.8f,3,.2f,.06f);
        assert(v.amp<.001f);
    }
    puts("Digi303 reference smoke test passed");
    return 0;
}
