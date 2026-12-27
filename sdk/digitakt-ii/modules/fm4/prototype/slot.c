// SPDX-License-Identifier: GPL-3.0-or-later
#include <assert.h>
#include <string.h>
#include <mk2/machines.h>
extern const struct dt2_machine fm4_machine;
const struct dt2_machine *const core_machines[DT2_MACHINE_COUNT] = {&fm4_machine};
int main(void) {
    const struct dt2_machine *m = core_machines[0];
    assert(m->type == 10 && m->stands_for == 0);
    assert(!strcmp(m->strings[0],"FM4"));
    for (int i=0;i<5;i++) assert(strlen(m->knobs[i].label)<=4);
    for (int i=0;i<4;i++) assert(m->knobs[0].values[i]);
    return 0;
}
