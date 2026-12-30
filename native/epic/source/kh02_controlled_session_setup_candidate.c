#include "seed_config.h"
static uint64_t epic_mickey_cookie;
static uint32_t egs_seed_config;
unsigned Kh02EpicStartingWorld(void){return egs_seed_config&3;}
#include "resume_bounds_v254.h"
/* Effects-off game-thread bootstrap. No mapped transport/launcher is installed
   here; invoke from the existing owner-thread transport after startup. */
#include "kh02_controlled_session_harness_candidate.c"
#include <bcrypt.h>
#include "kh02_controlled_owner_candidate.h"
static uint32_t controlled_transport_permit(void *unused);
MEMBER_API Kh02PublicationService *Kh02SessionPublicationServiceOpen(const char *,
                                                                     Kh02DiskLookup *);
KH02_RECEIPT_API Kh02DiskLookup *Kh02DiskLookupCreateEmpty(const Kh02ReceiptScope *,
                                                           const Kh02ReceiptIdentity *, uint32_t,
                                                           const uint64_t *, uint32_t);

typedef struct Kh02FreshSetupWire {
    uint32_t magic, version, size, flags;
    uint64_t cookie, load_id;
    uint32_t team, slot, seed_size, history_count, supported_count, path_size, prefix_size,
        reserved;
    unsigned char binding[32], generation[16], padding[16];
} Kh02FreshSetupWire;

_Static_assert(sizeof(Kh02FreshSetupWire) == 128, "fresh setup ABI");
typedef unsigned (*Kh02StorageCheck)(uint64_t, const unsigned char *, const unsigned char *);
static Kh02StorageCheck storage_check;
static uint64_t storage_created;
static unsigned char storage_binding[32], storage_digest[32];
static uint32_t setup_attempted;
static DWORD setup_thread;

static uint32_t storage_permit(void *unused) {
    (void)unused;
    return GetCurrentThreadId() == setup_thread && storage_check &&
           storage_check(storage_created, storage_binding, storage_digest) == 1;
}

