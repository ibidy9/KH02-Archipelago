/* The hub challenge and the floor display call the same reflected function.
 * Capture its Blueprint frame before the original advances the bytecode. */
static void *epic_relic_query_original;

static int epic_object_named(uint64_t object, const wchar_t *name) {
    uint32_t index;
    uint64_t expected = menu_name(name, 0);
    return expected && object && read_local(NULL, object + 0x20, &index, sizeof(index)) &&
           index == (uint32_t)expected;
}

static void __fastcall epic_relic_query(void *receiver, void *frame, void *result) {
    typedef void (__fastcall *Original)(void *, void *, void *);
    uint64_t fields[4] = {0}, outer = 0, actor_class = 0, table = 0;
    uint64_t owner = 0, epoch = 0, cookie = 0;
    char map[32];
    int challenge = 0;
    if (GetCurrentThreadId() == owner_thread && armed && !fault && result && frame) {
        owner = session.context;
        epoch = Kh02LifecycleEpoch(life);
        cookie = session.gate.current.cookie;
        challenge = owner && menu_root150(owner) &&
            read_local(NULL, owner, &table, sizeof(table)) && table == game.base + 0x36bf228 &&
            read_local(NULL, owner + 0x384c, map, sizeof(map)) &&
            !memcmp(map, "/Game/Levels/dw/dw_03/dw_03", sizeof("/Game/Levels/dw/dw_03/dw_03")) &&
            read_local(NULL, (uintptr_t)frame, fields, sizeof(fields)) &&
            epic_object_named(fields[2], L"ExecuteUbergraph_dw_03_challenge") &&
            epic_object_named(fields[3], L"dw_03_challenge_C") &&
            read_local(NULL, fields[2] + 0x28, &outer, sizeof(outer)) &&
            read_local(NULL, fields[3] + 0x18, &actor_class, sizeof(actor_class)) &&
            actor_class == outer && epic_object_named(outer, L"dw_03_challenge_C");
    }
    ((Original)epic_relic_query_original)(receiver, frame, result);
    if (challenge) {
        uint32_t access = 0;
        unsigned char open = armed && !fault && !progression_busy && epoch && cookie &&
            session.context == owner && Kh02LifecycleEpoch(life) == epoch &&
            session.gate.current.cookie == cookie && menu_root150(owner) &&
            Kh02EpicGoalAccess(&access) && (access & 2);
        memcpy(result, &open, sizeof(open));
    }
}
