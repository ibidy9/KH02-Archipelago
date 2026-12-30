static struct {
    uint64_t cookie, epoch, owner, callback, map, spawn, caller;
    uint32_t stage, group, fade;
} local_hop202;

static int local_source198(uint64_t context, uint32_t group) {
    static const unsigned maps[10] = {8, 8, 8, 2, 7, 8, 8, 9, 10, 7};
    uint64_t root = 0, instance = 0, current = 0, table = 0;
    char map[32], expected[32];
    unsigned index = 0;
    if (!group || group > 8192 || (group & (group - 1)))
        return 0;
    while ((1u << index) != group)
        index++;
    if (index < 3)
        return darkside_source_v144(context);
    if (index >= 10) {
        uint32_t stage, again;
        unsigned expected_map;
        if (!context || !read_local(NULL, context + 0x3340, &stage, 4) || stage > 40 ||
            stage % 10 || stage < (index - 10) * 10 ||
            !read_local(NULL, context + 0x3340, &again, 4) || stage != again)
            return 0;
        expected_map = stage == 40 ? 7 : stage == 0 || stage == 30 ? 11 : 12;
        _snprintf_s(expected, sizeof(expected), _TRUNCATE, "/Game/Levels/dw/dw_%02u/dw_%02u",
                    expected_map, expected_map);
    } else
        _snprintf_s(expected, sizeof(expected), _TRUNCATE, "/Game/Levels/dw/dw_%02u/dw_%02u",
                    maps[index], maps[index]);
    return context && !(context & 7) && read_local(NULL, game.base + 0x47de250, &root, 8) && root &&
           read_local(NULL, root + 0x230, &instance, 8) && instance &&
           read_local(NULL, instance + 0x50, &current, 8) && current == context &&
           read_local(NULL, context, &table, 8) && table == game.base + 0x36bf228 &&
           read_local(NULL, context + 0x384c, map, sizeof(map)) &&
           (!memcmp(map, expected, 26) ||
            (index >= 10 && ((index == 10 && !memcmp(map, "/Game/Levels/dw/dw_11/dw_11", 26)) ||
                             (index == 11 && !memcmp(map, "/Game/Levels/dw/dw_12/dw_12", 26)) ||
                             (index == 12 && !memcmp(map, "/Game/Levels/dw/dw_12/dw_12", 26)) ||
                             (index == 13 && !memcmp(map, "/Game/Levels/dw/dw_11/dw_11", 26)))));
}

static int local_authorized193(uint64_t cookie, uint64_t epoch, uint32_t group) {
    Kh02ReceiptOwner *receipt = Kh02LifecycleCurrent(life);
    return GetCurrentThreadId() == owner_thread && active_flag && !fault && !progression_busy && cookie &&
           cookie == session.gate.current.cookie && epoch && epoch == seen_epoch &&
           epoch == Kh02LifecycleEpoch(life) && !session.stopped && !session.uncertain &&
           !session.gate.busy && receipt && Kh02ControlledStartAuthorized() &&
           Kh02ReceiptOwnerCheck(receipt) == KH02_MEMBER_OK &&
           local_source198(session.context, group);
}

static uint64_t local_named_serial198;

static void local_named198(const StatTraceRowV108 *r) {
    uint64_t names[7], again[7], cookie = session.gate.current.cookie,
                                 epoch = Kh02LifecycleEpoch(life);
    unsigned index = 0;
    uint32_t group;
    if (r->kind != 1 || !(r->flags & 256u) || r->objective != UINT32_MAX || !r->name ||
        r->thread != owner_thread || GetCurrentThreadId() != owner_thread || flight < 1 ||
        r->valid_before != 7 || r->valid_after != 7 || r->context != session.context ||
        r->subrecord != r->context + 0x2930 || r->epoch_before != epoch ||
        r->epoch_after != epoch ||
        !read_local(NULL, game.base + 0x4506d30 + 42 * 8, names, sizeof(names)))
        return;
    for (unsigned i = 0; i < 7; i++) {
        if (!names[i])
            return;
        for (unsigned j = 0; j < i; j++)
            if (names[i] == names[j])
                return;
    }
    while (index < 7 && names[index] != r->name)
        index++;
    if (index == 7)
        return;
    group = 1u << (index + 3);
    if (!local_authorized193(cookie, epoch, group) ||
        !read_local(NULL, game.base + 0x4506d30 + 42 * 8, again, sizeof(again)) ||
        memcmp(names, again, sizeof(names)) || !local_authorized193(cookie, epoch, group))
        return;
    if (local_named_serial198 == UINT64_MAX)
        return;
    if (local_drop_admit193(&epic_drop_policy, cookie, epoch, ++local_named_serial198, group))
        return;
}

