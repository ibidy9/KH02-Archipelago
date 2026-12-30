/* Observe an actual Epic route, then forward it unchanged. The route does not
 * unlock destinations or rewind story; those menu adapters remain separate. */
static Entry epic_travel_entry;
void *kh02_travel_trampoline;
#include "local_drop_policy_v193.h"
static LocalDropPolicy193 epic_drop_policy;
static uint64_t epic_drop_serial;
extern void kh02_travel_thunk(void);
static void epic_reward_travel(uint64_t,uint64_t,uint64_t,uint32_t,uint64_t);

void kh02_travel_capture(uint64_t context, uint64_t map, uint64_t spawn,
                        uint64_t fade, void *caller) {
    (void)fade;
    InterlockedIncrement(&flight);
    if (GetCurrentThreadId() == owner_thread && armed && !fault && sync_epoch()) {
        /* A rejected second route must not reuse an earlier route's snapshot. */
        if ((uintptr_t)caller == game.base + 0x5c88eb) {
            ResourceRow210 entry = {0};
            entry.kind = 6;
            entry.caller = 0x5c88eb;
            entry.map = map;
            entry.spawn = spawn;
            resource_record210(&entry);
        }
        resource_pending211 = 0;
        resource_begin211(context);
        epic_reward_travel(context,map,spawn,fade,(uintptr_t)caller);
        resource_travel210(context, map, spawn, caller);
    }
    InterlockedDecrement(&flight);
}

static uint32_t travel_install_all(uintptr_t base) {
    static const unsigned char prefix[18] = {
        0x4c,0x89,0x44,0x24,0x18,0x48,0x89,0x54,0x24,
        0x10,0x55,0x53,0x57,0x48,0x8d,0x6c,0x24,0xc0
    };
    return install(&epic_travel_entry, (unsigned char *)base + 0x458e00,
                   prefix, sizeof(prefix), kh02_travel_thunk,
                   &kh02_travel_trampoline);
}