static uint32_t fresh_setup_arm(unsigned char *base, const unsigned char *input, uint32_t size,
                                uint64_t created, Kh02StorageCheck check) {
    Kh02FreshSetupWire h;
    unsigned char *copy = NULL, *aligned = NULL;
    const unsigned char *seed, *path, *prefix;
    Kh02ReceiptScope scope;
    Kh02DiskLookup *lookup;
    Kh02PublicationService *service;
    Kh02FrozenSave baseline = {0};
    BCRYPT_ALG_HANDLE algorithm = NULL;
    char journal[1024] = {0};
    wchar_t text[1024];
    uint64_t grant_nonce;
    uint32_t status = 2, entry_count, target, offset;
    Kh02DiskEntry entries[KH02_RESUME_RECORDS_V254] = {0};
    static const char hex[] = "0123456789abcdef";
    Kh02EgsSetupStage=1;
    if (setup_attempted)
        return 2;
    setup_attempted = 1;
    setup_thread = GetCurrentThreadId();
    if (!base || !input || size < 128 || size > KH02_SETUP_CAP_V254 || !created ||
        !check)
        return 2;
    copy = VirtualAlloc(NULL, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!copy)
        return 2;
    memcpy(copy, input, size);
    Kh02EgsSetupStage=2;
    memcpy(&h, copy, 128);
    if (h.magic != 0x4b465350 || h.version != 1 || h.size != size || (h.flags != 5 && h.flags != 6) || !h.cookie ||
        h.load_id != 1 || !h.seed_size || h.seed_size > 4096 || h.history_count > 4096 ||
        !h.supported_count || h.supported_count > 4096 || h.path_size < 4 || h.path_size > 1023 ||
        h.prefix_size != 32 || !egs_valid_seed_config(h.reserved) ||
        (uint64_t)128 + h.seed_size + h.history_count * 24 + h.supported_count * 8 + h.path_size +
                32 >
            size)
        goto done;
    Kh02EgsSetupStage=3;
    memcpy(&entry_count, h.padding, 4);
    memcpy(&target, h.padding + 4, 4);
    if (h.flags==5 ? (entry_count || target) : (!entry_count || entry_count>KH02_RESUME_RECORDS_V254 || target>=KH02_RESUME_RECORDS_V254))
        goto done;
    memcpy(&grant_nonce, h.padding + 8, 8);
    if (!grant_nonce)
        goto done;
    {
        unsigned char any = 0;
        for (uint32_t i = 0; i < 16; ++i)
            any |= h.generation[i];
        if (!any)
            goto done;
    }
    Kh02EgsSetupStage=4;
    seed = copy + 128;
    path = seed + h.seed_size + h.history_count * 24 + h.supported_count * 8;
    prefix = path + h.path_size;
    for (uint32_t i = 0; i < 32; ++i)
        if (!memchr(hex, prefix[i], 16))
            goto done;
    if (!((path[0] >= 'A' && path[0] <= 'Z') || (path[0] >= 'a' && path[0] <= 'z')) ||
        path[1] != ':' || (path[2] != '/' && path[2] != '\\') || memchr(path, 0, h.path_size) ||
        !MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char *)path, h.path_size, text,
                             1024))
        goto done;
    Kh02EgsSetupStage=5;
    if (BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, NULL, 0) < 0 ||
        BCryptHash(algorithm, NULL, 0, copy, size, storage_digest, 32) < 0)
        goto done;
    Kh02EgsSetupStage=6;
    if (check(created, h.binding, storage_digest) != 1)
        goto done;
    egs_seed_config=h.reserved; epic_mickey_cookie=h.cookie;
    storage_check = check;
    storage_created = created;
    memcpy(storage_binding, h.binding, 32);
    Kh02EgsSetupStage=7;
    aligned = VirtualAlloc(NULL, h.history_count * 24 + h.supported_count * 8,
                           MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!aligned)
        goto done;
    memcpy(aligned, seed + h.seed_size, h.history_count * 24 + h.supported_count * 8);
    scope = (Kh02ReceiptScope){h.cookie, 1, h.team, h.slot, seed, h.seed_size, 0};
    Kh02EgsSetupStage=8;
    offset = (uint32_t)(prefix - copy) + 32;
    for (uint32_t i = 0; i < entry_count; i++) {
        uint32_t receipt_size, reserved;
        if (size - offset < 8)
            goto done;
        memcpy(&receipt_size, copy + offset, 4);
        memcpy(&reserved, copy + offset + 4, 4);
        offset += 8;
        if (reserved || receipt_size < 56 || receipt_size > KH02_RECEIPT_MAX_BYTES ||
            size - offset < 0x3b40u + receipt_size)
            goto done;
        entries[i] =
            (Kh02DiskEntry){copy + offset, 0x3b40, 0, copy + offset + 0x3b40, receipt_size, 0};
        offset += 0x3b40 + receipt_size;
    }
    if (offset != size)
        goto done;
    Kh02EgsSetupStage=9;
    lookup = h.flags==5 ? Kh02DiskLookupCreateEmpty(&scope,(Kh02ReceiptIdentity *)aligned,h.history_count,
                    (uint64_t *)(aligned+h.history_count*24),h.supported_count) : Kh02DiskLookupCreate(&scope, (Kh02ReceiptIdentity *)aligned, h.history_count,
                                  (uint64_t *)(aligned + h.history_count * 24), h.supported_count,
                                  entries, entry_count);
    if (!lookup)
        goto done;
    memcpy(journal, path, h.path_size);
    Kh02EgsSetupStage=10;
    service = Kh02SessionPublicationServiceOpen(journal, lookup);
    if (!service)
        goto done;
    /* Startup's loader callback never executes this; the game-thread transport
       invokes it before publishing any save hooks. Retain borrowed resources. */
    Kh02EgsSetupStage=11;
    status = Kh02SaveHarnessCreate(base, lookup, &scope, (Kh02ReceiptIdentity *)aligned,
                                   h.history_count, (uint64_t *)(aligned + h.history_count * 24),
                                   h.supported_count, service);
    if (status != 1)
        goto done;
    status = 2;
    Kh02EgsSetupStage=12;
    if (Kh02FreezeSave(harness_read, NULL, (uintptr_t)base, (uintptr_t)base + 0x4458330,
                       &baseline) != KH02_FREEZE_OK)
        goto done;
    Kh02EgsSetupStage=13;
    if(h.flags==5){
        unsigned char empty[56+4096]={0}; uint32_t one=1; uint64_t revision=1;
    memcpy(empty, "KH02RSET", 8);
    memcpy(empty + 8, &one, 4);
    memcpy(empty + 16, &h.cookie, 8);
    memcpy(empty + 24, &h.load_id, 8);
    memcpy(empty + 32, &revision, 8);
    memcpy(empty + 40, &h.team, 4);
    memcpy(empty + 44, &h.slot, 4);
    memcpy(empty + 48, &h.seed_size, 4);
    memcpy(empty + 56, seed, h.seed_size);
    Kh02EgsSetupStage=13;
    status = Kh02SaveHarnessPrepareFresh(empty, 56 + h.seed_size, baseline.data, baseline.length,
                                         (const char *)prefix, 32, storage_permit, NULL);
    if (status == 1)
        status = Kh02SaveHarnessPrepareResume(baseline.data, baseline.length, (const char *)prefix,
                                              32, 1, storage_permit, NULL);
    } else {
    status = Kh02SaveHarnessPrepareResume(baseline.data, baseline.length, (const char *)prefix, 32,
                                          target, storage_permit, NULL);
    }
    if (status == 1) Kh02EgsSetupStage=14;
    if (status == 1 && storage_permit(NULL))
        status = Kh02GrantOwnerArm((uintptr_t)base, harness_life, h.cookie, grant_nonce);
    else
        status = 2;
    if (status == 1) Kh02EgsSetupStage=15;
    if (status == 1)
        status = Kh02ControlledOwnerBind(harness_router, controlled_transport_permit, NULL);
    if (status == 1) Kh02EgsSetupStage=16;
    if (status == 1 && storage_permit(NULL))
        status = Kh02SaveHarnessPublish();
    else
        status = 2;
