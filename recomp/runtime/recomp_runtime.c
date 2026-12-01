#include "recomp_cpu.h"

#include <ctype.h>

/* --------------------------------------------------------------------------
 * Minimal PE32 loader into our flat 32-bit arena
 * -------------------------------------------------------------------------- */
typedef struct RecompImportEntry {
    uint32_t iat_va;
    char     dll[64];
    char     name[128];
} RecompImportEntry;

#define MAX_RECOMP_IMPORTS 512
static RecompImportEntry g_imports[MAX_RECOMP_IMPORTS];
static uint32_t g_import_count = 0;

static uint16_t rd_u16(const uint8_t *p) {
    uint16_t v;
    memcpy(&v, p, 2);
    return v;
}
static uint32_t rd_u32(const uint8_t *p) {
    uint32_t v;
    memcpy(&v, p, 4);
    return v;
}

const char *recomp_import_dll(uint32_t idx) {
    return (idx < g_import_count) ? g_imports[idx].dll : "UNKNOWN";
}
const char *recomp_import_name(uint32_t idx) {
    return (idx < g_import_count) ? g_imports[idx].name : "UNKNOWN";
}
uint32_t recomp_import_count(void) {
    return g_import_count;
}

int recomp_find_import(const char *dll, const char *name) {
    for (uint32_t i = 0; i < g_import_count; ++i) {
        if (strcasecmp(g_imports[i].dll, dll) == 0 && strcmp(g_imports[i].name, name) == 0) {
            return (int)i;
        }
    }
    return -1;
}

int recomp_register_dynamic_import(const char *dll, const char *name) {
    int existing = recomp_find_import(dll, name);
    if (existing >= 0) return existing;
    if (g_import_count >= MAX_RECOMP_IMPORTS) return -1;
    uint32_t idx = g_import_count++;
    g_imports[idx].iat_va = 0;
    snprintf(g_imports[idx].dll, sizeof(g_imports[idx].dll), "%s", dll);
    snprintf(g_imports[idx].name, sizeof(g_imports[idx].name), "%s", name);
    return (int)idx;
}

