#include "recomp_cpu.h"
#include "recomp_hal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef __PS4__
#include <fcntl.h>
#include <unistd.h>
static int g_ps4_debug_log = 0;
void ps4_trace(const char *msg) {
    if (!g_ps4_debug_log) return;
    int fd = open("/data/messiah/recomp.log", O_WRONLY | O_CREAT | O_APPEND, 0666);
    if (fd >= 0) {
        (void)write(fd, msg, strlen(msg));
        (void)write(fd, "\n", 1);
        close(fd);
    }
}
#endif

uint8_t *g_recomp_mem = NULL;
uint32_t g_recomp_mem_size = 0;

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
    FILE *df = fopen("/data/messiah/debug.flag", "rb");
    if (df) { fclose(df); g_ps4_debug_log = 1; unlink("/data/messiah/recomp.log"); }
    ps4_trace("[1] main() entered");
    const char *exe_path = "/app0/app/MessiahD3D.exe";
    FILE *probe = fopen(exe_path, "rb");
    if (probe) {
        fclose(probe);
        recomp_set_game_root("/app0/app");
        ps4_trace("[2] root=/app0/app");
    } else {
        exe_path = "/data/messiah/MessiahD3D.exe";
        recomp_set_game_root("/data/messiah");
        ps4_trace("[2] root=/data/messiah");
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

#ifdef __PS4__
    ps4_trace("[3] calling hal_init");
#endif
    if (hal_init(640, 480, "Messiah (Static Recomp)", headless, screenshot, max_frames) != 0) {
#ifdef __PS4__
        ps4_trace("[3-ERR] hal_init failed");
#endif
        fprintf(stderr, "[recomp] HAL init failed\n");
        return 1;
    }
#ifdef __PS4__
    ps4_trace("[4] hal_init OK, allocating arena");
#endif

    RecompCpu cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.mem_size = RECOMP_ARENA_SIZE;
    cpu.mem = (uint8_t *)calloc(1, cpu.mem_size);
    if (!cpu.mem) {
#ifdef __PS4__
        ps4_trace("[4-ERR] arena calloc failed");
#endif
        fprintf(stderr, "[recomp] Failed to allocate %u-byte arena\n", cpu.mem_size);
        hal_shutdown();
        return 1;
    }
    g_recomp_mem = cpu.mem;
    g_recomp_mem_size = cpu.mem_size;

    cpu.esp = RECOMP_STACK_TOP;
    cpu.heap_cursor = RECOMP_HEAP_BASE;
    cpu.fp_cw = 0x037Fu;
    cpu.fs0 = 0xFFFFFFFFu;
    cpu.fs_teb = 0x00100000u;

    uint32_t entry = 0;
#ifdef __PS4__
    ps4_trace("[5] arena OK, loading PE");
#endif
    if (recomp_load_pe(&cpu, exe_path, &entry) != 0) {
#ifdef __PS4__
        ps4_trace("[5-ERR] recomp_load_pe failed");
#endif
        free(cpu.mem);
        hal_shutdown();
        return 1;
    }

    push32(&cpu, RECOMP_RETURN_SENTINEL);
#ifdef __PS4__
    ps4_trace("[6] PE loaded OK, entering lifted code");
#endif
    fprintf(stderr, "[recomp] Entering 0x%08x...\n", entry);
    recomp_call(&cpu, entry);
#ifdef __PS4__
    ps4_trace("[7] recomp_call returned");
#endif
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
