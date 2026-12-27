// SPDX-License-Identifier: GPL-3.0-or-later
#include <mk2/machines.h>

static const char *const algorithms[] = {"STACK", "PAIR", "FAN", "FORK", 0};
const struct dt2_machine fm4_machine = {
    .type = 10, .stands_for = 0,
    .strings = {"FM4", "FM4", 0},
    .knobs = {
        {"Algorithm", "ALGO", algorithms}, {"Feedback", "FDBK", 0},
        {"Ratio", "RATI", 0}, {"Depth", "DPTH", 0}, {"Mod decay", "MDEC", 0}
    }
};


#include <mk2/core.h>
#define WORD(a) (*(const volatile uint32_t *)(uintptr_t)(a))
enum { TRACKS=16, NO_TRACK=16, FM4=10 };
static volatile unsigned cents[TRACKS];
// Low nibbles store attenuation, high nibbles store harmonic blend.
static volatile uint32_t ops[TRACKS];
static volatile unsigned char extra[TRACKS];
static const char *const routes[]={"STACK","PAIR","FAN","FORK","WAVE","DUAL","TRIO","MIX"};
static unsigned base_algo(unsigned t){
    return (((const volatile uint16_t *)0x80003362u)[71*t+26]>>8)&3;
}
static unsigned second;
static unsigned page_track=NO_TRACK, dirty, last_view;
enum { KIT_HEADER = 0x34, SOUND_STRIDE = 0x450 };
typedef const volatile uint8_t *Sounds;

static Sounds kit_sounds(uintptr_t kit)
{
    if ((kit & 1u) || kit < 0x40000000u || kit > 0x48000000u - KIT_HEADER - TRACKS * SOUND_STRIDE)
        return 0;
    return (Sounds)(kit + KIT_HEADER);
}

static Sounds active_sounds(void)
{
    return kit_sounds(WORD(0x80004704u));
}

static int is_fm4(Sounds kit, unsigned t)
{
    return kit && t < TRACKS && kit[SOUND_STRIDE * t + 0xa2] == FM4;
}

static Sounds page_kit;
static unsigned selected(Sounds kit)
{
    const uint8_t *ui = fw_pattern_ui;
    unsigned t = ui ? fw_track_at(ui + 0x30) : NO_TRACK;
    return is_fm4(kit, t) ? t : NO_TRACK;
}

static int on_main(const uint8_t *controller)
{
    const uint8_t *top = *(const uint8_t *const *)(controller + 0x18);
    if (!top || top == controller + 0x14) return 0;
    const uintptr_t *view = *(const uintptr_t *const *)(top + 8);
    return view && *view == (uintptr_t)fw_vt_main;
}

static int caption(void *bmp, unsigned x, unsigned y, const char *text)
{
    static uint32_t obj[16];
    static uint8_t expected[1024];
    const uint32_t *head = bmp;
    if (head[1] != 128 || head[2] != 64 || !head[4]) return 0;
    const uint8_t *pixels = (const uint8_t *)(uintptr_t)head[4];
    for (unsigned i = 0; i < 16; ++i) obj[i] = head[i];
    obj[4] = (uint32_t)(uintptr_t)expected;
    for (unsigned i = x - 11; i <= x + 11; ++i) expected[8*i + y/8] = 0;
    fw_textf(obj, fw_font, x, y, 2, "%s", text);
    unsigned mask = 0xf8 >> (y % 8);
    for (unsigned i = x - 11; i <= x + 11; ++i) {
        unsigned offset = 8*i + y/8;
        if ((pixels[offset] ^ expected[offset]) & mask) return 0;
    }
    return 1;
}


// Only the transient voice setup receives D. FM4B still sends MDEC
// separately from its unmodified target in the machine mailbox.
void fm4_frame(int16_t *values, int stride) {
    if (stride != 71) return;
    Sounds kit=active_sounds();
    for(unsigned t=0;t<TRACKS;t++)
        if(is_fm4(kit,t)) {
            uint32_t v=ops[t];
            if(base_algo(t)!=3) extra[t]=0;
            values[t*stride+31]=(v&4095)|(extra[t]<<12);
            values[t*stride+32]=30720-((v>>16)&4095);
            values[t*stride+33]=cents[t]+(((v>>12)&15)<<6)+((v>>28)<<10);
        }
}
void fm4_tick(uint8_t *controller) {
    if(dirty){ controller[0x20]=1; dirty=0; }
}
int fm4_enc(const uint8_t *brain,const int32_t *event) {
    unsigned t=page_track;
    if(t>=TRACKS || (second ? event[3]<1 || event[3]>8 : (event[3]!=4 && event[3]!=2)) || !event[4] || !on_main(brain+0x40)) return 0;
    Sounds kit=active_sounds();
    if(kit!=page_kit || selected(kit)!=t) return 0;
    int delta=event[4];
    if(delta>50) delta=50;
    if(delta< -50) delta=-50;
    if(second){
        unsigned i=event[3]-1,shift=4*i;
        uint32_t old=ops[t];
        int n=(int)((old>>shift)&15)+(i<4?-delta:delta);
        unsigned value=n<0?0:n>15?15:n;
        ops[t]=(old&~(15u<<shift))|(value<<shift);
        dirty=1;
        return 1;
    }
    if(event[3]==2){
        if(base_algo(t)!=3 || (!extra[t] && delta<0))return 0;
        int n=(int)extra[t]+(delta>0?1:-1);
        extra[t]=n>4?4:n;
        dirty=1;
        return 1;
    }
    int v=(int)cents[t]+delta;
    cents[t]=v<0?0:v>50?50:v;
    dirty=1;
    return 1;
}
void fm4_draw(void *bmp,const uint8_t *controller) {
    unsigned now=core_machine_sample_views;
    int other=now!=last_view;
    last_view=now;
    page_track=NO_TRACK;
    if(!on_main(controller)) return;
    Sounds kit=active_sounds();
    unsigned t=selected(kit);
    if(t>=TRACKS) return;
    second=other;
    if(other){
        page_kit=kit; page_track=t;
        fw_fillrect(bmp,18,0,127,51,0);
        for(unsigned i=0;i<8;i++){
            int x=33+26*(i%4), y=i<4?27:0;
            int n=(ops[t]>>(4*i))&15;
            if(i<4)n=15-n;
            fw_textf(bmp,fw_font_narrow,x,y,2,i<4?"LEV%d":"HRM%d",(int)(i%4)+1);
            fw_textf(bmp,fw_font,x,y+12,2,"%d",n);
            fw_fillrect(bmp,x-9,y+8,x+9,y+8,1);
            fw_fillrect(bmp,x-9,y+7,x-9+n*18/15,y+9,1);
        }
        return;
    }
    if(!caption(bmp,111,27,"SAMP")) return;
    page_kit=kit; page_track=t;
    unsigned a=base_algo(t);
    fw_fillrect(bmp,47,34,71,51,0);
    fw_textf(bmp,fw_font_narrow,59,40,2,"%s",routes[a+(a==3?extra[t]:0)]);
    fw_fillrect(bmp,99,26,123,51,0);
    fw_textf(bmp,fw_font,111,27,2,"DTUN");
    fw_textf(bmp,fw_font_narrow,111,40,2,"+%d", (int)cents[t]);
    fw_fillrect(bmp,101,36,121,36,1);
    fw_fillrect(bmp,101,35,101+(int)cents[t]*2/5,37,1);
}
