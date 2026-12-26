/* SPDX-License-Identifier: GPL-3.0-or-later
 * Original Digi303 reference voice; not a port of DW-303 circuit equations.
 * Host-side prototype, not yet connected to the SHARC player ABI.
 */
#include <math.h>

typedef struct {
    float phase, pitch, target, env, amp, accent, z[4];
    int gate;
} digi303_voice;

static float clamp(float x, float lo, float hi) {
    return fminf(hi, fmaxf(lo, x));
}

void digi303_note(digi303_voice *v, float midi, int accent, int slide) {
    v->target = 440.f * powf(2.f, (clamp(midi, 0.f, 127.f)-69.f)/12.f);
    if (!slide || !v->gate) {
        v->pitch = v->target;
        v->env = 1.f;
    }
    v->accent = accent ? 1.f : 0.f;
    v->gate = 1;
}

void digi303_release(digi303_voice *v) { v->gate = 0; }

static float blep(float t, float d) {
    if (t < d) { t /= d; return t+t-t*t-1.f; }
    if (t > 1.f-d) { t = (t-1.f)/d; return t*t+t+t+1.f; }
    return 0.f;
}

float digi303_sample(digi303_voice *v, float sr, int square,
                     float cutoff, float resonance, float envmod,
                     float decay, float glide) {
    if (sr < 8000.f) return 0.f;
    float g = 1.f-expf(-1.f/(sr*clamp(glide,.001f,1.f)));
    v->pitch += g*(v->target-v->pitch);
    float d = clamp(v->pitch/sr, .000001f, .45f);
    float t = v->phase;
    float x = 2.f*t-1.f-blep(t,d);
    if (square) {
        float t2 = t+.5f; if(t2>=1.f) t2-=1.f;
        x = (t<.5f?1.f:-1.f)+blep(t,d)-blep(t2,d);
    }
    v->phase += d; if(v->phase>=1.f) v->phase-=1.f;
    v->env *= expf(-1.f/(sr*clamp(decay,.01f,4.f)));
    float hz = clamp(cutoff*exp2f(clamp(envmod,0.f,5.f)*v->env*(1.f+.5f*v->accent)),20.f,sr*.15f);
    float a = 1.f-expf(-6.283185307f*hz/sr);
    float feedback = clamp(resonance,0.f,1.f)*3.6f;
    x = tanhf(x-feedback*v->z[3]);
    for(int i=0;i<4;i++) {
        v->z[i] += a*(x-v->z[i]);
        x = v->z[i];
    }
    float target = v->gate ? 1.f : 0.f;
    v->amp += (1.f-expf(-1.f/(sr*(v->gate?.003f:.025f))))*(target-v->amp);
    return tanhf(x*(1.f+.5f*v->accent))*v->amp*.7f;
}
