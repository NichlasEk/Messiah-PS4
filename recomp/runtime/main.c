#include "recomp_cpu.h"
#include "recomp_hal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern void recomp_set_game_root(const char *root);

#ifdef __PS4__
#define RECOMP_ARENA_SIZE (256u * 1024u * 1024u) /* 256 MB fits PS4 flexible memory */
#else
#define RECOMP_ARENA_SIZE (512u * 1024u * 1024u) /* 512 MB */
#endif
#define RECOMP_STACK_TOP  0x02000000u
#define RECOMP_HEAP_BASE  0x04000000u

int main(int argc, char **argv) {
#ifdef __PS4__
    const char *exe_path = "/app0/app/MessiahD3D.exe";
    FILE *probe = fopen(exe_path, "rb");
    if (probe) {
        fclose(probe);
        recomp_set_game_root("/app0/app");
    } else {
        exe_path = "/data/messiah/MessiahD3D.exe";
        recomp_set_game_root("/data/messiah");
    }
#else
    const char *exe_path = "media/extracted/app/MessiahD3D.exe";
#endif
    const char *screenshot = NULL;
    int headless = 0;
    int max_frames = 0;

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--headless") == 0) {
            headless = 1;
        } else if (strcmp(argv[i], "--screenshot") == 0 && i + 1 < argc) {
            screenshot = argv[++i];
        } else if (strcmp(argv[i], "--frames") == 0 && i + 1 < argc) {
            max_frames = atoi(argv[++i]);
        } else {
            exe_path = argv[i];
        }
    }

    if (hal_init(640, 480, "Messiah (Static Recomp)", headless, screenshot, max_frames) != 0) {
        fprintf(stderr, "[recomp] HAL init failed\n");
        return 1;
    }

    RecompCpu cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.mem_size = RECOMP_ARENA_SIZE;
    cpu.mem = (uint8_t *)calloc(1, cpu.mem_size);
    if (!cpu.mem) {
        fprintf(stderr, "[recomp] Failed to allocate %u-byte arena\n", cpu.mem_size);
        hal_shutdown();
        return 1;
    }

    cpu.esp = RECOMP_STACK_TOP;
    cpu.heap_cursor = RECOMP_HEAP_BASE;
    cpu.fp_cw = 0x037Fu;
    cpu.fs0 = 0xFFFFFFFFu;
    cpu.fs_teb = 0x00100000u;

    uint32_t entry = 0;
    if (recomp_load_pe(&cpu, exe_path, &entry) != 0) {
        free(cpu.mem);
        hal_shutdown();
        return 1;
    }

    push32(&cpu, RECOMP_RETURN_SENTINEL);
    fprintf(stderr, "[recomp] Entering 0x%08x...\n", entry);
    recomp_call(&cpu, entry);
    fprintf(stderr, "[recomp] Stopped: halted=%d exit_code=%u calls=%llu eax=0x%08x esp=0x%08x\n",
            cpu.halted, cpu.exit_code, (unsigned long long)cpu.call_count, cpu.eax, cpu.esp);

    free(cpu.mem);
    hal_shutdown();
#ifdef __PS4__
    /* Avoid shadPS4's known guest-exit RAM leak (process.cpp:333) */
    for (;;) {
        extern unsigned int sceKernelUsleep(unsigned int usec);
        sceKernelUsleep(100000u);
    }
#endif
    return (int)cpu.exit_code;
}