done:
    Kh02EgsSetupDetail=status;
    if (status != 1) {
        Kh02GrantOwnerStop();
        if (harness_router)
            Kh02SaveRouterStop(harness_router);
    }
    if (baseline.data)
        Kh02ReleaseFrozenSave(&baseline);
    if (algorithm)
        BCryptCloseAlgorithmProvider(algorithm, 0);
    /* Setup/lookup/history remain retained for the harness lifetime. */
    return status;
}

MEMBER_API uint32_t Kh02FreshSetupArm(const unsigned char *input, uint32_t size) {
    FILETIME created, exit_time, kernel, user;
    HMODULE storage = GetModuleHandleW(L"dinput8.dll");
    Kh02StorageCheck check = NULL;
    FARPROC found;
    if (!storage || !GetProcessTimes(GetCurrentProcess(), &created, &exit_time, &kernel, &user))
        return 2;
    uint32_t mode;
    if(!input || size<128)return 2;
    memcpy(&mode,input+12,4);
    if(mode!=5 && mode!=6)return 2;
    found=GetProcAddress(storage,mode==5?"Kh02FreshStorageCheck":"Kh02ResumeStorageCheck");
    if (!found)
        return 2;
    memcpy(&check, &found, sizeof(check));
    return fresh_setup_arm((unsigned char *)GetModuleHandleW(NULL), input, size,
                           ((uint64_t)created.dwHighDateTime << 32) | created.dwLowDateTime, check);
}
#ifdef KH02_FRESH_SETUP_SELFTEST
MEMBER_API uint32_t Kh02FreshSetupTestArm(unsigned char *base, const unsigned char *input,
                                          uint32_t size, uint64_t created, Kh02StorageCheck check) {
    return fresh_setup_arm(base, input, size, created, check);
}
#endif

int Kh02EpicStorageCurrent(void){return storage_permit(NULL);}

unsigned Kh02EpicXpHalves(void){static const unsigned rates[]={2,3,4,6,8}; return rates[(egs_seed_config>>5)&7];}

unsigned Kh02EpicDeathEnabled(void){return !!(egs_seed_config&256);}

unsigned Kh02EpicMickeyMode(void){return (egs_seed_config>>9)&3;}
uint64_t Kh02EpicMickeyCookie(void){return epic_mickey_cookie;}