static uint64_t local_rush_serial200;

static void local_rush200(uint64_t cookie, uint64_t epoch, unsigned round) {
    uint32_t group;
    if (round < 1 || round > 4)
        return;
    group = 1u << (round + 9);
    if (!local_authorized193(cookie, epoch, group) || local_rush_serial200 == UINT64_MAX)
        return;
    if (local_drop_admit193(&epic_drop_policy, cookie, epoch, ++local_rush_serial200, group))
        return;
}

/* Only exact scripted arena hops preserve rush rewards. No epoch/load carry. */
static int local_rush_transition200(uint64_t callback, uint64_t map, uint64_t spawn, uint32_t fade,
                                    uint64_t caller) {
    uint32_t stage, again, bit;
    unsigned destination;
    wchar_t mapname[64], spawnname[64];
    uint64_t cookie = session.gate.current.cookie, epoch = Kh02LifecycleEpoch(life);
    /* SessionTravel deliberately clears session.context at the first callback.
  * Do not mistake an identical nested callback for an unrelated teleport.
  * Revalidate the captured owner through the fixed native root/source chain;
  * no delivery is permitted using this captured identity. */
    if (!session.context && epic_drop_policy.count && local_hop202.owner &&
        GetCurrentThreadId() == owner_thread && active_flag && !fault && !progression_busy &&
        !session.stopped && !session.uncertain && !session.gate.busy && cookie &&
        cookie == local_hop202.cookie && cookie == epic_drop_policy.cookie && epoch &&
        epoch == local_hop202.epoch && epoch == epic_drop_policy.epoch && epoch == seen_epoch &&
        callback == local_hop202.callback && map == local_hop202.map &&
        spawn == local_hop202.spawn &&
        (fade == local_hop202.fade ||
         (local_hop202.caller == game.base + 0x43ecb3 && caller == game.base + 0x458856 &&
          local_hop202.fade == 2 && fade == 0)) &&
        (epic_drop_policy.mask & local_hop202.group) &&
        local_source198(local_hop202.owner, local_hop202.group) &&
        read_local(NULL, local_hop202.owner + 0x3340, &stage, 4) && stage == local_hop202.stage &&
        read_local(NULL, local_hop202.owner + 0x3340, &again, 4) && stage == again) {
        /* Consume the evidenced fade continuation; never allow 0 -> 2 revival. */
        local_hop202.fade = fade;
        local_hop202.caller = caller;
        return 1;
    }
    memset(&local_hop202, 0, sizeof(local_hop202));
    if (epic_drop_policy.cookie != cookie || epic_drop_policy.epoch != epoch ||
        !read_local(NULL, session.context + 0x3340, &stage, 4))
        return 0;
    if (stage == 10) {
        bit = 1024;
        destination = 12;
    } else if (stage == 30) {
        bit = 4096;
        destination = 11;
    } else if (stage == 40) {
        bit = 8192;
        destination = 7;
    } else
        return 0;
    if (!(epic_drop_policy.mask & bit) || !local_authorized193(cookie, epoch, bit))
        return 0;
    _snwprintf_s(mapname, 64, _TRUNCATE, L"/Game/Levels/dw/dw_%02u/dw_%02u", destination,
                 destination);
    _snwprintf_s(spawnname, 64, _TRUNCATE, L"dw_%02u_Lv_Start_01", destination);
    /* At this boundary source map is still the previous arena, so source-stage
    admission is checked separately below by the existing current-owner guards. */
    int accepted = map && spawn && map == menu_name(mapname, 0) &&
                   spawn == menu_name(spawnname, 0) &&
                   read_local(NULL, session.context + 0x3340, &again, 4) && stage == again &&
                   cookie == session.gate.current.cookie && epoch == Kh02LifecycleEpoch(life);
    if (accepted) {
        local_hop202.cookie = cookie;
        local_hop202.epoch = epoch;
        local_hop202.owner = session.context;
        local_hop202.callback = callback;
        local_hop202.map = map;
        local_hop202.spawn = spawn;
        local_hop202.caller = caller;
        local_hop202.stage = stage;
        local_hop202.group = bit;
        local_hop202.fade = fade;
    }
    return accepted;
}


static void epic_reward_travel(uint64_t context, uint64_t map, uint64_t spawn,
                               uint32_t fade, uint64_t caller) {
    if (!map || !spawn) return;
    int pending_hop = local_hop202.owner != 0;
    if (local_rush_transition200(context, map, spawn, fade, caller)) {
        local_drop_rush_travel200(&epic_drop_policy);
    } else if (context == session.context || pending_hop) {
        memset(&local_hop202, 0, sizeof(local_hop202));
        local_drop_travel195(&epic_drop_policy);
    }
}
