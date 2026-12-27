/* peinfo — inspetor de arquivo PE (PE32+ / x64).
 * Imprime cabecalhos, secoes, imports (DLL + funcoes) e exports.
 * Util em RE para entender um binario antes de abrir no disassembler.
 *
 * Ponto tecnico central: num ARQUIVO (nao carregado), um RVA nao e o offset no
 * arquivo. A traducao RVA->offset usa a tabela de secoes (rva_to_off abaixo).
 *
 * Uso:  peinfo <arquivo.exe|dll>
 * Build: cl /nologo peinfo.c
 */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

static IMAGE_SECTION_HEADER* g_sections = NULL;
static int g_numSections = 0;
static long g_fileSize = 0;

/* traduz um RVA para offset no arquivo, usando a tabela de secoes */
static long rva_to_off(DWORD rva) {
    for (int i = 0; i < g_numSections; i++) {
        DWORD va = g_sections[i].VirtualAddress;
        DWORD sz = g_sections[i].SizeOfRawData;
        if (rva >= va && rva < va + sz) {
            return (long)(g_sections[i].PointerToRawData + (rva - va));
        }
    }
    return -1;
}

static const char* machine_str(WORD m) {
    switch (m) {
        case 0x8664: return "x64 (AMD64)";
        case 0x014c: return "x86 (i386)";
        case 0xAA64: return "ARM64";
        default:     return "desconhecida";
    }
}

static const char* subsystem_str(WORD s) {
    switch (s) {
        case 2:  return "GUI (Windows)";
        case 3:  return "console (CUI)";
        default: return "outro";
    }
}

int main(int argc, char** argv) {
    if (argc < 2) { printf("uso: %s <arquivo.exe|dll>\n", argv[0]); return 2; }

    FILE* f = NULL;
    fopen_s(&f, argv[1], "rb");
    if (!f) { printf("nao abriu: %s\n", argv[1]); return 2; }
    fseek(f, 0, SEEK_END);
    g_fileSize = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (g_fileSize < (long)sizeof(IMAGE_DOS_HEADER)) { fclose(f); printf("muito pequeno\n"); return 2; }
    BYTE* buf = (BYTE*)malloc((size_t)g_fileSize);
    if (!buf) { fclose(f); printf("sem memoria\n"); return 2; }
    fread(buf, 1, (size_t)g_fileSize, f);
    fclose(f);

    IMAGE_DOS_HEADER* dos = (IMAGE_DOS_HEADER*)buf;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) { printf("nao e PE (falta 'MZ')\n"); free(buf); return 1; }
    IMAGE_NT_HEADERS* nt = (IMAGE_NT_HEADERS*)(buf + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) { printf("nao e PE (falta 'PE\\0\\0')\n"); free(buf); return 1; }

    IMAGE_FILE_HEADER* fh = &nt->FileHeader;
    IMAGE_OPTIONAL_HEADER* oh = &nt->OptionalHeader;
    int is64 = (oh->Magic == IMAGE_NT_OPTIONAL_HDR64_MAGIC);

    printf("=== %s ===\n", argv[1]);
    printf("Machine        : %s (0x%X)\n", machine_str(fh->Machine), fh->Machine);
    printf("Formato        : %s\n", is64 ? "PE32+ (64-bit)" : "PE32 (32-bit)");
    printf("Secoes         : %u\n", fh->NumberOfSections);
    printf("TimeDateStamp  : 0x%08X\n", fh->TimeDateStamp);
    printf("EntryPoint RVA : 0x%08X\n", oh->AddressOfEntryPoint);
    printf("ImageBase      : 0x%llX\n", (unsigned long long)oh->ImageBase);
    printf("SizeOfImage    : 0x%X\n", oh->SizeOfImage);
    printf("Subsystem      : %s (%u)\n", subsystem_str(oh->Subsystem), oh->Subsystem);

    g_sections = IMAGE_FIRST_SECTION(nt);
    g_numSections = fh->NumberOfSections;

    printf("\n--- Secoes ---\n");
    for (int i = 0; i < g_numSections; i++) {
        IMAGE_SECTION_HEADER* s = &g_sections[i];
        char name[9]; memcpy(name, s->Name, 8); name[8] = 0;
        DWORD c = s->Characteristics;
        printf("  %-8s RVA 0x%08X  VSize 0x%06X  RawSize 0x%06X  %c%c%c%c\n",
               name, s->VirtualAddress, s->Misc.VirtualSize, s->SizeOfRawData,
               (c & IMAGE_SCN_CNT_CODE) ? 'C' : '-',
               (c & IMAGE_SCN_MEM_READ) ? 'R' : '-',
               (c & IMAGE_SCN_MEM_WRITE) ? 'W' : '-',
               (c & IMAGE_SCN_MEM_EXECUTE) ? 'X' : '-');
    }

    /* --- Imports --- */
    printf("\n--- Imports ---\n");
    IMAGE_DATA_DIRECTORY impDir = oh->DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (impDir.VirtualAddress == 0) {
        printf("  (nenhum)\n");
    } else {
        long off = rva_to_off(impDir.VirtualAddress);
        IMAGE_IMPORT_DESCRIPTOR* desc = (IMAGE_IMPORT_DESCRIPTOR*)(buf + off);
        for (; desc->Name; desc++) {
            long nameOff = rva_to_off(desc->Name);
            if (nameOff < 0) continue;
            printf("  %s\n", (const char*)(buf + nameOff));
            DWORD intRva = desc->OriginalFirstThunk ? desc->OriginalFirstThunk : desc->FirstThunk;
            long thOff = rva_to_off(intRva);
            if (thOff < 0) continue;
            if (is64) {
                IMAGE_THUNK_DATA64* th = (IMAGE_THUNK_DATA64*)(buf + thOff);
                for (; th->u1.AddressOfData; th++) {
                    if (th->u1.Ordinal & IMAGE_ORDINAL_FLAG64) {
                        printf("      #ordinal %llu\n", (unsigned long long)(th->u1.Ordinal & 0xFFFF));
                    } else {
                        long nOff = rva_to_off((DWORD)th->u1.AddressOfData);
                        if (nOff >= 0) printf("      %s\n", (const char*)(buf + nOff + 2)); /* +2 pula o Hint */
                    }
                }
            }
        }
    }

    /* --- Exports --- */
    printf("\n--- Exports ---\n");
    IMAGE_DATA_DIRECTORY expDir = oh->DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
    if (expDir.VirtualAddress == 0) {
        printf("  (nenhum)\n");
    } else {
        long off = rva_to_off(expDir.VirtualAddress);
        IMAGE_EXPORT_DIRECTORY* ed = (IMAGE_EXPORT_DIRECTORY*)(buf + off);
        long namesOff = rva_to_off(ed->AddressOfNames);
        if (namesOff >= 0) {
            DWORD* names = (DWORD*)(buf + namesOff);
            for (DWORD i = 0; i < ed->NumberOfNames; i++) {
                long nOff = rva_to_off(names[i]);
                if (nOff >= 0) printf("  %s\n", (const char*)(buf + nOff));
            }
        }
    }

    free(buf);
    return 0;
}
