/* Read-only samples for the next ownership port, captured inside the existing
 * admitted game-thread owner. No new hook, object search or game-state write. */
__declspec(dllexport) uint32_t Kh02EgsPreflightStatus;
__declspec(dllexport) uint32_t Kh02EgsPreflightDifficulty;
__declspec(dllexport) uint32_t Kh02EgsPreflightMovement;
__declspec(dllexport) uint32_t Kh02EgsPreflightReferenceMovement;
__declspec(dllexport) uint32_t Kh02EgsPreflightMaxHP, Kh02EgsPreflightMaxMP;
__declspec(dllexport) uint32_t Kh02EgsPreflightBaseHP, Kh02EgsPreflightBaseMP;
__declspec(dllexport) uint32_t Kh02EgsPreflightCurrentHP, Kh02EgsPreflightCurrentMP;
__declspec(dllexport) uint32_t Kh02EgsPreflightBonusOwner;

static void gameplay_preflight(void) {
    Kh02SessionSample s, again;
    Kh02InventorySnapshot inventory;
    uint32_t difficulty, maximum[2], base[2], current[3];
    uint64_t sub;
    unsigned char movement, reference;
    Kh02EgsPreflightStatus = 0;
    if (!active(NULL) ||
        Kh02OwnerReadSample(read_local,NULL,game.base,game.cache,
                            session.gate.current.generation,&s)!=KH02_GATE_OK ||
        s.context!=session.context || s.world!=session.world || s.phase!=3 ||
        s.pending_map || s.title_flags || s.world_flag || (s.travel_flags&1) ||
        Kh02ReadInventory(read_local,NULL,s.world,&inventory)!=KH02_GATE_OK ||
        inventory.owner!=s.context ||
        !read_local(NULL,s.context+0x538,&difficulty,4) ||
        !read_local(NULL,s.attributes+0x50,maximum,8) ||
        !read_local(NULL,s.attributes+0x70,base,8) ||
        !read_local(NULL,s.attributes+0xf8,&sub,8) ||
        !read_local(NULL,s.provider+0x5dc,current,12) ||
        !read_local(NULL,inventory.primary-0xf8c,&movement,1) ||
        !read_local(NULL,inventory.reference-0xf8c,&reference,1) ||
        !active(NULL) ||
        Kh02OwnerReadSample(read_local,NULL,game.base,game.cache,
                            session.gate.current.generation,&again)!=KH02_GATE_OK ||
        memcmp(&s,&again,sizeof(s))) return;
    Kh02EgsPreflightDifficulty=difficulty;
    Kh02EgsPreflightMovement=movement;Kh02EgsPreflightReferenceMovement=reference;
    Kh02EgsPreflightMaxHP=maximum[0];Kh02EgsPreflightMaxMP=maximum[1];
    Kh02EgsPreflightBaseHP=base[0];Kh02EgsPreflightBaseMP=base[1];
    Kh02EgsPreflightCurrentHP=current[0];Kh02EgsPreflightCurrentMP=current[2];
    Kh02EgsPreflightBonusOwner=sub==s.context+0x2930;
    Kh02EgsPreflightStatus=1;
}