int recomp_load_pe(RecompCpu *cpu, const char *exe_path, uint32_t *out_entry) {
    FILE *f = fopen(exe_path, "rb");
    if (!f) {
        fprintf(stderr, "[recomp] Failed to open %s\n", exe_path);
        return -1;
    }
    fseek(f, 0, SEEK_END);
    long fsize = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (fsize <= 0 || fsize > 64 * 1024 * 1024) {
        fclose(f);
        fprintf(stderr, "[recomp] Invalid file size: %ld\n", fsize);
        return -1;
    }
    uint8_t *buf = (uint8_t *)malloc((size_t)fsize);
    if (!buf || fread(buf, 1, (size_t)fsize, f) != (size_t)fsize) {
        free(buf);
        fclose(f);
        return -1;
    }
    fclose(f);

    if (buf[0] != 'M' || buf[1] != 'Z') {
        free(buf);
        fprintf(stderr, "[recomp] Not a PE file\n");
        return -1;
    }
    uint32_t pe_off = rd_u32(buf + 0x3C);
    if (pe_off + 24 > (uint32_t)fsize || memcmp(buf + pe_off, "PE\0\0", 4) != 0) {
        free(buf);
        fprintf(stderr, "[recomp] Invalid PE header\n");
        return -1;
    }
    uint16_t num_sections = rd_u16(buf + pe_off + 6);
    uint16_t opt_hdr_size = rd_u16(buf + pe_off + 20);
    uint32_t opt_off = pe_off + 24;

    uint32_t entry_rva = rd_u32(buf + opt_off + 16);
    uint32_t image_base = rd_u32(buf + opt_off + 28);
    uint32_t size_of_image = rd_u32(buf + opt_off + 56);
    uint32_t size_of_headers = rd_u32(buf + opt_off + 60);
    uint32_t import_rva = rd_u32(buf + opt_off + 96 + 8);

    if (image_base + size_of_image >= cpu->mem_size) {
        free(buf);
        fprintf(stderr, "[recomp] Image exceeds arena size\n");
        return -1;
    }

    /* Copy PE headers */
    memcpy(cpu->mem + image_base, buf, size_of_headers);

    /* Copy sections */
    uint32_t sec_off = opt_off + opt_hdr_size;
    for (uint16_t i = 0; i < num_sections; ++i) {
        const uint8_t *s = buf + sec_off + i * 40;
        uint32_t vsize = rd_u32(s + 8);
        uint32_t vaddr = rd_u32(s + 12);
        uint32_t rsize = rd_u32(s + 16);
        uint32_t rptr = rd_u32(s + 20);
        if (rsize > 0 && rptr + rsize <= (uint32_t)fsize) {
            memcpy(cpu->mem + image_base + vaddr, buf + rptr, rsize);
        }
        if (vsize > rsize) {
            memset(cpu->mem + image_base + vaddr + rsize, 0, vsize - rsize);
        }
    }

    /* Populate IAT with trampoline addresses */
    g_import_count = 0;
    if (import_rva != 0) {
        uint32_t desc_va = image_base + import_rva;
        for (;;) {
            uint32_t ilt_rva = mem_r32(cpu, desc_va + 0);
            uint32_t name_rva = mem_r32(cpu, desc_va + 12);
            uint32_t iat_rva = mem_r32(cpu, desc_va + 16);
            if (name_rva == 0 && iat_rva == 0) break;

            const char *dll_name = (const char *)(cpu->mem + image_base + name_rva);
            uint32_t thunk_va = image_base + (ilt_rva ? ilt_rva : iat_rva);
            uint32_t iat_slot_va = image_base + iat_rva;

            for (;;) {
                uint32_t thunk = mem_r32(cpu, thunk_va);
                if (thunk == 0) break;
                if (g_import_count >= MAX_RECOMP_IMPORTS) {
                    fprintf(stderr, "[recomp] Too many imports!\n");
                    free(buf);
                    return -1;
                }
                uint32_t idx = g_import_count++;
                g_imports[idx].iat_va = iat_slot_va;
                snprintf(g_imports[idx].dll, sizeof(g_imports[idx].dll), "%s", dll_name);
                if (thunk & 0x80000000u) {
                    snprintf(g_imports[idx].name, sizeof(g_imports[idx].name), "ord#%u", thunk & 0xFFFFu);
                } else {
                    const char *fn_name = (const char *)(cpu->mem + image_base + thunk + 2);
                    snprintf(g_imports[idx].name, sizeof(g_imports[idx].name), "%s", fn_name);
                }
                /* Write trampoline address into IAT slot */
                mem_w32(cpu, iat_slot_va, RECOMP_IAT_TRAMPOLINE_BASE + idx * 4u);
                thunk_va += 4u;
                iat_slot_va += 4u;
            }
            desc_va += 20u;
        }
    }

    free(buf);
    *out_entry = image_base + entry_rva;
    fprintf(stderr, "[recomp] Loaded %s: base=0x%08x entry=0x%08x imports=%u\n",
            exe_path, image_base, *out_entry, g_import_count);
    return 0;
}

/* Segregated free-list allocator inside the 32-bit arena (16-byte header per block) */
#define HEAP_MAGIC_USED 0x48454150u
#define HEAP_MAGIC_FREE 0x46524545u
#define HEAP_NUM_BUCKETS 24
static uint32_t g_free_buckets[HEAP_NUM_BUCKETS];

static int heap_bucket_for(uint32_t sz) {
    int b = 0;
    uint32_t s = 32u;
    while (b < HEAP_NUM_BUCKETS - 1 && s < sz) { s <<= 1; b++; }
    return b;
}

uint32_t recomp_heap_alloc(RecompCpu *cpu, uint32_t size, int zero_init) {
    if (size == 0) size = 16;
    size = (size + 15u) & ~15u;
    int b = heap_bucket_for(size);

    /* First-fit within the target bucket */
    uint32_t prev = 0;
    uint32_t cur = g_free_buckets[b];
    int steps = 0;
    while (cur != 0 && steps < 32) {
        uint32_t bsz = mem_r32(cpu, cur - 16u);
        uint32_t nxt = mem_r32(cpu, cur - 8u);
        if (bsz >= size) {
            if (prev == 0) g_free_buckets[b] = nxt;
            else mem_w32(cpu, prev - 8u, nxt);
            mem_w32(cpu, cur - 12u, HEAP_MAGIC_USED);
            mem_w32(cpu, cur - 8u, 0u);
            if (zero_init) memset(cpu->mem + cur, 0, size);
            return cur;
        }
        prev = cur;
        cur = nxt;
        steps++;
    }

    /* Bump allocate with 16-byte header */
    uint32_t total = 16u + size;
    if (cpu->heap_cursor + total >= cpu->mem_size - 4096u) {
        fprintf(stderr, "[recomp] Out of arena heap memory! requested=%u\n", size);
        return 0;
    }
    uint32_t hdr = cpu->heap_cursor;
    cpu->heap_cursor += total;
    uint32_t addr = hdr + 16u;
    mem_w32(cpu, hdr + 0u, size);
    mem_w32(cpu, hdr + 4u, HEAP_MAGIC_USED);
    mem_w32(cpu, hdr + 8u, 0u);
    mem_w32(cpu, hdr + 12u, 0u);
    if (zero_init) {
        memset(cpu->mem + addr, 0, size);
    }
    return addr;
}

