// Compte les instructions par echantillon sur un Cortex-M7 emule (carte mps2-an500 de QEMU). Demarrage repris de drone-unit/moteur-cpp.
#define GU_SECONDS 12
#include <cstdio>
#include <new>
#include "../../engine.h"
#include "../../textures.h"
extern "C" { extern uint32_t _sd, _ed, _ld, _sb, _eb, _st; int main(); void rst();
static int sh(int op, const void *a) { register int r0 asm("r0") = op; register const void *r1 asm("r1") = a; asm volatile("bkpt 0xAB" : "+r"(r0) : "r"(r1) : "memory"); return r0; }
void hf() { sh(4, "FAUTE\n"); sh(0x18, (void *)0x20026); for(;;); } }
__attribute__((section(".vec"), used)) void *const vec[16] = {&_st, (void *)rst, (void *)hf, (void *)hf, (void *)hf, (void *)hf, (void *)hf};
extern "C" void rst() { *(volatile uint32_t *)0xE000ED88 |= 0xF << 20; asm("dsb;isb"); uint32_t *s = &_ld, *d = &_sd; while(d < &_ed) *d++ = *s++; for(d = &_sb; d < &_eb;) *d++ = 0; main(); sh(0x18, (void *)0x20026); }
extern "C" { void *_sbrk(int n) { static char h_[8192]; static char *h = h_; char *p = h; h += n; return p; } int _write(int, char *, int) { return 0; } int _read(int, char *, int) { return 0; } int _close(int) { return 0; } int _lseek(int, int, int) { return 0; } int _fstat(int, void *) { return 0; } int _isatty(int) { return 1; } void _exit(int) { for(;;); } int _kill(int, int) { return 0; } int _getpid() { return 1; } void _fini() {} void _init() {} void *__dso_handle; }
#define TICK ((volatile uint32_t *)0xE000E010)
using namespace gu;
__attribute__((section(".big"))) static Fr A[kMax], B[kMax]; __attribute__((section(".big"))) static float ec[kEcho][2]; static Engine E;
int main()
{
    static float l[48], r[48], in[48]; char t[160]; TICK[1] = 0xFFFFFF; TICK[2] = 0; TICK[0] = 5;
    for(int k = 0; k < 15; k++)
    {
        const int n = kRate * 4; for(int i = 0; i < n; i++) A[i] = {(int16_t)((i * 37) % 20000 - 10000), (int16_t)((i * 53) % 20000 - 10000)}; new(&E) Engine; E.Init(A, B, ec, 1); E.SetBlock(48); E.Prepare(n); E.Command(C_LOADED); E.p.on = 1; const char *name;
        if(k < 12) { const Texture &T = kTex[k]; name = T.name; for(auto &a : T.set) { if(a[0] < 0) break; E.p.v[a[0]] = a[1] * .01f; } for(auto &a : T.mod) { if(a[0] < 0) break; E.p.D[a[0]][a[1]] = a[2] * .01f; } for(int m = 0; m < 4; m++) { E.p.mr[m] = T.mr[m] * .01f; E.p.ms[m] = T.ms[m]; } E.p.env = T.env; E.p.gch = T.gch; }
        else { name = k == 12 ? "TOUT AU MAXIMUM" : k == 13 ? "+ COUCHE" : "+ SCATTER"; for(int i = 0; i < NP; i++) E.p.v[i] = .9f; E.p.v[SPEED] = 1; E.p.v[LEN] = 1; E.p.v[DENS] = 1; E.p.v[SIZE] = .9f; E.p.v[WOW] = .5f; E.p.v[CUT] = .3f; if(k > 12) E.Command(C_REC); E.p.scat = k == 14; }
        for(int i = 0; i < 48; i++) in[i] = .1f; double sum = 0; uint32_t mx = 0; int g = 0;
        for(int b = 0; b < 3000; b++) { const uint32_t a = TICK[2]; E.Process(in, in, l, r, 48); const uint32_t c = (a - TICK[2]) & 0xFFFFFF; if(b < 1000) continue; sum += c; if(c > mx) mx = c; for(auto &q : E.v) g += q.on; }
        snprintf(t, sizeof t, "%-16s instructions par echantillon : moyenne %5d, pire bloc %5d   grains %d.%d\n", name, (int)(sum / 2000 * 40 / 48), (int)(mx * 40 / 48), g / 2000, g / 200 % 10); sh(4, t);
    }
}
