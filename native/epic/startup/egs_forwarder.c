/* Offline forwarding experiment. No game hooks or save-path changes. */
#include <windows.h>
#include "system_input_export.h"
typedef HRESULT(WINAPI *CreateFn)(HINSTANCE, DWORD, const GUID *, void **, IUnknown *);
static INIT_ONCE once = INIT_ONCE_STATIC_INIT;
static CreateFn original;
static HMODULE retained;
static _Thread_local unsigned forwarding_depth;
typedef struct InputForwardEvidence {
    LONG calls, resolution, reentry, reserved;
    uintptr_t target;
} InputForwardEvidence;
__declspec(dllexport) InputForwardEvidence Kh02InputForwardEvidence;

static BOOL CALLBACK initialize(PINIT_ONCE lock, PVOID parameter, PVOID *context) {
    wchar_t path[MAX_PATH], actual[MAX_PATH];
    UINT length;
    HMODULE module;
    (void)lock;
    (void)parameter;
    (void)context;
    InterlockedExchange(&Kh02InputForwardEvidence.resolution, -1);
    length = GetSystemDirectoryW(path, MAX_PATH);
    if (!length || length >= MAX_PATH - 13)
        return TRUE;
    if (lstrcatW(path, L"\\dinput8.dll") == NULL)
        return TRUE;
    module = LoadLibraryExW(path, NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!module)
        return TRUE;
    /* Keep the system library resident, including on validation failure. */
    retained = module;
    length = GetModuleFileNameW(module, actual, MAX_PATH);
    if (!length || length >= MAX_PATH || lstrcmpiW(path, actual))
        return TRUE;
    original = (CreateFn)(void *)system_input_export(retained);
    Kh02InputForwardEvidence.target = (uintptr_t)original;
    if (original) InterlockedExchange(&Kh02InputForwardEvidence.resolution, 1);
    return TRUE;
}

__declspec(dllexport) HRESULT WINAPI DirectInput8Create(HINSTANCE instance, DWORD version,
                                                        const GUID *iid, void **object,
                                                        IUnknown *outer) {
    /* Called outside DllMain in this lab. No worker or load in initialization. */
    InterlockedIncrement(&Kh02InputForwardEvidence.calls);
    if (forwarding_depth) {
        InterlockedIncrement(&Kh02InputForwardEvidence.reentry);
        return HRESULT_FROM_WIN32(ERROR_DLL_INIT_FAILED);
    }
    forwarding_depth = 1;
    HRESULT result = HRESULT_FROM_WIN32(ERROR_DLL_INIT_FAILED);
    if (InitOnceExecuteOnce(&once, initialize, NULL, NULL) && original)
        result = original(instance, version, iid, object, outer);
    forwarding_depth = 0;
    return result;
}

BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID reserved) {
    (void)module;
    (void)reason;
    (void)reserved;
    return TRUE;
}
