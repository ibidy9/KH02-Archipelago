/* Existing AP-owned saves: enable only the two menu-command bytes used by
 * the proven fresh initializer. Do NOT run its shortcut/default initializer
 * against a loaded save. Called only after a successful receipt probe on the
 * shared owner thread; no second writer, hook, timer or retained UI object.
 */
__declspec(dllexport) uint32_t Kh02EgsMenuStatus, Kh02EgsMenuCommits;
__declspec(dllexport) uint32_t Kh02EgsMenuStage, Kh02EgsMenuFlags, Kh02EgsMenuProbeStatus;

static uint32_t menu_access(void) {
    Kh02SessionSample current;
    Kh02Lease lease;
    unsigned char before[2][2], after[2][2], check[2];
    uint64_t address[2];
    SIZE_T written;
    Kh02EgsMenuStage=1;
    /* A receipt probe observes the owner, but does not confirm an effect lease.
     * ready is therefore normally false before the first effect after loading. */
    if (!active(NULL) || session.gate.busy)return 0;
    Kh02EgsMenuStage=2;
    if (Kh02OwnerReadSample(read_local,NULL,game.base,game.cache,
            session.gate.current.generation,&current)!=KH02_GATE_OK)return 0;
    Kh02EgsMenuFlags=current.travel_flags;
    Kh02EgsMenuStage=3;
    if (
        current.context!=session.context || current.world!=session.world ||
        current.phase!=3 || current.title_flags || current.pending_map ||
        (current.travel_flags & 1) || current.world_flag)
        return 0;
    if (Kh02SessionObserve(&session,&current)!=KH02_GATE_OK)return 0;
    lease=session.gate.current;
    /* Structure/serialized mapping independently checked in both executables.
     * Preserve all other bits, including player shortcut assignments. */
    address[0]=current.context+0x338+0x3c58;
    address[1]=address[0]+0x3d28;
    for (uint32_t i=0;i<2;i++) {
        MEMORY_BASIC_INFORMATION page;
        Kh02EgsMenuStage=4+i;
        if (!read_local(NULL,address[i],before[i],2) ||
            VirtualQuery((void *)(uintptr_t)address[i],&page,sizeof(page))!=sizeof(page) ||
            page.State!=MEM_COMMIT || (page.Protect & (PAGE_GUARD|PAGE_NOACCESS)) ||
            !(page.Protect & (PAGE_READWRITE|PAGE_WRITECOPY|PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY)) ||
            address[i]+2>(uint64_t)(uintptr_t)page.BaseAddress+page.RegionSize)
            return 0;
        after[i][0]=before[i][0]|0x26;
        after[i][1]=before[i][1]|0x03;
    }
    Kh02EgsMenuStage=6;
    if (!active(NULL))return 0;
    for (uint32_t i=0;i<2;i++) {
        Kh02EgsMenuStage=7+i;
        if (!read_local(NULL,address[i],check,2) || memcmp(check,before[i],2))return 0;
    }
    /* Use the existing effect gate; do not manufacture ready or consume an
     * item-delivery sequence number for this idempotent menu projection. */
    Kh02EgsMenuStage=14;
    if (Kh02GateConfirm(&session.gate,&lease)!=KH02_GATE_OK ||
        Kh02GateBegin(&session.gate,&lease)!=KH02_GATE_OK)return 0;
    for (uint32_t i=0;i<2;i++) {
        Kh02EgsMenuStage=9+i;
        if (memcmp(before[i],after[i],2) &&
            (!WriteProcessMemory(GetCurrentProcess(),(void *)(uintptr_t)address[i],after[i],2,&written) || written!=2)) {
            /* Partial effect is terminal, never automatically repeated. */
            Kh02EgsMenuStatus=2;Kh02GateFinish(&session.gate,&lease,0);
            InterlockedExchange(&fault,1);return 0;
        }
    }
    for (uint32_t i=0;i<2;i++) {
        Kh02EgsMenuStage=11+i;
        if (!read_local(NULL,address[i],check,2) || memcmp(check,after[i],2)) {
            Kh02EgsMenuStatus=3;Kh02GateFinish(&session.gate,&lease,0);
            InterlockedExchange(&fault,1);return 0;
        }
    }
    Kh02EgsMenuStage=15;
    if (Kh02GateFinish(&session.gate,&lease,active(NULL))!=KH02_GATE_OK) {
        Kh02EgsMenuStatus=3;InterlockedExchange(&fault,1);return 0;
    }
    if (memcmp(before,after,sizeof(before)))Kh02EgsMenuCommits++;
    Kh02EgsMenuStatus=1;
    Kh02EgsMenuStage=13;
    return 1;
}
