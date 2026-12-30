static uint32_t chest_owned_v116;
static DWORD chest_protection_v116;
static const unsigned char chest_original_v116[8] = {0x8b, 0xf8, 0x85, 0xc0,
                                                     0x74, 0x5b, 0xe8, 0x05};
static const unsigned char chest_patch_v116[8] = {0x8b, 0xf8, 0x85, 0xc0, 0xeb, 0x5b, 0xe8, 0x05};

static uint32_t chest_exchange_v116(uint32_t enable, uint32_t transition) {
    unsigned char *p = (unsigned char *)(uintptr_t)(game.base + 0x483df0);
    const unsigned char *from = enable ? chest_original_v116 : chest_patch_v116;
    const unsigned char *to = enable ? chest_patch_v116 : chest_original_v116;
    LONG64 expected, desired, found;
    DWORD old, ignored;
    int flushed, protected, original;
    if (GetCurrentThreadId() != owner_thread || (flight > 1 && (enable || !transition)))
        return 0;
    if (!enable && !chest_owned_v116)
        return 1;
    if (enable && chest_owned_v116)
        return !memcmp(p, chest_patch_v116, 8);
    original = !enable && !memcmp(p, chest_original_v116, 8);
    if (memcmp(p, from, 8) && !original)
        return 0;
    if (!VirtualProtect(p, 8, PAGE_EXECUTE_READWRITE, &old))
        return 0;
    if (enable) {
        chest_protection_v116 = old;
        chest_owned_v116 = 1;
    }
    memcpy(&expected, from, 8);
    memcpy(&desired, to, 8);
    found =
        original ? expected : InterlockedCompareExchange64((volatile LONG64 *)p, desired, expected);
    flushed = FlushInstructionCache(GetCurrentProcess(), p, 8) != 0;
  protected
    = VirtualProtect(p, 8, chest_protection_v116, &ignored) != 0;
    if (!flushed || !protected || found != expected || memcmp(p, to, 8))
        return 0;
    if (!enable)
        chest_owned_v116 = 0;
    return 1;
}


/* Session-scoped suppression survives network disconnects, like AP ownership.
 * This isolated adapter admits only AP saves. Enable at an admitted command
 * boundary; restore at the game-thread Stop boundary before unloading anything.
 * Do not use the presence of patched code alone as authority to report a check. */
uint32_t Kh02EpicChestStop(void) {
    return !chest_owned_v116 || chest_exchange_v116(0,0);
}
uint32_t Kh02EpicChestRead(void *raw,uint32_t size,uint32_t capacity,uint32_t *written) {
    struct Request { uint64_t magic,epoch,cookie,load; uint32_t action,reserved; } request;
    struct Reply { uint64_t cookie,epoch,load,owner; uint32_t suppressed,reserved; unsigned char flags[16]; } reply={0};
    Kh02SessionSample sample,again; unsigned char flags[16]; uint64_t epoch;
    _Static_assert(sizeof(request)==40 && sizeof(reply)==56,"chest ABI");
    if(written)*written=0;
    if(!raw || !written || size!=sizeof(request) || capacity<sizeof(reply) || flight || !active(NULL))return 2;
    memcpy(&request,raw,sizeof(request));epoch=Kh02LifecycleEpoch(life);
    if(request.magic!=0x3631314f5041ULL || request.action!=4 || request.reserved ||
       request.epoch!=epoch || request.load!=epoch || request.cookie!=session.gate.current.cookie ||
       !Kh02LifecycleCurrent(life) || Kh02ReceiptOwnerCheck(Kh02LifecycleCurrent(life))!=KH02_MEMBER_OK ||
       !progression_sample(&sample))return 2;
    if(!chest_exchange_v116(1,0)) {InterlockedExchange(&fault,1);return 5;}
    if(!read_local(NULL,sample.context+0x3838,reply.flags,16) ||
       !read_local(NULL,sample.context+0x3838,flags,16) || memcmp(reply.flags,flags,16) ||
       !progression_sample(&again) || memcmp(&sample,&again,sizeof(sample)) ||
       epoch!=Kh02LifecycleEpoch(life) || !active(NULL))return 2;
    reply.cookie=request.cookie;reply.epoch=epoch;reply.load=request.load;
    reply.owner=sample.context;reply.suppressed=1;
    memcpy(raw,&reply,sizeof(reply));*written=sizeof(reply);return 1;
}
