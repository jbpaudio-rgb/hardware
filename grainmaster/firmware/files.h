// Boucles et samples sur la carte microSD, en fichiers WAV a la racine. Rien de materiel ici : essaye par tests/files_test.cpp
// Un fichier sauve par la machine porte aussi ses reglages et ses quatre scenes, dans un bloc « gmst » que les logiciels de son ignorent.
#pragma once
#include "ui.h"
#include "ff.h"
namespace gu
{
constexpr int kFiles = 999, kChunk = 16384, kDataPos = 4096; // les sons commencent a 4096 octets : les ecritures tombent juste sur les secteurs
struct FileName { char show[18], open[62]; };
// Memoire de travail, a mettre dans une RAM que le lecteur de carte peut atteindre
struct alignas(32) FileWork { uint8_t buf[kChunk]; FATFS fs; FIL f; };

class Files
{
  public:
    enum Msg { NONE, NOCARD, FULL, BAD, STOPPED, SAVED, LOADED, ERR, GONE };
    FileName *list; int count = 0; bool card = false;
    Files(FileName *l, FileWork &w) : list(l), w_(w) {}

    bool Active() const { return job_ != 0; }
    bool Loading() const { return job_ == 2; }
    int  Percent() const { return total_ > 0 ? (int)(100 * (int64_t)done_ / total_) : 0; }
    int  Frames() const { return n_; }      // apres LOADED : longueur de la boucle
    const char *Name() const { return name_; }

    // Relit la carte. Refait tout a chaque fois : la carte a pu changer
    void Scan()
    {
        if(job_) return; count = 0; last_ = 0; card = f_mount(&w_.fs, "", 1) == FR_OK; if(!card) return;
        DIR d; static FILINFO i; if(f_opendir(&d, "") != FR_OK) { card = false; return; }
        while(count < kFiles && f_readdir(&d, &i) == FR_OK && i.fname[0])
        {
            const int n = (int)strlen(i.fname); if(i.fattrib & (AM_DIR | AM_HID | AM_SYS) || i.fname[0] == '.' || n < 5 || !Same(i.fname + n - 4, ".WAV")) continue;
            FileName q; memset(&q, 0, sizeof q); for(int k = 0; k < n - 4 && k < 17; k++) { char c = i.fname[k]; if(c >= 'a' && c <= 'z') c -= 32; for(const char *a = "\x82" "E\x8A" "E\x88" "E\x85" "A\x83" "A\x87" "C\x93" "O\x97" "U\x90" "E"; *a; a += 2) if(c == *a) c = a[1]; q.show[k] = c == '_' ? ' ' : c < 32 || c > 90 ? '?' : c; }
            strcpy(q.open, i.altname[0] && (n > 60 || strchr(i.fname, '?')) ? i.altname : i.fname); // le nom court seulement si le long ne passe pas
            if(strncmp(q.show, "BOUCLE ", 7) == 0) { int v = 0; for(const char *c = q.show + 7; *c >= '0' && *c <= '9' && v < 9999; c++) v = v * 10 + *c - '0'; if(v > last_) last_ = v; }
            int a = 0, b = count; while(a < b) { const int m = (a + b) / 2; if(strcmp(list[m].show, q.show) > 0) b = m; else a = m + 1; } memmove(list + a + 1, list + a, (count - a) * sizeof q); list[a] = q; count++;
        }
        f_closedir(&d);
    }

    // ------------------------------------------------ sauver
    Msg Save(int len, const Bank &b)
    {
        Scan(); if(!card) return NOCARD; if(last_ >= 999 || count >= kFiles) return FULL;
        snprintf(name_, sizeof name_, "BOUCLE %03d", last_ + 1); char p[20]; snprintf(p, sizeof p, "%s.WAV", name_); if(f_open(&w_.f, p, FA_WRITE | FA_CREATE_NEW) != FR_OK) return ERR;
        strcpy(path_, p); n_ = len; done_ = 0; total_ = len; uint8_t *h = w_.buf; memset(h, 0, kDataPos); const uint32_t data = len * 4;
        memcpy(h, "RIFF", 4); P32(h + 4, kDataPos - 8 + data); memcpy(h + 8, "WAVEfmt ", 8); P32(h + 16, 16); P32(h + 20, 1 | 2 << 16); P32(h + 24, kRate); P32(h + 28, kRate * 4); P32(h + 32, 4 | 16 << 16);
        memcpy(h + 36, "gmst", 4); P32(h + 40, kDataPos - 52); memcpy(h + 44, &b, sizeof b); memcpy(h + kDataPos - 8, "data", 4); P32(h + kDataPos - 4, data);
        UINT k; if(f_write(&w_.f, h, kDataPos, &k) != FR_OK || k != kDataPos) return Drop(FULL); job_ = 1; return NONE;
    }
    template <class G> Msg SaveStep(G frame)
    {
        const int n = n_ - done_ < kChunk / 4 ? n_ - done_ : kChunk / 4; Fr *o = (Fr *)w_.buf; for(int i = 0; i < n; i++) o[i] = frame(done_ + i);
        UINT k = 0; const FRESULT r = f_write(&w_.f, w_.buf, n * 4, &k); if(r != FR_OK) return Drop(ERR); if((int)k != n * 4) return Drop(FULL); done_ += n;
        if(done_ < n_) return NONE; job_ = 0; if(f_close(&w_.f) != FR_OK) return ERR; Scan(); return SAVED;
    }
    Msg Delete(int i) { if(i < 0 || i >= count || f_unlink(list[i].open) != FR_OK) return ERR; Scan(); return GONE; }
    Msg Drop(Msg m) { const bool wr = job_ != 2; job_ = 0; f_close(&w_.f); if(wr) f_unlink(path_); return m; }

