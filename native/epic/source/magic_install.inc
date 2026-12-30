static Entry magic_entries[3];
void *kh02_magic_predicate_trampoline;
extern void kh02_magic_predicate_thunk(void);
void *kh02_menu_trampoline;
extern void kh02_menu_thunk(void);
void *kh02_style_request_trampoline;
extern void kh02_style_request_thunk(void);
static uint32_t magic_install_all(uintptr_t base) {
    static const unsigned char prefix0[15]={0x48,0x89,0x5c,0x24,0x8,0x48,0x89,0x6c,0x24,0x10,0x48,0x89,0x74,0x24,0x18};
    if(memcmp((void *)(base+0x5113c0),prefix0,15))return KH02_PATCH_CONFLICT;
    static const unsigned char prefix1[17]={0x48,0x89,0x5c,0x24,0x8,0x57,0x48,0x83,0xec,0x20,0x48,0x8b,0xb9,0xb0,0x3,0x0,0x0};
    if(memcmp((void *)(base+0x586aa0),prefix1,17))return KH02_PATCH_CONFLICT;
    static const unsigned char prefix2[15]={0x48,0x89,0x5c,0x24,0x8,0x48,0x89,0x6c,0x24,0x10,0x48,0x89,0x74,0x24,0x18};
    if(memcmp((void *)(base+0x503550),prefix2,15))return KH02_PATCH_CONFLICT;
    uint32_t status;
    status=install(&magic_entries[0],(unsigned char *)base+0x5113c0,prefix0,15,kh02_magic_predicate_thunk,&kh02_magic_predicate_trampoline);
    if(status!=KH02_OK)return status;
    status=install(&magic_entries[1],(unsigned char *)base+0x586aa0,prefix1,17,kh02_menu_thunk,&kh02_menu_trampoline);
    if(status!=KH02_OK)return status;
    status=install(&magic_entries[2],(unsigned char *)base+0x503550,prefix2,15,kh02_style_request_thunk,&kh02_style_request_trampoline);
    if(status!=KH02_OK)return status;
    return KH02_OK;
}