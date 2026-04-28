#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include "sync.h"

int main(void) {
    /* gObjectEvents[0] current X = base + 0x10 */
    assert(FR_OBJECT_EVENTS_BASE + OE_CURRENT_X == 0x02036E38u);

    /* gObjectEvents[0] current Y = base + 0x12 */
    assert(FR_OBJECT_EVENTS_BASE + OE_CURRENT_Y == 0x02036E3Au);

    /* gObjectEvents[15] base = gObjectEvents[0] base + 15*0x24 */
    uint32_t slot15 = FR_OBJECT_EVENTS_BASE + 15u * FR_OBJECT_EVENT_SIZE;
    assert(slot15 == 0x02037044u);

    printf("test_sync: all passed\n");
    return 0;
}