    // ------------------------------------------------ charger. Open verifie tout avant qu'on touche a la boucle en memoire
    Msg Open(int i, Bank &b, bool &hasBank)
    {
        hasBank = false; if(i < 0 || i >= count) return ERR; strcpy(name_, list[i].show); if(f_open(&w_.f, list[i].open, FA_READ) != FR_OK) { card = false; return NOCARD; }
        uint8_t h[40]; int fmt = 0; uint32_t end = f_size(&w_.f), at = 12; ch_ = 0; UINT k;
        if(!Get(h, 12) || memcmp(h, "RIFF", 4) || memcmp(h + 8, "WAVE", 4)) return Shut(BAD);
        while(at + 8 <= end)
        {
            if(f_lseek(&w_.f, at) != FR_OK || !Get(h, 8)) return Shut(BAD); uint32_t z = G32(h + 4); at += 8;
            if(!memcmp(h, "fmt ", 4)) { if(z < 16 || !Get(h, z < 40 ? 16 : 40)) return Shut(BAD); fmt = h[0] | h[1] << 8; ch_ = h[2] | h[3] << 8; rate_ = G32(h + 4); bits_ = h[14] | h[15] << 8; if(fmt == 0xFFFE && z >= 40) fmt = h[24] | h[25] << 8; }
            else if(!memcmp(h, "gmst", 4)) { if(z >= sizeof b && f_read(&w_.f, &b, sizeof b, &k) == FR_OK && k == sizeof b) hasBank = true; }
            else if(!memcmp(h, "data", 4))
            {
                if(!ch_ || ch_ > 32 || rate_ < 4000 || rate_ > 384000) return Shut(BAD); flt_ = fmt == 3; if(!((fmt == 1 && (bits_ == 8 || bits_ == 16 || bits_ == 24 || bits_ == 32)) || (flt_ && bits_ == 32))) return Shut(BAD);
                if(z > end - at) z = end - at; size_ = bits_ / 8 * ch_; const int in = z / size_; step_ = rate_ / (double)kRate; const double out = in / step_; n_ = out > kMax ? kMax : (int)out; if(n_ < 64) return Shut(BAD);
                left_ = in; pos_ = -3; done_ = 0; total_ = n_; memset(q_, 0, sizeof q_); if(f_lseek(&w_.f, at) != FR_OK) return Shut(BAD); job_ = 2; return NONE;
            }
            if(z > end - at) break; at += z + (z & 1);
        }
        return Shut(BAD);
    }
    Msg LoadStep(Fr *out)
    {
        const int cap = kChunk / size_; int want = left_ < cap ? left_ : cap; UINT k = 0; if(want && (f_read(&w_.f, w_.buf, want * size_, &k) != FR_OK || (int)k < want * size_)) { return Shut(ERR); } left_ -= want;
        const uint8_t *p = w_.buf; const int two = ch_ > 1 ? bits_ / 8 : 0; const bool tail = want == 0; if(tail) want = 4; // un petit bout de silence pour vider le filtre
        if(step_ == 1) { for(int i = 0; i < want && !tail && done_ < n_; i++, p += size_) out[done_++] = {I(p), I(p + two)}; }
        else for(int i = 0; i < want && done_ < n_; i++) // cubique : quatre points autour de la position demandee
        {
            memmove(q_, q_ + 1, 3 * sizeof q_[0]); if(tail) q_[3] = q_[2]; else { q_[3] = {I(p), I(p + two)}; p += size_; } if(pos_ == -3) q_[2] = q_[3]; pos_++;
            while(done_ < n_ && done_ * step_ < pos_ + 1.0) { const float t = (float)(done_ * step_ - pos_); if(t < 0) break; out[done_++] = {Cub(q_[0].l, q_[1].l, q_[2].l, q_[3].l, t), Cub(q_[0].r, q_[1].r, q_[2].r, q_[3].r, t)}; }
        }
        if(done_ < n_ && tail) { n_ = done_; } if(done_ < n_) return NONE; Shut(NONE); return n_ >= 64 ? LOADED : BAD;
    }

  private:
    FileWork &w_; int job_ = 0, n_ = 0, done_ = 0, total_ = 0, last_ = 0, ch_ = 0, bits_ = 0, size_ = 0, left_ = 0, pos_ = 0; uint32_t rate_ = 0; bool flt_ = false; double step_ = 1; Fr q_[4]; char name_[20] = {}, path_[20] = {};
    static bool     Same(const char *a, const char *b) { for(; *b; a++, b++) if((*a >= 'a' ? *a - 32 : *a) != *b) return false; return true; }
    static void     P32(uint8_t *p, uint32_t v) { memcpy(p, &v, 4); }
    static uint32_t G32(const uint8_t *p) { uint32_t v; memcpy(&v, p, 4); return v; }
    bool Get(uint8_t *p, UINT n) { UINT k; return f_read(&w_.f, p, n, &k) == FR_OK && k == n; }
    Msg  Shut(Msg m) { job_ = 0; f_close(&w_.f); return m; }
    static int16_t Cut(float x) { return (int16_t)(x > 32767 ? 32767 : x < -32768 ? -32768 : lrintf(x)); }
    static int16_t Cub(float a, float b, float c, float d, float t) { return Cut(b + .5f * t * (c - a + t * (2 * a - 5 * b + 4 * c - d + t * (3 * (b - c) + d - a)))); }
    int16_t I(const uint8_t *p) const
    {
        if(flt_) { float v; memcpy(&v, p, 4); return v == v ? Cut(v * 32767) : 0; }
        return bits_ == 8 ? (int16_t)((p[0] - 128) * 256) : (int16_t)(p[bits_ / 8 - 2] | p[bits_ / 8 - 1] << 8);
    }
};
}
