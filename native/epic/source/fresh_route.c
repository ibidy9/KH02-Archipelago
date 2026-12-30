/* Included after the unchanged storage implementation. These two hooks are
   diagnostic-only, installed before game entry under its exact startup guard. */
#include "forest_adapter.h"
static void contract_fault(unsigned code) { ULONG_PTR detail=code; RaiseException(0xe0420201,EXCEPTION_NONCONTINUABLE,1,&detail); __builtin_trap(); }
static ForestAdapter forest;
static unsigned char *image_base;
static uint32_t (*forest_permit)(void*);
__declspec(dllexport) ForestEvidence Kh02ForestEvidence={.version=1,.size=sizeof(ForestEvidence)};

typedef unsigned char (__fastcall *TravelFn)(uintptr_t,uint64_t,uint64_t,int);

static TravelFn travel_original;

static int forest_read(uintptr_t p,void *out,size_t size) { SIZE_T got=0; return ReadProcessMemory(GetCurrentProcess(),(void*)p,out,size,&got) && got==size; }
static int forest_write(uintptr_t p,const void *value,size_t size) {
    SIZE_T written=0;
    return WriteProcessMemory(GetCurrentProcess(),(void*)p,value,size,&written) && written==size;
}
static int forest_authorized(void) {
    return forest_permit && forest_permit(NULL)==1;
}
static uint32_t forest_thread(void) { return GetCurrentThreadId(); }
static uint64_t forest_name(const wchar_t *text,int add) {
    typedef uint64_t *(__fastcall *NameFn)(uint64_t*,const wchar_t*,int);
    uint64_t value=0;
    return ((NameFn)(image_base+0xb74aa0))(&value,text,add)==&value ? value : 0;
}
static void forest_publish(void) { memcpy(&Kh02ForestEvidence,&forest.evidence,sizeof(ForestEvidence)); }
static unsigned char __fastcall forest_travel_hook(uintptr_t owner,uint64_t map,uint64_t spawn,int fade) {
    uintptr_t caller=(uintptr_t)__builtin_return_address(0);
    int result=forest_route(&forest,owner,caller,&map,&spawn);
    forest_publish();
    if(result<0) contract_fault(20); /* Never continue with uncertain rollback. */
    return travel_original(owner,map,spawn,fade);
}

/* Same absolute-jump/trampoline technique as the proven single owner.
   Prefixes contain only whole instructions and no relative operands. */
typedef struct ForestHook { unsigned char *target,*trampoline; unsigned char original[18]; size_t size; DWORD protection; int owned; } ForestHook;
static ForestHook forest_hooks[2];
static void forest_jump(unsigned char *out,void *destination) {
    uintptr_t value=(uintptr_t)destination;
    out[0]=0xff; out[1]=0x25; memset(out+2,0,4); memcpy(out+6,&value,8);
}
static int forest_hook(ForestHook *h,unsigned char *target,const unsigned char *prefix,size_t size,void *hook,void **original) {
    DWORD ignored;
    if(memcmp(target,prefix,size)) return 0;
    h->target=target; h->size=size; memcpy(h->original,prefix,size);
    h->trampoline=VirtualAlloc(NULL,size+14,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    if(!h->trampoline) return 0;
    memcpy(h->trampoline,prefix,size); forest_jump(h->trampoline+size,target+size);
    if(!VirtualProtect(h->trampoline,size+14,PAGE_EXECUTE_READ,&ignored) ||
       !FlushInstructionCache(GetCurrentProcess(),h->trampoline,size+14)) return 0;
    *original=h->trampoline;
    if(!VirtualProtect(target,size,PAGE_EXECUTE_READWRITE,&h->protection)) return 0;
    h->owned=1;
    memset(target,0x90,size); forest_jump(target,hook);
    return FlushInstructionCache(GetCurrentProcess(),target,size) &&
           VirtualProtect(target,size,h->protection,&ignored);
}
static int forest_rollback_hooks(void) {
    int ok=1;
    for(int i=1;i>=0;i--) {
        ForestHook *h=&forest_hooks[i]; DWORD ignored;
        if(h->owned) {
            if(!VirtualProtect(h->target,h->size,PAGE_EXECUTE_READWRITE,&ignored)) {ok=0;continue;}
            memcpy(h->target,h->original,h->size);
            if(!FlushInstructionCache(GetCurrentProcess(),h->target,h->size) ||
               !VirtualProtect(h->target,h->size,h->protection,&ignored)) ok=0;
            h->owned=0;
        }
    }
    return ok;
}
uint32_t Kh02EgsFreshRouteInstall(uintptr_t base,uint64_t cookie,uint32_t (*permit)(void*)) {
    image_base=(unsigned char*)base; forest_permit=permit;
    static const unsigned char tp[18]={0x4c,0x89,0x44,0x24,0x18,0x48,0x89,0x54,0x24,0x10,0x55,0x53,0x57,0x48,0x8d,0x6c,0x24,0xc0};
    static const unsigned char np[16]={0x40,0x53,0x48,0x83,0xec,0x30,0x48,0x8b,0xd9,0x48,0x85,0xd2,0x74,0x21,0x45,0x8b};
    uintptr_t methods[2]; unsigned char bytes[18]; HMODULE pin;
    /* Check everything before the first code write. No signature search. */
    if(!forest_authorized() ||
       !forest_read((uintptr_t)image_base+0x458e00,bytes,18) || memcmp(bytes,tp,18) ||
       !forest_read((uintptr_t)image_base+0xb74aa0,bytes,16) || memcmp(bytes,np,16) ||
       !forest_read((uintptr_t)image_base+0x36bf5b8,methods,16) ||
       methods[0]!=(uintptr_t)image_base+0x447b30 || methods[1]!=(uintptr_t)image_base+0x453c20 ||
       !GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,
                          (LPCWSTR)(uintptr_t)Kh02EgsFreshRouteInstall,&pin)) return FALSE;
    forest.base=(uintptr_t)image_base;
    forest.cookie=cookie; /* The authenticated AP owner cookie. */
    forest.read=forest_read; forest.write=forest_write; forest.name=forest_name;
    forest.authorized=forest_authorized; forest.thread=forest_thread;
    forest.evidence.version=1; forest.evidence.size=sizeof(ForestEvidence);
    if(!forest_hook(&forest_hooks[1],image_base+0x458e00,tp,18,forest_travel_hook,(void**)&travel_original)) {
        if(!forest_rollback_hooks()) contract_fault(21);
        return FALSE;
    }
    forest.evidence.installed=1; forest_publish();
    return TRUE;
}

/* Invoked only by Kh02FreshCopyInvoke after initialization and receipt admission. */
void Kh02StartFreshCandidate(uintptr_t context) {
    uint32_t a=0,b=0;
    if(!forest_authorized() || forest.spent++ ||
       !forest_records(&forest,context,&a,&b) || a || b ||
       !Kh02StartBind(&forest.plan,context,forest.cookie,1,GetCurrentThreadId())) {
        forest.evidence.reason=10; forest.evidence.refused++; forest_publish();
        contract_fault(22);
    }
    forest.evidence.armed=1; forest.evidence.owner=context;
    forest.evidence.thread=GetCurrentThreadId(); forest.evidence.phase=forest.plan.phase;
    forest_publish();
}
