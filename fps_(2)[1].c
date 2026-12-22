#include <jni.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

/* posicao de eglSwapBuffers na GOT do libminecraftpe.so DESTE APK */
#define GOT_SWAP 0x01697fdcUL

/* posicao de eglSwapInterval na mesma GOT */
#define GOT_INTERVALO 0x01697fd8UL

typedef unsigned int (*swap_t)(void *, void *);
typedef unsigned int (*intervalo_t)(void *, int);
static intervalo_t intervalo;
static swap_t original;
static volatile int total;

static unsigned int contar(void *tela, void *superficie) {
    __sync_add_and_fetch(&total, 1);
    intervalo(tela, 0); /* 0 = nao esperar a tela */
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
    long pagina = sysconf(_SC_PAGESIZE);
    void *ini = (void *)((uintptr_t)vaga & ~(uintptr_t)(pagina - 1));
    if (mprotect(ini, pagina, PROT_READ | PROT_WRITE)) return 0;
    intervalo = *(intervalo_t *)(base + GOT_INTERVALO);
    original = *vaga;
    *vaga = contar;
    return 1;
}

/* quadros desenhados desde a ultima chamada; -1 se o gancho falhou */
JNIEXPORT jint JNICALL Java_com_garaa_Fps_quadros(JNIEnv *env, jclass c) {
    if (!original && !instalar()) return -1;
    return __sync_lock_test_and_set(&total, 0);
}
