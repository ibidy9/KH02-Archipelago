/* Resolve one export from the verified System32 module's own export table.
   Epic's overlay can intercept GetProcAddress and return its proxy wrapper;
   looking that wrapper up from our proxy can create a forwarding cycle.
   This does not patch, unload, disable or inspect the overlay. */
#ifndef KH02_SYSTEM_INPUT_EXPORT_H
#define KH02_SYSTEM_INPUT_EXPORT_H
#include <windows.h>
#include <string.h>

static FARPROC system_input_export(HMODULE module) {
    const unsigned char *base = (const unsigned char *)module;
    if (!base) return NULL;
    const IMAGE_DOS_HEADER *dos = (const void *)base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew < 0 || dos->e_lfanew > 0x100000)
        return NULL;
    const IMAGE_NT_HEADERS64 *nt = (const void *)(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE || nt->FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64 ||
        nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC)
        return NULL;
    DWORD size = nt->OptionalHeader.SizeOfImage;
    IMAGE_DATA_DIRECTORY dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
    if (dir.Size < sizeof(IMAGE_EXPORT_DIRECTORY) || dir.VirtualAddress >= size || dir.Size > size-dir.VirtualAddress)
        return NULL;
    const IMAGE_EXPORT_DIRECTORY *exports = (const void *)(base + dir.VirtualAddress);
    if (exports->NumberOfNames > 4096 || exports->NumberOfFunctions > 4096 ||
        exports->AddressOfNames >= size || exports->NumberOfNames > (size-exports->AddressOfNames)/4 ||
        exports->AddressOfNameOrdinals >= size || exports->NumberOfNames > (size-exports->AddressOfNameOrdinals)/2 ||
        exports->AddressOfFunctions >= size || exports->NumberOfFunctions > (size-exports->AddressOfFunctions)/4)
        return NULL;
    const DWORD *names = (const void *)(base + exports->AddressOfNames);
    const WORD *ordinals = (const void *)(base + exports->AddressOfNameOrdinals);
    const DWORD *functions = (const void *)(base + exports->AddressOfFunctions);
    for (DWORD i=0; i<exports->NumberOfNames; i++) {
        const char expected[] = "DirectInput8Create";
        if (names[i] >= size || sizeof(expected) > size-names[i]) return NULL;
        if (memcmp(base+names[i], expected, sizeof(expected))) continue;
        if (ordinals[i] >= exports->NumberOfFunctions) return NULL;
        DWORD rva = functions[ordinals[i]];
        if (!rva || rva >= size || (rva >= dir.VirtualAddress && rva-dir.VirtualAddress < dir.Size))
            return NULL; /* Never chase forwarded exports or fall back to intercepted lookup. */
        const IMAGE_SECTION_HEADER *sections = IMAGE_FIRST_SECTION(nt);
        for (WORD j=0; j<nt->FileHeader.NumberOfSections; j++) {
            const IMAGE_SECTION_HEADER *section = sections+j;
            if (rva >= section->VirtualAddress && rva-section->VirtualAddress < section->Misc.VirtualSize &&
                (section->Characteristics & IMAGE_SCN_MEM_EXECUTE))
                return (FARPROC)(void *)(base+rva);
        }
        return NULL;
    }
    return NULL;
}
#endif
