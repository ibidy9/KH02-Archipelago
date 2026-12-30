/* Retained Castle completion, observed before existing routing. No game writes.
 * Scope is the immutable prepared-session cookie. Read through authenticated
 * action 6 only; raw hits and rejects are diagnostics, never completions. */



static int exit_source_v132(uint64_t context) {
    uint64_t root, instance, current, table;
    uint32_t story;
    char map[32];
    if (!context || (context & 7) || !read_local(NULL, game.base + 0x47de250, &root, 8) || !root ||
        !read_local(NULL, root + 0x230, &instance, 8) || !instance ||
        !read_local(NULL, instance + 0x50, &current, 8) || current != context ||
        !read_local(NULL, context, &table, 8) || table != game.base + 0x36bf228 ||
        !read_local(NULL, context + 0x3338, &story, 4) ||
        !read_local(NULL, context + 0x384c, map, sizeof(map)))
        return 0;
    if (story == 200 && !memcmp(map, "/Game/Levels/dw/dw_59/dw_59", 26))
        return 1;
    if (story == 280 && !memcmp(map, "/Game/Levels/dw/dw_03/dw_03", 26))
        return 2;
    if (story == 360 && !memcmp(map, "/Game/Levels/dw/dw_59/dw_59", 26))
        return 4;
    if (!memcmp(map, "/Game/Levels/dw/dw_08/dw_08", 26))
        return 16;
    return 0;
}

/* Only the known, non-mutating forwarding scope may surround observation.
 * All authority checks still run and no delivery is performed in this scope. */
static int exit_nesting_v134(void) {
    return flight == 0;
}

static void exit_observe_v132(uint64_t *frame, uintptr_t caller) {
    Kh02ReceiptOwner *receipt;
    uint64_t epoch, cookie, map, spawn, target_map = 0, target_spawn = 0;
    int world;
    /* Wrong-thread callbacks cannot touch even this diagnostic state. */
    if (GetCurrentThreadId() != owner_thread || !frame ||
        (caller != game.base + 0x43ecb3 && caller != game.base + 0x313654))
        return;
    exit_hits_v132++;
    exit_reason_v132 = 1;
    cookie = session.gate.current.cookie;
    epoch = Kh02LifecycleEpoch(life);
    receipt = Kh02LifecycleCurrent(life);
    /* Diagnostic-only independent failure bits; never relax admission.
       Fixed existing trace retains each callback instead of only the last. */
    {
        uint32_t rejected = (!armed ? 1u : 0u) | (fault ? 2u : 0u) | (progression_busy ? 4u : 0u) |
                            (flight ? 8u : 0u) | (!cookie ? 16u : 0u) | (!epoch ? 32u : 0u) |
                            (!receipt ? 64u : 0u);
        uint32_t authorized = Kh02ControlledStartAuthorized();
        uint32_t membership = receipt ? Kh02ReceiptOwnerCheck(receipt) : UINT32_MAX;
        if (!authorized)
            rejected |= 128u;
        if (membership != KH02_MEMBER_OK)
            rejected |= 256u;
        Kh02OpeningTraceStart(game.base, caller, frame[0], 133, rejected);
        Kh02OpeningTraceStart(game.base, caller, frame[0], 134, (uint32_t)flight);
        Kh02OpeningTraceStart(game.base, caller, frame[0], 135, membership);
    }
    if (!armed || fault || progression_busy || !exit_nesting_v134() || !cookie || !epoch || !receipt ||
        !Kh02ControlledStartAuthorized() || Kh02ReceiptOwnerCheck(receipt) != KH02_MEMBER_OK)
        return;
    exit_reason_v132 = 2;
    world = exit_source_v132(frame[0]);
    if (!world)
        return;
    /* Retain the old postgame endpoint within the existing shared hook.
     * Normal Forest story350 -> cinematic dw59 remains untouched. */
    if ((caller == game.base + 0x313654) != (world == 16))
        return;
    /* Resolve immutable process-local identifiers through the existing helper. */
    map = menu_name(world == 1   ? L"/Game/Levels/dw/dw_02/dw_02"
                     : world == 2 ? L"/Game/Levels/dw/dw_03/dw_03"
                                  : L"/Game/Levels/dw/dw_09/dw_09",
                     1);
    spawn = menu_name(world == 1   ? L"dw_02_Lv_Save_01"
                       : world == 2 ? L"dw_03_Lv_Save_01"
                                    : L"dw_09_Lv_Start_01",
                       1);
    exit_reason_v132 = 3;
    /* The proven postgame guard did not constrain the incoming spawn/fade.
       Its exact Forest caller and Depths target map distinguish it from the
       normal dw59 cinematic entry; return names are resolved in this process. */
    if (!map || frame[1] != map || (world != 16 && (!spawn || frame[2] != spawn)))
        return;
    if (world == 4 || world == 16) {
        target_map = menu_name(L"/Game/Levels/dw/dw_08/dw_08", 1);
        target_spawn = menu_name(L"dw_08_Lv_Save_03", 1);
        if (!target_map || !target_spawn)
            return;
    }
    exit_reason_v132 = 4;
    if (!armed || fault || progression_busy || !exit_nesting_v134() || !Kh02ControlledStartAuthorized() ||
        cookie != session.gate.current.cookie || epoch != Kh02LifecycleEpoch(life) ||
        receipt != Kh02LifecycleCurrent(life) || Kh02ReceiptOwnerCheck(receipt) != KH02_MEMBER_OK ||
        exit_source_v132(frame[0]) != world)
        return;
    if (exit_cookie_v132 != cookie) {
        exit_cookie_v132 = cookie;
        exit_mask_v132 = 0;
    }
    if (world == 4 || world == 16) {
        frame[1] = target_map;
        frame[2] = target_spawn;
    }
    exit_mask_v132 |= world == 16 ? 4 : world;
    exit_reason_v132 = 5;
}

