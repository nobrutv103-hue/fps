#include <jni.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#define GOT_SWAP 0x01697fdcUL

typedef unsigned int (*swap_t)(void *, void *);
static swap_t original;
static volatile int total;

static unsigned int contar(void *tela, void *superficie) {
    __sync_add_and_fetch(&total, 1);
    return original(tela, superficie);
}

static uintptr_t base_do_jogo(void) {
    char linha[512];
    unsigned long inicio, pos, base = 0;
    FILE *f = fopen("/proc/self/maps", "r");
    if (!f) return 0;
    while (fgets(linha, sizeof linha, f)) {
        if (strstr(linha, "libminecraftpe.so") &&
            sscanf(linha, "%lx-%*x %*s %lx", &inicio, &pos) == 2 && pos == 0) {
            base = inicio;
            break;
        }
    }
    fclose(f);
    return base;
}

static int instalar(void) {
    uintptr_t base = base_do_jogo();
    if (!base) return 0;
    swap_t *vaga = (swap_t *)(base + GOT_SWAP);
    long pagina = sysconf(_SC_PAGESI
