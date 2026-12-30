/* Validate the projected world set against the authenticated AP history. */
static uint32_t epic_world_bit(uint64_t id) {
    return id >= 0x020212 && id <= 0x020215 ? 1u << (id - 0x020212) : 0;
}

static int epic_world_history(uint32_t *mask) {
    uint32_t movement, hp, mp;
    if (!Kh02EpicProgressionOwnership(&movement, &hp, &mp))
        return 0;
    const Kh02DiskBranch *branch = harness_life->branch;
    *mask = 0;
    for (uint32_t i = 0; i < branch->history_count; ++i)
        *mask |= epic_world_bit(branch->history[i].item);
    return 1;
}

static int epic_world_matches(uint32_t expected) {
    uint32_t mask;
    return epic_world_history(&mask) && mask == expected;
}

static uint32_t epic_world_receipt(uint64_t item) {
    uint32_t mask;
    return controlled_transport_permit(NULL) && epic_world_history(&mask) &&
           (mask & epic_world_bit(item)) ? 1 : 2;
}

uint32_t Kh02EpicTravelWorlds(uint32_t *mask) { return epic_world_history(mask); }

extern uint32_t Kh02GoalOwnershipV79(const uint64_t *,uint32_t,uint32_t,uint32_t,uint32_t,uint32_t,uint32_t *);
uint32_t Kh02EpicGoalAccess(uint32_t *mask){
    uint32_t worlds;
    if(!mask || !epic_world_history(&worlds))return 0;
    const Kh02DiskBranch *branch=harness_life->branch;
    const uint32_t count=branch->history_count;
    uint64_t ids[4096];
    for(uint32_t i=0;i<count;i++)ids[i]=branch->history[i].item;
    return Kh02GoalOwnershipV79(ids,count,5,1+((egs_seed_config>>2)&1),
        1+((egs_seed_config>>3)&3),egs_seed_config&3,mask) &&
        epic_world_history(&worlds) && harness_life->branch==branch && count==branch->history_count;
}

uint32_t Kh02MickeyOwnership171(uint32_t *mask) {
    if (!mask || !harness_router || !harness_life || GetCurrentThreadId() != harness_thread ||
        !storage_permit(NULL) || harness_router->closed || harness_router->domain.closed ||
        harness_life->closed || !harness_life->branch || harness_life->branch->closed ||
        !Kh02LifecycleCurrent(harness_life))
        return 0;
    Kh02DiskBranch *branch = harness_life->branch;
    if (branch->history_count > 4096)
        return 0;
    uint32_t result = 0;
    for (uint32_t i = 0; i < branch->history_count; i++) {
        uint64_t id = branch->history[i].item;
        result |= id == 0x020233 ? 1 : 0;
    }
    *mask = result;
    return 1;
}
