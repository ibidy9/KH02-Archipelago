typedef struct Entry {
    unsigned char *target, original[19], patch[19];
    size_t size;
    DWORD protection;
    uint32_t owned;
} Entry;

static void jump(unsigned char *p, void *destination) {
    uint64_t address = (uint64_t)(uintptr_t)destination;
    p[0] = 0xff;
    p[1] = 0x25;
    memset(p + 2, 0, 4);
    memcpy(p + 6, &address, 8);
}

static uint32_t install(Entry *e, unsigned char *target, const unsigned char *prefix, size_t size,
                        void *thunk, void **trampoline) {
    DWORD ignored;
    HMODULE pin;
    if (memcmp(target, prefix, size))
        return KH02_PATCH_CONFLICT;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                            (LPCWSTR)(uintptr_t)thunk, &pin))
        return KH02_CLEANUP_UNCERTAIN;
    *trampoline = VirtualAlloc(NULL, size + 14, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!*trampoline)
        return KH02_CLEANUP_UNCERTAIN;
    memcpy(*trampoline, prefix, size);
    jump((unsigned char *)*trampoline + size, target + size);
    if (!FlushInstructionCache(GetCurrentProcess(), *trampoline, size + 14))
        return KH02_CLEANUP_UNCERTAIN;
    e->target = target;
    e->size = size;
    memcpy(e->original, prefix, size);
    memset(e->patch, 0x90, size);
    jump(e->patch, thunk);
    if (!VirtualProtect(target, size, PAGE_EXECUTE_READWRITE, &e->protection))
        return KH02_CLEANUP_UNCERTAIN;
    e->owned = 1; /* Ownership precedes the first overwritten byte. */
    memcpy(target, e->patch, size);
    if (!FlushInstructionCache(GetCurrentProcess(), target, size) ||
        !VirtualProtect(target, size, e->protection, &ignored))
        return KH02_CLEANUP_UNCERTAIN;
    return memcmp(target, e->patch, size) ? KH02_PATCH_CONFLICT : KH02_OK;
}


static Entry action_entries[4];
void *kh02_default_ability_trampoline;
extern void kh02_default_ability_thunk(void);
void *kh02_native_ability_trampoline;
extern void kh02_native_ability_thunk(void);
void *kh02_guard_trampoline;
extern void kh02_guard_thunk(void);
void *kh02_dodge_trampoline;
extern void kh02_dodge_thunk(void);
static uint32_t action_install_all(uintptr_t base) {
    static const unsigned char prefix0[15]={0x48,0x89,0x5c,0x24,0x8,0x48,0x89,0x74,0x24,0x10,0x57,0x48,0x83,0xec,0x30};
    if(memcmp((void *)(base+0x5120f0),prefix0,15))return KH02_PATCH_CONFLICT;
    static const unsigned char prefix1[15]={0x48,0x89,0x5c,0x24,0x8,0x57,0x48,0x83,0xec,0x20,0x48,0x8b,0x1,0x8b,0xda};
    if(memcmp((void *)(base+0x517110),prefix1,15))return KH02_PATCH_CONFLICT;
    static const unsigned char prefix2[15]={0x48,0x89,0x5c,0x24,0x8,0x48,0x89,0x74,0x24,0x10,0x57,0x48,0x83,0xec,0x20};
    if(memcmp((void *)(base+0x511bb0),prefix2,15))return KH02_PATCH_CONFLICT;
    static const unsigned char prefix3[15]={0x48,0x89,0x5c,0x24,0x8,0x48,0x89,0x74,0x24,0x10,0x57,0x48,0x83,0xec,0x20};
    if(memcmp((void *)(base+0x510e50),prefix3,15))return KH02_PATCH_CONFLICT;
    uint32_t status;
    status=install(&action_entries[0],(unsigned char *)base+0x5120f0,prefix0,15,kh02_default_ability_thunk,&kh02_default_ability_trampoline);
    if(status!=KH02_OK)return status;
    status=install(&action_entries[1],(unsigned char *)base+0x517110,prefix1,15,kh02_native_ability_thunk,&kh02_native_ability_trampoline);
    if(status!=KH02_OK)return status;
    status=install(&action_entries[2],(unsigned char *)base+0x511bb0,prefix2,15,kh02_guard_thunk,&kh02_guard_trampoline);
    if(status!=KH02_OK)return status;
    status=install(&action_entries[3],(unsigned char *)base+0x510e50,prefix3,15,kh02_dodge_thunk,&kh02_dodge_trampoline);
    if(status!=KH02_OK)return status;
    return KH02_OK;
}