void recomp_heap_free(RecompCpu *cpu, uint32_t addr) {
    if (addr < 0x04000010u || addr >= cpu->heap_cursor) return;
    uint32_t magic = mem_r32(cpu, addr - 12u);
    if (magic != HEAP_MAGIC_USED) return;
    uint32_t sz = mem_r32(cpu, addr - 16u);
    int b = heap_bucket_for(sz);
    mem_w32(cpu, addr - 12u, HEAP_MAGIC_FREE);
    mem_w32(cpu, addr - 8u, g_free_buckets[b]);
    g_free_buckets[b] = addr;
}

uint32_t recomp_heap_size(const RecompCpu *cpu, uint32_t addr) {
    if (addr < 0x04000010u || addr >= cpu->heap_cursor) return 0;
    if (mem_r32(cpu, addr - 12u) != HEAP_MAGIC_USED) return 0;
    return mem_r32(cpu, addr - 16u);
}

void recomp_unimplemented(RecompCpu *cpu, uint32_t pc, const char *detail) {
    fprintf(stderr, "[recomp] UNIMPLEMENTED at 0x%08x: %s (eax=0x%08x esp=0x%08x)\n",
            pc, detail, cpu->eax, cpu->esp);
    cpu->halted = 1;
    cpu->exit_code = 1;
}

static int g_trace_calls = -1;

void recomp_call(RecompCpu *cpu, uint32_t addr) {
    if (cpu->halted) return;
    if (g_trace_calls < 0) g_trace_calls = getenv("RECOMP_TRACE") != NULL;
    cpu->call_count++;
    if (g_trace_calls) {
        fprintf(stderr, "[call #%llu] 0x%08x (esp=0x%08x, ret=0x%08x)\n",
                (unsigned long long)cpu->call_count, addr, cpu->esp,
                cpu->esp < cpu->mem_size - 4u ? mem_r32(cpu, cpu->esp) : 0u);
    }
    if (addr == 0x0040ffd0u) {
        fprintf(stderr, "[recomp] >>> REACHED WinMain (0x0040ffd0) after %llu calls! <<<\n",
                (unsigned long long)cpu->call_count);
    }

    /* Native fast-path for MSVC6 CRT memcpy/memmove (avoids negative Duff jump-tables) */
    if (addr == 0x004e0870u || addr == 0x004e3a30u) {
        uint32_t dst = mem_r32(cpu, cpu->esp + 4u);
        uint32_t src = mem_r32(cpu, cpu->esp + 8u);
        uint32_t len = mem_r32(cpu, cpu->esp + 12u);
        if (len && dst + len <= cpu->mem_size && src + len <= cpu->mem_size) {
            memmove(cpu->mem + dst, cpu->mem + src, len);
        }
        cpu->eax = dst;
        cpu->esp += 4u; /* cdecl: caller pops args */
        return;
    }

    /* Win32 IAT trampoline */
    if (addr >= RECOMP_IAT_TRAMPOLINE_BASE && addr < RECOMP_COM_TRAMPOLINE_BASE) {
        uint32_t idx = (addr - RECOMP_IAT_TRAMPOLINE_BASE) >> 2;
        recomp_win32_dispatch(cpu, idx);
        return;
    }

    /* COM vtable trampoline */
    if (addr >= RECOMP_COM_TRAMPOLINE_BASE && addr < RECOMP_RETURN_SENTINEL) {
        uint32_t idx = (addr - RECOMP_COM_TRAMPOLINE_BASE) >> 2;
        recomp_com_dispatch(cpu, idx);
        return;
    }

    /* Binary search in generated dispatch table */
    size_t lo = 0, hi = g_recomp_dispatch_count;
    while (lo < hi) {
        size_t mid = lo + ((hi - lo) >> 1);
        uint32_t mid_addr = g_recomp_dispatch_table[mid].addr;
        if (mid_addr == addr) {
            g_recomp_dispatch_table[mid].fn(cpu);
            return;
        }
        if (mid_addr < addr) lo = mid + 1;
        else hi = mid;
    }

    fprintf(stderr, "[recomp] UNKNOWN CALL TARGET 0x%08x (esp=0x%08x, ret=0x%08x)\n",
            addr, cpu->esp, mem_r32(cpu, cpu->esp));
    cpu->halted = 1;
    cpu->exit_code = 2;
}
