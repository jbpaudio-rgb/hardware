// main.cpp — PolyProto v2, synthé poly 6 voix sur Daisy Seed (avec le bootloader de la Daisy)
// Matériel : 19 potentiomètres (16 via CD74HC4067 + 3 directs), OLED SSD1306 I2C 128 x 64,
// MIDI TRS 3,5 mm type A (H11L1) + USB MIDI, 4 flèches + OK + BACK.
#include "daisy_seed.h"
#include "dev/oled_ssd130x.h"
#define ENG_SDRAM DSY_SDRAM_BSS // mémoire du GRANULAR en SDRAM
#include "engine.h"
#include "pixfont.h"
#include <cstdio>
#include <cstring>

using namespace daisy;
using namespace daisy::seed;

// ---------------------------------------------------------------- brochage
static const Pin kMuxSel[4]   = {D1, D2, D3, D4};          // CD74HC4067 S0..S3, SIG -> A0 (D15)
static const Pin kBtnPins[6]  = {D7, D8, D9, D10, D5, D6}; // UP DOWN LEFT RIGHT OK BACK (vers GND)
enum Btn { B_UP, B_DOWN, B_LEFT, B_RIGHT, B_OK, B_BACK, B_COUNT };
// Potentiomètres directs : CUTOFF A1 (D16), RESO A2 (D17), VOLUME A3 (D18)
// MIDI TRS 3,5 mm : USART1 RX = D14. OLED : SCL D11, SDA D12.

static const int kMuxMap[16]   = {P_WFA, P_OCTA, P_WFB, P_TUNEB, P_MIX, P_NOISE, P_FENV, P_HP,
                                  P_ATT, P_DEC, P_SUS, P_GLIDE, P_L1RATE, P_L1AMT, P_L2RATE, P_L2AMT};
static const int kDirectMap[3] = {P_CUT, P_RES, P_VOL};

static const char *kParamName[P_COUNT] = {"WAVE A", "WAVE B", "OCT A", "TUNE B", "MIX", "NOISE",
                                          "CUTOFF", "RESO", "ENV AMT", "HPF",
                                          "ATTACK", "DECAY", "SUSTAIN", "GLIDE",
                                          "LFO1 RATE", "LFO1 AMT", "LFO2 RATE", "LFO2 AMT",
                                          "VOLUME", "LFO1 DEST", "LFO2 DEST", "MODE", "OSC A", "OSC B", "LFO1 WAVE", "LFO2 WAVE", "FILTER",
                                          "DRIVE", "CURVE", "VELOCITY", "AGE", "OUTPUT", "GLIDE MODE", "SOURCE"};
static const char *kModeName[3]        = {"POLY", "UNISON", "MONO"};
static const char *kOscName[2]         = {"HARD", "SOFT"};
static const char *kDstName[DST_COUNT] = {"PITCH", "PITCH B", "WAVE A", "WAVE B", "MIX",
                                          "SOURCE", "CUTOFF", "RESO", "HPF", "AMP"};
static const char *kDrvName[DR_COUNT]  = {"CLEAN", "WARM", "HOT"};
static const char *kEcName[EC_COUNT]   = {"VINTAGE", "PUNCH", "SLOW"};
static const char *kVelName[VL_COUNT]  = {"VEL OFF", "VEL SOFT", "VEL FULL"};
static const char *kAgeName[AG_COUNT]  = {"NEW", "USED", "OLD"};
static const char *kOutName[OS_COUNT]  = {"CLEAN", "TAPE", "FUZZ", "LO-FI"};
static const char *kGlName[GM_COUNT]   = {"ALWAYS", "LEGATO"};
static const char *kFtName[FT_COUNT]   = {"LADDER", "SEM", "MS-20", "DIODE"};
static const char *kLfoName[LW_COUNT]  = {"TRI", "SINE", "SAW DN", "SAW UP", "SQUARE", "S&H"};
static const char *kSrcName[SR_COUNT]  = {"NOISE", "SUB OSC", "RING MOD", "FM", "FOLD", "BITCRUSH", "FEEDBACK", "GRANULAR"};
static const char *kSpName[SR_COUNT][3] = {{"AMOUNT", "COLOR", ""},      {"AMOUNT", "OCTAVE", "WAVE"},
                                           {"AMOUNT", "SOURCE", "RATIO"}, {"AMOUNT", "RATIO", ""},
                                           {"AMOUNT", "SYMMETRY", ""},    {"AMOUNT", "BITS", "RATE"},
                                           {"AMOUNT", "TONE", ""},        {"AMOUNT", "SIZE", "DENSITY"}};
static const char *kColName[4]  = {"WHITE", "PINK", "BROWN", "DIGITAL"};
static const char *kSubWName[3] = {"SQUARE", "SINE", "SAW"};
static const char *kRingSName[3] = {"OSC A", "OSC B", "MIX"};

// ---------------------------------------------------------------- presets
static constexpr int      kNameLen = 10;
static constexpr int      kSlots   = 16;
// Les presets vont à la fin de la flash QSPI de 8 Mo, loin du programme (rangé au début par le bootloader)
static constexpr uint32_t kStorageOffset = 0x7F0000;
static constexpr uint32_t kMagic   = 0x504F4C38; // change quand le format des presets change

struct Preset
{
    char  name[kNameLen + 1];
    float v[P_COUNT];
};

struct Bank
{
    uint32_t magic;
    uint8_t  midiCh;    // 0 = omni, 1..16
    uint8_t  bendRange; // demi-tons
    uint8_t  lastSlot;
    Preset   slot[kSlots];
    bool operator!=(const Bank &o) const { return memcmp(this, &o, sizeof(Bank)) != 0; }
};

static const float kDefault[P_COUNT] = {.4f, .4f, .5f, .4f, .5f, 0, .6f, .3f, .4f, 0,
                                        .05f, .4f, .7f, 0, .4f, 0, .3f, 0, .7f,
                                        DST_PITCH, DST_CUTOFF, MODE_POLY, OSC_HARD, OSC_HARD, LW_TRI, LW_TRI, FT_LADDER,
                                        DR_WARM, EC_VINTAGE, VL_OFF, AG_USED, OS_CLEAN, GM_ALWAYS, SR_NOISE,
                                        // NOISE/OTHERS : AMOUNT puis réglages de chaque source
                                        0, 0, 0,   0, 0, .5f,   0, 0, .2f,   0, .44f, 0,
                                        0, .5f, 0, 0, .4f, .5f, 0, .6f, 0,   0, .4f, .5f};

// Presets d'usine en table compacte : nombre de réglages, puis paires (paramètre, valeur).
// Valeur : réglage x 200 pour les boutons (0..200), choix direct pour les menus (mode, oscillateur, LFO, filtre).
static const char *kFacName[] = {"MONO BASS", "ACID BASS", "SUB BASS", "PUNCH BASS", "UNI LEAD", "SAW LEAD", "BRASS", "FUZZ LEAD", "PAD", "STRINGS", "SOFT SWEEP", "OLD STRINGS", "SOFT KEYS", "PLUCK", "RANDOMIZER", "INIT"};
static const uint8_t kFac[] = {
    14, P_MODE, MODE_MONO, P_WFA, 90, P_WFB, 180, P_OCTA, 50, P_MIX, 90, P_CUT, 50, P_RES, 110, P_FENV, 120, P_ATT, 0, P_DEC, 70, P_SUS, 60, P_GLIDE, 50, P_ECURVE, EC_PUNCH, P_OUT, OS_TAPE, // MONO BASS
    16, P_MODE, MODE_MONO, P_FTYPE, FT_DIODE, P_WFA, 90, P_OCTA, 50, P_MIX, 0, P_CUT, 40, P_RES, 150, P_FENV, 110, P_ATT, 0, P_DEC, 60, P_SUS, 0, P_GLIDE, 30, P_DRIVE, DR_HOT, P_ECURVE, EC_PUNCH, P_GLMODE, GM_LEGATO, P_VEL, VL_SOFT, // ACID BASS
    19, P_SRC, SR_SUB, P_SP0 + 3, 120, P_SP0 + 4, 0, P_SP0 + 5, 100, P_MODE, MODE_MONO, P_OSCA, OSC_SOFT, P_OSCB, OSC_SOFT, P_WFA, 200, P_WFB, 100, P_OCTA, 50, P_TUNEB, 40, P_MIX, 60, P_CUT, 90, P_RES, 20, P_FENV, 20, P_ATT, 0, P_DEC, 100, P_SUS, 180, P_GLIDE, 20, // SUB BASS
    18, P_SRC, SR_FEEDBACK, P_SP0 + 18, 80, P_SP0 + 19, 120, P_MODE, MODE_MONO, P_WFA, 110, P_WFB, 90, P_OCTA, 50, P_TUNEB, 80, P_MIX, 80, P_CUT, 36, P_RES, 60, P_FENV, 130, P_ATT, 0, P_DEC, 56, P_SUS, 40, P_DRIVE, DR_HOT, P_ECURVE, EC_PUNCH, P_VEL, VL_FULL, // PUNCH BASS
    13, P_FTYPE, FT_MS20, P_MODE, MODE_UNISON, P_WFA, 40, P_WFB, 90, P_TUNEB, 140, P_CUT, 110, P_RES, 80, P_FENV, 70, P_ATT, 4, P_DEC, 80, P_SUS, 160, P_GLIDE, 40, P_AGE, AG_OLD, // UNI LEAD
    17, P_MODE, MODE_MONO, P_FTYPE, FT_MS20, P_WFA, 80, P_WFB, 80, P_TUNEB, 100, P_MIX, 100, P_CUT, 100, P_RES, 110, P_FENV, 80, P_ATT, 0, P_DEC, 90, P_SUS, 140, P_GLIDE, 30, P_L1AMT, 16, P_L1RATE, 90, P_DRIVE, DR_HOT, P_GLMODE, GM_LEGATO, // SAW LEAD
    14, P_WFA, 90, P_WFB, 90, P_TUNEB, 110, P_CUT, 76, P_RES, 40, P_FENV, 110, P_ATT, 44, P_DEC, 90, P_SUS, 130, P_L1AMT, 24, P_L1RATE, 84, P_VEL, VL_SOFT, P_OUT, OS_TAPE, P_AGE, AG_OLD, // BRASS
    17, P_MODE, MODE_MONO, P_FTYPE, FT_MS20, P_WFA, 40, P_WFB, 90, P_TUNEB, 140, P_MIX, 80, P_CUT, 110, P_RES, 90, P_FENV, 60, P_ATT, 0, P_DEC, 100, P_SUS, 160, P_GLIDE, 30, P_L1AMT, 20, P_L1RATE, 100, P_OUT, OS_FUZZ, P_GLMODE, GM_LEGATO, // FUZZ LEAD
    21, P_SRC, SR_NOISE, P_SP0 + 1, 76, P_WFA, 20, P_WFB, 150, P_TUNEB, 120, P_SP0, 30, P_CUT, 90, P_RES, 70, P_FENV, 40, P_ATT, 120, P_DEC, 140, P_SUS, 160, P_L1AMT, 70, P_L1RATE, 40, P_L1DST, DST_WAVEB, P_L1WAV, LW_SINE, P_L2AMT, 60, P_L2RATE, 30, P_L2WAV, LW_SINE, P_AGE, AG_OLD, P_OUT, OS_TAPE, P_ECURVE, EC_SLOW, // PAD
    19, P_SRC, SR_GRAIN, P_SP0 + 21, 60, P_SP0 + 22, 120, P_SP0 + 23, 140, P_FTYPE, FT_SEM, P_WFA, 0, P_WFB, 10, P_TUNEB, 100, P_CUT, 124, P_RES, 20, P_FENV, 20, P_ATT, 90, P_DEC, 120, P_SUS, 170, P_HP, 50, P_L2AMT, 50, P_L2RATE, 40, P_AGE, AG_OLD, P_DRIVE, DR_CLEAN, // STRINGS
    16, P_OSCA, OSC_SOFT, P_OSCB, OSC_SOFT, P_WFA, 40, P_WFB, 120, P_TUNEB, 110, P_CUT, 100, P_RES, 100, P_ATT, 80, P_DEC, 120, P_SUS, 160, P_L1DST, DST_WAVEA, P_L1WAV, LW_SINE, P_L1AMT, 120, P_L1RATE, 30, P_L2AMT, 70, P_L2RATE, 20, // SOFT SWEEP
    16, P_FTYPE, FT_SEM, P_WFA, 0, P_WFB, 0, P_TUNEB, 110, P_CUT, 100, P_RES, 30, P_FENV, 30, P_ATT, 110, P_DEC, 130, P_SUS, 170, P_HP, 60, P_L2AMT, 70, P_L2RATE, 30, P_AGE, AG_OLD, P_OUT, OS_TAPE, P_ECURVE, EC_SLOW, // OLD STRINGS
    17, P_SRC, SR_FM, P_SP0 + 9, 70, P_SP0 + 10, 88, P_OSCA, OSC_SOFT, P_OSCB, OSC_SOFT, P_WFA, 100, P_WFB, 200, P_TUNEB, 160, P_MIX, 70, P_CUT, 140, P_RES, 20, P_FENV, 30, P_ATT, 0, P_DEC, 100, P_SUS, 70, P_VEL, VL_FULL, P_OUT, OS_LOFI, // SOFT KEYS
    13, P_FTYPE, FT_SEM, P_WFA, 140, P_WFB, 90, P_TUNEB, 160, P_MIX, 70, P_CUT, 60, P_RES, 90, P_FENV, 140, P_ATT, 0, P_DEC, 60, P_SUS, 0, P_VEL, VL_FULL, P_ECURVE, EC_PUNCH, // PLUCK
    20, P_SRC, SR_CRUSH, P_SP0 + 15, 140, P_SP0 + 16, 70, P_SP0 + 17, 80, P_FTYPE, FT_DIODE, P_WFA, 40, P_WFB, 120, P_TUNEB, 140, P_CUT, 70, P_RES, 130, P_FENV, 50, P_ATT, 0, P_DEC, 70, P_SUS, 100, P_L1WAV, LW_SH, P_L1DST, DST_CUTOFF, P_L1AMT, 110, P_L1RATE, 90, P_OUT, OS_FUZZ, P_DRIVE, DR_HOT, // RANDOMIZER
    0, // INIT
};

static void SetName(Preset &pr, const char *name)
{
    memset(pr.name, ' ', kNameLen);
    pr.name[kNameLen] = 0;
    for(int i = 0; i < kNameLen && name[i]; i++) pr.name[i] = name[i];
}

static Bank FactoryBank()
{
    Bank b;
    memset(&b, 0, sizeof(b));
    b.magic = kMagic; b.midiCh = 0; b.bendRange = 2; b.lastSlot = 0;
    const uint8_t *t = kFac;
    for(int i = 0; i < kSlots; i++)
    {
        Preset &pr = b.slot[i];
        memcpy(pr.v, kDefault, sizeof(pr.v));
        SetName(pr, kFacName[i]);
        for(int n = *t++; n > 0; n--, t += 2) pr.v[t[0]] = (t[0] < P_KNOB_COUNT || t[0] >= P_SP0) ? t[1] * (1.f / 200) : t[1];
    }
    return b;
}

// ---------------------------------------------------------------- objets
static DaisySeed                           hw;
static Engine                              eng;
static MidiUartHandler                     midi;
static MidiUsbHandler                      usbMidi;
static OledDisplay<SSD130xI2c128x64Driver> oled;
static PersistentStorage<Bank>             storage(hw.qspi);
static Switch                              btn[B_COUNT];
static GPIO                                muxSel[4];

// File d'événements main -> callback audio (un écrivain, un lecteur)
struct Ev { uint8_t t, n, v; };
enum { EV_ON = 1, EV_OFF, EV_PANIC };
static volatile Ev       evq[64];
static volatile uint32_t evW = 0, evR = 0;
static void Push(uint8_t t, uint8_t n, uint8_t v = 127)
{
    uint32_t w = evW;
    if(w - evR >= 64) return;
    evq[w & 63].t = t;
    evq[w & 63].n = n;
    evq[w & 63].v = v;
    __DMB();
    evW = w + 1;
}

static void AudioCallback(AudioHandle::InputBuffer, AudioHandle::OutputBuffer out, size_t size)
{
    while(evR != evW)
    {
        Ev e{evq[evR & 63].t, evq[evR & 63].n, evq[evR & 63].v};
        if(e.t == EV_ON) eng.NoteOn(e.n, e.v * (1.f / 127));
        else if(e.t == EV_OFF) eng.NoteOff(e.n);
        else eng.Panic();
        evR = evR + 1;
    }
    eng.Render(out[0], size);
    memcpy(out[1], out[0], size * sizeof(float));
}

// ---------------------------------------------------------------- état
static float  cur[P_COUNT];
static float  potRaw[P_KNOB_COUNT], potLast[P_KNOB_COUNT];
static bool   potLock[P_KNOB_COUNT]; // soft takeover
static int8_t potSide[P_KNOB_COUNT];
static int    slot  = 0;
static bool   dirty = false;
static int    srcSel = 0; // réglage choisi sur la page NOISE/OTHERS (0 = AMOUNT)

// Le bouton NOISE règle le réglage choisi de la source affichée ; les autres boutons, leur paramètre
static int Src() { int s = (int)cur[P_SRC]; return s < 0 ? 0 : s >= SR_COUNT ? SR_COUNT - 1 : s; }
static int KTarget(int i) { return i == P_NOISE ? SrcIdx(Src(), srcSel) : i; }
static void Relock(int i)
{
    potLock[i] = true;
    potSide[i] = potRaw[i] < cur[KTarget(i)] ? -1 : 1;
}

static void SetParam(int i, float v)
{
    cur[i]   = v;
    eng.p[i] = v;
}

static void LoadSlot(int s)
{
    slot = (s + kSlots) % kSlots;
    Push(EV_PANIC, 0);
    const Preset &p = storage.GetSettings().slot[slot];
    for(int i = 0; i < P_COUNT; i++) SetParam(i, p.v[i]);
    srcSel = 0;
    for(int i = 0; i < P_KNOB_COUNT; i++) Relock(i);
    dirty = false;
}

// ---------------------------------------------------------------- dessin de base
// Tout passe par Px() : décalage horizontal pour l'animation d'entrée, et découpe aux bords.
static int gDx = 0;

static void Px(int x, int y, bool on = true)
{
    x += gDx;
    if(x < 0 || x > 127 || y < 0 || y > 63) return;
    oled.DrawPixel(x, y, on);
}
static void Fill(int x0, int y0, int x1, int y1, bool on = true)
{
    for(int y = y0; y <= y1; y++)
        for(int x = x0; x <= x1; x++) Px(x, y, on);
}
static void Frame(int x0, int y0, int x1, int y1)
{
    for(int x = x0; x <= x1; x++) { Px(x, y0); Px(x, y1); }
    for(int y = y0; y <= y1; y++) { Px(x0, y); Px(x1, y); }
}
static void Line(int x0, int y0, int x1, int y1, bool dotted = false)
{
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, e = dx + dy, n = 0;
    for(;;)
    {
        if(!dotted || (n++ & 1) == 0) Px(x0, y0);
        if(x0 == x1 && y0 == y1) break;
        int e2 = 2 * e;
        if(e2 >= dy) { e += dy; x0 += sx; }
        if(e2 <= dx) { e += dx; y0 += sy; }
    }
}

// Texte dans la police pixel de la façade (5 x 7, échelle 1 à 3)
static int TxtW(const char *s, int sc) { int n = (int)strlen(s); return n ? n * 6 * sc - sc : 0; }
static void Txt(int x, int y, const char *s, int sc = 1, bool on = true)
{
    for(; *s; s++, x += 6 * sc)
    {
        char        c = (*s >= 'a' && *s <= 'z') ? *s - 32 : *s;
        const char *f = strchr(kPixChars, c);
        if(!f || c == 0) continue;
        const uint8_t *g = kPix[f - kPixChars];
        for(int cx = 0; cx < 5; cx++)
            for(int cy = 0; cy < 7; cy++)
                if(g[cx] & (1 << cy))
                {
                    if(sc == 1) Px(x + cx, y + cy, on);
                    else Fill(x + cx * sc, y + cy * sc, x + cx * sc + sc - 1, y + cy * sc + sc - 1, on);
                }
    }
}
static void TxtR(int xr, int y, const char *s, int sc = 1) { Txt(xr - TxtW(s, sc) + 1, y, s, sc); }
static void TxtC(int xc, int y, const char *s, int sc = 1) { Txt(xc - TxtW(s, sc) / 2, y, s, sc); }

// ---------------------------------------------------------------- valeurs
static void FmtValue(int i, char *s, size_t n)
{
    float v = cur[KTarget(i)];
    auto  tim = [&](float sec) {
        if(sec < 1) snprintf(s, n, "%dMS", (int)lrintf(sec * 1000));
        else snprintf(s, n, "%d.%02dS", (int)sec, (int)lrintf((sec - (int)sec) * 100) % 100);
    };
    auto hz = [&](float f) {
        if(f < 1000) snprintf(s, n, "%dHZ", (int)lrintf(f));
        else snprintf(s, n, "%d.%dK", (int)(f / 1000), (int)(f / 100) % 10);
    };
    switch(i)
    {
        case P_WFA:
        case P_WFB:
        {
            int m = (int)cur[i == P_WFA ? P_OSCA : P_OSCB];
            if(m == OSC_SOFT)
            {
                if(v < .1f) snprintf(s, n, "SQUARE");
                else if(v < .45f) snprintf(s, n, "SQR>TRI");
                else if(v < .55f) snprintf(s, n, "TRIANGLE");
                else if(v < .9f) snprintf(s, n, "TRI>SINE");
                else snprintf(s, n, "SINE");
            }
            else if(v < .34f) snprintf(s, n, "SSAW %d%%", (int)lrintf((.34f - v) / .34f * 100));
            else if(v < .44f) snprintf(s, n, "SAW");
            else if(v < .56f) snprintf(s, n, "SAW>PULSE");
            else snprintf(s, n, "PULSE %d%%", (int)lrintf((.5f - (v - .5f) * .9f) * 100));
            break;
        }
        case P_OCTA: snprintf(s, n, "%+d OCT", (int)lrintf(v * 4) - 2); break;
        case P_TUNEB:
        {
            float x = kBT[(int)lrintf(v * 10)];
            if(x == (int)x) snprintf(s, n, "%+d ST", (int)x);
            else snprintf(s, n, "+%d CT", (int)lrintf(x * 100));
            break;
        }
        case P_MIX: snprintf(s, n, "%d/%d", (int)lrintf((1 - v) * 100), (int)lrintf(v * 100)); break;
        case P_CUT: hz(440.f * exp2f((20 + v * 115 - 69) / 12)); break;
        case P_HP: if(v < .01f) snprintf(s, n, "OFF"); else hz(20 * powf(100, v)); break;
        case P_ATT: tim(.001f + v * v * 4); break;
        case P_DEC: tim(.005f + v * v * 6); break;
        case P_GLIDE: if(v < .01f) snprintf(s, n, "OFF"); else tim(v * v * 1.2f); break;
        case P_L1RATE:
        case P_L2RATE:
        {
            float f = .05f + v * v * 20;
            snprintf(s, n, "%d.%02dHZ", (int)f, (int)lrintf((f - (int)f) * 100) % 100);
            break;
        }
        case P_NOISE:
        {
            int sr = Src();
            if(srcSel == 0) { snprintf(s, n, "%d%%", (int)lrintf(v * 100)); break; }
            int k = sr * 3 + srcSel;
            auto rat = [&](float r) { snprintf(s, n, "X%d.%d", (int)r, (int)lrintf(r * 10) % 10); };
            switch(k)
            {
                case 1: snprintf(s, n, "%s", kColName[Step(v, 4)]); break;
                case 4: snprintf(s, n, "-%d OCT", 1 + Step(v, 2)); break;
                case 5: snprintf(s, n, "%s", kSubWName[Step(v, 3)]); break;
                case 7: snprintf(s, n, "%s", kRingSName[Step(v, 3)]); break;
                case 8: rat(kRatio[Step(v, 8)]); break;
                case 10: rat(kRatio[Step(v, 8)]); break;
                case 13: snprintf(s, n, "%+d", (int)lrintf((v - .5f) * 200)); break;
                case 16: snprintf(s, n, "%d BITS", 1 + Step(v, 12)); break;
                case 17: hz(48000.f / (1 + (int)((1 - v) * (1 - v) * 47))); break;
                case 19: hz(120.f * powf(80.f, v)); break;
                case 22: snprintf(s, n, "%dMS", (480 + (int)(v * 2400)) / 48); break;
                default: snprintf(s, n, "%d%%", (int)lrintf(v * 100));
            }
            break;
        }
        default: snprintf(s, n, "%d%%", (int)lrintf(v * 100));
    }
}

// ---------------------------------------------------------------- écrans
enum Screen { SCR_HOME, SCR_MENU, SCR_SAVE, SCR_PONG };
static Screen   screen   = SCR_HOME;
static int      popParam = -1;
static uint32_t popStart = 0, popUntil = 0;
static constexpr uint32_t kStay = 0xFFFFFFFF; // la page du dernier paramètre touché reste jusqu'à BACK
static int      menuSel  = 0;
static const char *kMenu[] = {"MODE", "OSC A", "OSC B", "FILTER", "LFO1 DEST", "LFO2 DEST", "LFO1 WAVE", "LFO2 WAVE", "MIDI CH", "BEND", "SAVE", "REVERT", "UPDATE"};
static constexpr int kMenuCount = 13;
enum { M_MODE, M_OSCA, M_OSCB, M_FILTER, M_L1DST, M_L2DST, M_L1WAV, M_L2WAV, M_MIDICH, M_BEND, M_SAVE, M_REVERT, M_UPDATE };
static int  saveSlot = 0, saveCur = 0;
static char saveName[kNameLen + 1];
static const char kChars[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_.#&+*";
static uint32_t msgUntil = 0;
static char     msg[20];

static int oscSel = 0; // oscillateur sélectionné sur la page OSC (0 = A, 1 = B)

static void ShowParam(int i, uint32_t now)
{
    if(i == P_WFA || i == P_OCTA) oscSel = 0;
    if(i == P_WFB || i == P_TUNEB) oscSel = 1;
    if(popParam != i || now >= popUntil) popStart = now; // nouvelle page : elle glisse depuis la droite
    popParam = i;
    popUntil = kStay;
}

static void Flash(const char *t, uint32_t now)
{
    snprintf(msg, sizeof(msg), "%s", t);
    msgUntil = now + 1200;
}

static void Header(const char *left, const char *right)
{
    Txt(0, 0, left);
    TxtR(127, 0, right);
    for(int x = 0; x < 128; x += 2) Px(x, 9);
}

// Deux formes d'onde côte à côte, leur hauteur suit le MIX ; le bruit ajoute des points
static void PageOsc()
{
    float mix = cur[P_MIX], ga = cosf(mix * 1.5707963f), gb = sinf(mix * 1.5707963f);
    const int   ox[2] = {0, 66};
    const int   pw[2] = {P_WFA, P_WFB}, pm[2] = {P_OSCA, P_OSCB};
    const float g[2]  = {ga, gb};
    static uint32_t rnd = 1;
    for(int o = 0; o < 2; o++)
    {
        int mode = (int)cur[pm[o]], prevY = -1;
        Frame(ox[o], 12, ox[o] + 61, 52);
        if(o == oscSel) { Frame(ox[o] + 1, 13, ox[o] + 60, 51); Frame(ox[o] + 2, 14, ox[o] + 59, 50); } // contour épais : l'oscillateur sélectionné
        float wf = cur[pw[o]];
        for(int x = 0; x < 58; x++)
        {
            float t = fmodf(x / 38.f, 1.f), v = Engine::Shape(mode, wf, t) * g[o];
            int   y = 32 - (int)lrintf(v * 17);
            if(prevY >= 0) Line(ox[o] + 1 + x, prevY, ox[o] + 2 + x, y);
            prevY = y;
        }
        if(mode == OSC_HARD && wf < .34f) // SuperSaw : les dents désaccordées, en pointillé, s'écartent avec le réglage
        {
            float d = (.34f - wf) / .34f;
            for(int sd = -2; sd <= 2; sd++)
            {
                if(!sd) continue;
                float off = sd * d * .11f;
                for(int x = 0; x < 58; x += 2)
                {
                    float t = fmodf(x / 38.f + off + 2.f, 1.f);
                    Px(ox[o] + 2 + x, 32 - (int)lrintf((2 * t - 1) * .85f * d * g[o] * 17));
                }
            }
        }
        for(int k = 0; k < (int)(cur[SrcIdx(SR_NOISE, 0)] * 40); k++)
        {
            rnd = rnd * 1664525u + 1013904223u;
            Px(ox[o] + 2 + (rnd >> 8) % 58, 14 + (rnd >> 20) % 37);
        }
        char s[16];
        snprintf(s, sizeof(s), "%c %s", o ? 'B' : 'A', kOscName[mode]);
        TxtC(ox[o] + 31, 56, s);
    }
}

// NOISE/OTHERS : le réglage choisi, un dessin de ce que fait la source, et les 8 sources en bas (pleine = allumée)
static float SrcShape(int sr, float t, uint32_t &rnd, float &st)
{
    const float a = cur[SrcIdx(sr, 0)], p1 = cur[SrcIdx(sr, 1)], p2 = cur[SrcIdx(sr, 2)];
    const float sn = sinf(6.2831853f * t);
    rnd = rnd * 1664525u + 1013904223u;
    float w = (rnd >> 8) * (2.f / 16777216.f) - 1;
    switch(sr)
    {
        case SR_NOISE:
        {
            int c = Step(p1, 4);
            if(c == 1) st = st * .7f + w * .5f;
            else if(c == 2) st = st * .93f + w * .25f;
            else if(c == 3) { if(((int)(t * 512)) % 6 == 0) st = w > 0 ? .8f : -.8f; }
            else st = w;
            return st * (.15f + .85f * a);
        }
        case SR_SUB:
        {
            float u  = fmodf(t / (Step(p1, 2) ? 4.f : 2.f), 1.f), sw = Step(p2, 3);
            float sb = sw == 1 ? sinf(6.2831853f * u) : sw == 2 ? 2 * u - 1 : (u < .5f ? .8f : -.8f);
            return (2 * fmodf(t, 1.f) - 1) * .45f + sb * (.1f + .5f * a);
        }
        case SR_RING: return sn + a * (sn * sinf(6.2831853f * t * kRatio[Step(p2, 8)] * 2) - sn);
        case SR_FM: return sinf(6.2831853f * t + a * a * 6 * sinf(6.2831853f * t * kRatio[Step(p1, 8)]));
        case SR_FOLD: return sn + (a * 4 > 1 ? 1 : a * 4) * (sinf(1.5707963f * (sn * (1 + a * 7) + (p1 - .5f) * 1.6f * a)) - sn);
        case SR_CRUSH:
        {
            float q = exp2f((float)Step(p1, 12)), h = 1.f / (2 + (1 - p2) * 20);
            float th = floorf(t / h) * h, v = floorf(sinf(6.2831853f * th) * q + .5f) / q;
            return sn + a * (v - sn);
        }
        case SR_FEEDBACK: { float g = 1 + a * 6; float v = tanhf(sn * g + .3f * a * sinf(6.2831853f * t * 2)); return v * (.9f - .2f * p1 * a); }
        default: // GRANULAR : des grains en cloche, plus ou moins serrés
        {
            float len = .12f + p1 * .3f, per = len * (2.2f - 1.6f * p2), u = fmodf(t, per) / len;
            float env = u < 1 ? 4 * u * (1 - u) : 0;
            return sn + a * (sinf(6.2831853f * t * 3) * env * .9f - sn);
        }
    }
}

static void PageSource()
{
    int  sr = Src();
    char s[24];
    snprintf(s, sizeof(s), "< %s >", kSpName[sr][srcSel]);
    Txt(0, 12, s);
    uint32_t rnd = 7;
    float    st = 0;
    int      prevY = -1;
    for(int x = 0; x < 128; x++)
    {
        float v = SrcShape(sr, x / 64.f, rnd, st);
        v       = v > 1.2f ? 1.2f : v < -1.2f ? -1.2f : v;
        int y   = 35 - (int)lrintf(v * 12);
        if(prevY >= 0) Line(x - 1, prevY, x, y);
        prevY = y;
    }
    for(int k = 0; k < SR_COUNT; k++) // les 8 sources : remplie selon son AMOUNT, cadre épais = affichée
    {
        int x = 4 + k * 16;
        Frame(x, 54, x + 8, 62);
        // tramage : de vide à plein, la densité suit l'AMOUNT (l'écran n'a que noir et blanc)
        static const uint8_t kBayer[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
        float a = cur[SrcIdx(k, 0)];
        for(int yy = 0; yy < 7; yy++)
            for(int xx = 0; xx < 7; xx++)
                if(a > .005f && (kBayer[yy & 3][xx & 3] + .5f) / 16.f < a * 1.03f) Px(x + 1 + xx, 55 + yy);
        if(k == sr) Frame(x - 2, 52, x + 10, 63);
    }
}

// Réponse du filtre (passe-bas résonant + passe-haut) ; en pointillé, le sommet de l'enveloppe
static void PageFilter()
{
    int   ft = (int)cur[P_FTYPE];
    float rs = cur[P_RES];
    float R  = ft == FT_SEM ? 1 - .985f * rs : 1.05f - 1.5f * rs;
    if(R < .04f) R = .04f;
    float K  = ft == FT_DIODE ? 7.2f * rs : 3.8f * rs; // ladder 4 pôles ou diode 3 pôles
    float fh = cur[P_HP] < .01f ? 0 : 20 * powf(100, cur[P_HP]);
    Txt(0, 12, kFtName[ft]);
    TxtR(127, 12, kDrvName[(int)cur[P_DRIVE]]);
    for(int pass = 0; pass < 2; pass++)
    {
        float note = 20 + cur[P_CUT] * 115 + (pass ? cur[P_FENV] * 84 : 0);
        if(pass && cur[P_FENV] < .02f) break;
        float fc = 440.f * exp2f((note - 69) / 12);
        int   prevY = -1;
        for(int x = 0; x < 128; x++)
        {
            float f = 20.f * powf(1000.f, x / 127.f), r = f / fc, m;
            if(ft == FT_SEM || ft == FT_MS20) m = 1.f / sqrtf((1 - r * r) * (1 - r * r) + 4 * R * R * r * r);
            else
            {
                float re = 1 - r * r, im = 2 * r; // (1 + jr)^2
                if(ft == FT_DIODE) { float t = re - im * r; im = im + re * r; re = t; } // ^3
                else { float t = re * re - im * im; im = 2 * re * im; re = t; }        // ^4
                re += K;
                m = (1 + K) / sqrtf(re * re + im * im);
            }
            if(fh > 0) { float q = f / fh; m *= q / sqrtf(1 + q * q); }
            float db = 20 * log10f(m + 1e-6f);
            int   y  = 30 - (int)lrintf(db * .75f);
            y        = y < 12 ? 12 : y > 63 ? 63 : y;
            if(prevY >= 0) Line(x - 1, prevY, x, y, pass == 1);
            prevY = y;
        }
    }
}

static void PageEnv()
{
    if(popParam == P_GLIDE)
    {
        Txt(0, 12, kGlName[(int)cur[P_GLMODE]]);
        int w = 4 + (int)(cur[P_GLIDE] * 100);
        Line(0, 52, 10, 52);
        for(int x = 0; x <= w; x++)
        {
            float t = (float)x / w, y = 52 - 30 * (1 - expf(-4 * t)) / (1 - expf(-4.f));
            Px(10 + x, (int)y);
        }
        Line(10 + w, 22, 127, 22);
        return;
    }
    int   ec = (int)cur[P_ECURVE];
    Txt(0, 12, kEcName[ec]);
    TxtR(127, 12, kVelName[(int)cur[P_VEL]]);
    float dk = ec == EC_PUNCH ? -7.f : ec == EC_SLOW ? -2.6f : -4.6f; // pente du decay dessinée
    int   a = 2 + (int)(cur[P_ATT] * 36), d = 2 + (int)(cur[P_DEC] * 36), s = 26, top = 22, bot = 60;
    int   sy = bot - (int)(cur[P_SUS] * (bot - top));
    int   x0 = 2, x1 = x0 + a, x2 = x1 + d, x3 = x2 + s;
    Line(x0, bot, x1, top);
    int py = top;
    for(int x = x1; x <= x2; x++) // decay exponentiel
    {
        float t = (float)(x - x1) / d, y = sy + (top - sy) * expf(dk * t);
        Line(x - 1 < x1 ? x1 : x - 1, py, x, (int)y);
        py = (int)y;
    }
    Line(x2, sy, x3, sy);
    py = sy;
    for(int x = x3; x <= x3 + d; x++) // release = decay
    {
        float t = (float)(x - x3) / d, y = bot + (sy - bot) * expf(dk * t);
        Line(x - 1 < x3 ? x3 : x - 1, py, x, (int)y);
        py = (int)y;
    }
    for(int x = 0; x < 128; x += 3) Px(x, bot + 1);
}

static void PageLfo(uint32_t now)
{
    int   j     = (popParam == P_L1RATE || popParam == P_L1AMT) ? 0 : 1;
    float rate  = cur[j ? P_L2RATE : P_L1RATE], amt = cur[j ? P_L2AMT : P_L1AMT];
    float cyc   = 1 + rate * 5, h = 2 + amt * 17;
    float phase = eng.LfoPhase(j);
    int   prevY = -1;
    int   wav   = (int)cur[j ? P_L2WAV : P_L1WAV];
    for(int x = 0; x < 128; x++)
    {
        float    u = x / 127.f * cyc + phase;
        uint32_t c = eng.LfoCycle(j) + (uint32_t)u; // S&H : une valeur fixe par cycle, qui défile avec la vague
        float    sh = ((c * 2654435761u) >> 8) * (2.f / 16777216.f) - 1;
        float    w  = Engine::LfoShape(wav, u - (int)u, sh);
        int      y  = 31 - (int)lrintf(w * h);
        if(prevY >= 0) Line(x - 1, prevY, x, y);
        prevY = y;
    }
    Fill(0, 29, 2, 33); // point de lecture, la vague défile
    Txt(0, 12, kLfoName[wav]);
    TxtR(127, 12, "UP/DN");
    char s[24];
    snprintf(s, sizeof(s), "< %s >", kDstName[(int)cur[j ? P_L2DST : P_L1DST]]);
    TxtC(64, 55, s);
    (void)now;
}

static void PageVolume()
{
    Txt(0, 12, kAgeName[(int)cur[P_AGE]]);
    TxtR(127, 12, kOutName[(int)cur[P_OUT]]);
    int w = (int)(cur[P_VOL] * 120);
    for(int x = 0; x < 120; x += 6)
    {
        if(x < w) Fill(4 + x, 20, 7 + x, 50);
        else Px(5 + x, 50);
    }
}

static void DrawPopup(uint32_t now)
{
    // entrée : la page glisse depuis la droite en ~150 ms
    uint32_t el = now - popStart;
    gDx         = el < 150 ? (int)(128 * (1 - el / 150.f) * (1 - el / 150.f)) : 0;
    char v[24];
    FmtValue(popParam, v, sizeof(v));
    if(popParam < P_KNOB_COUNT && potLock[popParam]) // soft takeover : flèche vers la valeur à rejoindre (« 64% > » : tourne à droite)
    {
        char h[28];
        if(potRaw[popParam] < cur[KTarget(popParam)]) snprintf(h, sizeof(h), "%s >", v);
        else snprintf(h, sizeof(h), "< %s", v);
        snprintf(v, sizeof(v), "%s", h);
    }
    Header(popParam == P_NOISE ? kSrcName[Src()] : kParamName[popParam], v);
    switch(popParam)
    {
        case P_WFA: case P_WFB: case P_OCTA: case P_TUNEB: case P_MIX: PageOsc(); break;
        case P_NOISE: PageSource(); break;
        case P_CUT: case P_RES: case P_FENV: case P_HP: PageFilter(); break;
        case P_ATT: case P_DEC: case P_SUS: case P_GLIDE: PageEnv(); break;
        case P_L1RATE: case P_L1AMT: case P_L2RATE: case P_L2AMT: PageLfo(now); break;
        default: PageVolume();
    }
    gDx = 0;
}

// ---------------------------------------------------------------- PONG (easter egg : BACK maintenu sur l'accueil)
// Le bouton CUTOFF déplace la palette (et règle toujours le filtre) ; chaque coup de palette rejoue la dernière note jouée.
static float    pbx, pby, pvx, pvy, pcy = 31; // balle, vitesse (pixels/s), palette de la machine
static int      pScore[2];
static uint8_t  pOn[16], pOnN = 0;     // notes du gate en cours
static uint8_t  pHeld[16], pHeldN = 0; // notes tenues au clavier pendant le jeu
static uint32_t pLast = 0, pServe = 0, pOff = 0;
static bool     backLong = false;
static int      lastNote = 48; // dernière note jouée (MIDI)

static float PadY() { return 11 + (1 - potRaw[P_CUT]) * 40; } // haut de la palette du joueur (cutoff en haut = palette en haut)
static void PongRelease()
{
    for(int i = 0; i < pOnN; i++) Push(EV_OFF, pOn[i]);
    pOnN = 0;
    pOff = 0;
}
// Un coup de palette : les notes tenues au clavier (en accord), sinon la dernière note jouée
static void PongHit(uint32_t now)
{
    PongRelease();
    if(pHeldN) { memcpy(pOn, pHeld, pHeldN); pOnN = pHeldN; }
    else { pOn[0] = (uint8_t)lastNote; pOnN = 1; }
    for(int i = 0; i < pOnN; i++) Push(EV_ON, pOn[i], 110);
    pOff = now + 140;
}
static void PongKey(uint8_t n, bool on)
{
    int j = 0;
    for(int i = 0; i < pHeldN; i++) if(pHeld[i] != n) pHeld[j++] = pHeld[i];
    pHeldN = j;
    if(on && pHeldN < 16) pHeld[pHeldN++] = n;
}
static void PongServe(uint32_t now, int dir)
{
    pbx    = 63;
    pby    = 36;
    pvx    = 70.f * dir;
    pvy    = (float)((now * 7) % 61) - 30;
    pServe = now + 700;
}
static void PongStart(uint32_t now)
{
    Push(EV_PANIC, 0);
    pOnN = pHeldN = 0;
    pOff = 0;
    screen    = SCR_PONG;
    popUntil  = 0;
    pScore[0] = pScore[1] = 0;
    pLast     = now;
    pcy       = 31;
    PongServe(now, -1);
}
static void PongStep(uint32_t now)
{
    float dt = (now - pLast) * .001f;
    pLast    = now;
    if(dt > .05f) dt = .05f;
    if(pOff && now >= pOff) PongRelease(); // fin du gate
    float d = pby - 5 - pcy, mx = 58 * dt; // la machine suit la balle, pas trop vite
    pcy += d > mx ? mx : d < -mx ? -mx : d;
    pcy = pcy < 11 ? 11 : pcy > 51 ? 51 : pcy;
    if(now < pServe) return;
    pbx += pvx * dt;
    pby += pvy * dt;
    if(pby < 11) { pby = 11; pvy = -pvy; }
    if(pby > 62) { pby = 62; pvy = -pvy; }
    float py = PadY();
    if(pvx < 0 && pbx <= 4 && pbx >= 0 && pby + 2 >= py && pby <= py + 12)
    {
        float off = (pby + 1 - (py + 6)) / 7;
        pvx = -pvx * 1.07f; if(pvx > 220) pvx = 220;
        pvy = off * 95;
        pbx = 4;
        PongHit(now);
    }
    if(pvx > 0 && pbx >= 122 && pbx <= 126 && pby + 2 >= pcy && pby <= pcy + 12)
    {
        float off = (pby + 1 - (pcy + 6)) / 7;
        pvx = -pvx * 1.07f; if(pvx < -220) pvx = -220;
        pvy = off * 95;
        pbx = 122;
        PongHit(now);
    }
    if(pbx < -3) { pScore[1]++; PongServe(now, 1); }
    if(pbx > 129) { pScore[0]++; PongServe(now, -1); }
}
static void DrawPong(uint32_t now)
{
    char s[8];
    snprintf(s, sizeof(s), "%d", pScore[0]);
    TxtR(58, 0, s);
    snprintf(s, sizeof(s), "%d", pScore[1]);
    Txt(70, 0, s);
    Line(0, 9, 127, 9);
    for(int y = 11; y < 64; y += 4) Fill(64, y, 64, y + 1);
    int py = (int)PadY(), cy = (int)pcy;
    Fill(1, py, 2, py + 11);
    Fill(125, cy, 126, cy + 11);
    if(now >= pServe || (now / 120) % 2) Fill((int)pbx, (int)pby, (int)pbx + 1, (int)pby + 1); // la balle clignote avant le service
}

static void MenuValue(int item, char *s, size_t n)
{
    const Bank &b = storage.GetSettings();
    switch(item)
    {
        case M_MODE: snprintf(s, n, "%s", kModeName[(int)cur[P_MODE]]); break;
        case M_OSCA: snprintf(s, n, "%s", kOscName[(int)cur[P_OSCA]]); break;
        case M_OSCB: snprintf(s, n, "%s", kOscName[(int)cur[P_OSCB]]); break;
        case M_FILTER: snprintf(s, n, "%s", kFtName[(int)cur[P_FTYPE]]); break;
        case M_L1DST: snprintf(s, n, "%s", kDstName[(int)cur[P_L1DST]]); break;
        case M_L2DST: snprintf(s, n, "%s", kDstName[(int)cur[P_L2DST]]); break;
        case M_L1WAV: snprintf(s, n, "%s", kLfoName[(int)cur[P_L1WAV]]); break;
        case M_L2WAV: snprintf(s, n, "%s", kLfoName[(int)cur[P_L2WAV]]); break;
        case M_MIDICH: if(b.midiCh == 0) snprintf(s, n, "OMNI"); else snprintf(s, n, "%d", b.midiCh); break;
        case M_BEND: snprintf(s, n, "%d ST", b.bendRange); break;
        default: snprintf(s, n, ">");
    }
}

static void Draw(uint32_t now)
{
    char s[32];
    oled.Fill(false);

    if(screen == SCR_SAVE)
    {
        snprintf(s, sizeof(s), "P%02d", saveSlot + 1);
        Header("SAVE TO", s);
        if(saveCur == 0) Line(110, 8, 127, 8);
        Txt(4, 22, saveName, 2);
        if(saveCur > 0 && (now / 250) % 2) // curseur clignotant
        {
            int x = 4 + (saveCur - 1) * 12;
            Fill(x, 38, x + 9, 39);
        }
        Txt(0, 56, "OK SAVE");
        TxtR(127, 56, "BACK EXIT");
        oled.Update();
        return;
    }

    if(screen == SCR_PONG)
    {
        DrawPong(now);
        oled.Update();
        return;
    }

    if(popParam >= 0 && now < popUntil)
    {
        DrawPopup(now);
        oled.Update();
        return;
    }

    if(screen == SCR_MENU)
    {
        Header("MENU", "");
        int first = menuSel > 4 ? menuSel - 4 : 0;
        for(int r = 0; r < 5 && first + r < kMenuCount; r++)
        {
            int  it = first + r, y = 13 + r * 10;
            bool sel = it == menuSel;
            if(sel) Fill(0, y - 2, 127, y + 8);
            Txt(3, y, kMenu[it], 1, !sel);
            MenuValue(it, s, sizeof(s));
            Txt(124 - TxtW(s, 1) + 1, y, s, 1, !sel);
        }
        oled.Update();
        return;
    }

    // ACCUEIL
    snprintf(s, sizeof(s), "P%02d%s", slot + 1, dirty ? "*" : "");
    Header(s, kModeName[(int)cur[P_MODE]]);
    const char *name = storage.GetSettings().slot[slot].name;
    char        trimmed[kNameLen + 1];
    snprintf(trimmed, sizeof(trimmed), "%s", name);
    for(int i = kNameLen - 1; i >= 0 && trimmed[i] == ' '; i--) trimmed[i] = 0;
    TxtC(64, 18, trimmed, 2);
    for(int v = 0; v < Engine::kVoices; v++) // une barre par voix, qui suit l'enveloppe
    {
        int h = (int)(eng.VoiceEnv(v) * 20), x = 2 + v * 8;
        Frame(x, 42, x + 5, 63);
        if(h > 0) Fill(x + 1, 63 - h, x + 4, 62);
    }
    if(now < msgUntil) TxtR(127, 56, msg);
    else
    {
        const Bank &b = storage.GetSettings();
        if(b.midiCh == 0) snprintf(s, sizeof(s), "CH OMNI");
        else snprintf(s, sizeof(s), "CH %d", b.midiCh);
        TxtR(127, 56, s);
    }
    snprintf(s, sizeof(s), "A %s B %s", kOscName[(int)cur[P_OSCA]], kOscName[(int)cur[P_OSCB]]);
    TxtR(127, 45, s);
    oled.Update();
}

// ---------------------------------------------------------------- MIDI
static void HandleMidi(MidiEvent e, uint32_t now)
{
    const Bank &b = storage.GetSettings();
    if(b.midiCh != 0 && e.channel != b.midiCh - 1) return;
    switch(e.type)
    {
        case NoteOn:
        {
            auto n = e.AsNoteOn();
            if(n.velocity) lastNote = n.note;
            if(screen == SCR_PONG) { PongKey(n.note, n.velocity != 0); break; } // en jeu, le clavier choisit les notes
            Push(n.velocity ? EV_ON : EV_OFF, n.note, n.velocity);
            break;
        }
        case NoteOff:
            if(screen == SCR_PONG) PongKey(e.AsNoteOff().note, false);
            else Push(EV_OFF, e.AsNoteOff().note);
            break;
        case PitchBend: eng.bend = e.AsPitchBend().value / 8192.f; break;
        case ProgramChange: LoadSlot(e.AsProgramChange().program % kSlots); break;
        case ControlChange:
        {
            auto c = e.AsControlChange();
            if(c.control_number == 1) eng.modWheel = c.value / 127.f;
            else if(c.control_number == 123) Push(EV_PANIC, 0);
            else if(c.control_number >= 39 && c.control_number <= 52) // CC 39..52 : réglages des menus et des flèches
            {
                static const int  prm[14] = {P_MODE, P_OSCA, P_OSCB, P_L1DST, P_L2DST, P_L1WAV, P_L2WAV, P_FTYPE,
                                             P_DRIVE, P_ECURVE, P_VEL, P_AGE, P_OUT, P_GLMODE};
                static const int  cnt[14] = {3, 2, 2, DST_COUNT, DST_COUNT, LW_COUNT, LW_COUNT, FT_COUNT,
                                             DR_COUNT, EC_COUNT, VL_COUNT, AG_COUNT, OS_COUNT, GM_COUNT};
                int k = c.control_number - 39, v = c.value * cnt[k] / 128; // 0..127 réparti sur les choix
                if(k == 0 && v != (int)cur[P_MODE]) Push(EV_PANIC, 0);
                SetParam(prm[k], (float)v);
                dirty = true;
            }
            else if(c.control_number == 53) // CC 53 : source de la page NOISE/OTHERS
            {
                SetParam(P_SRC, (float)(c.value * SR_COUNT / 128));
                srcSel = 0;
                Relock(P_NOISE);
                dirty = true;
            }
            else if(c.control_number == 54 || c.control_number == 55) // CC 54, 55 : 2e et 3e réglages de la source
            {
                SetParam(SrcIdx(Src(), c.control_number - 53), c.value / 127.f);
                dirty = true;
            }
            else if(c.control_number >= 20 && c.control_number < 20 + P_KNOB_COUNT) // CC 20..38 (CC 25 : AMOUNT de la source)
            {
                int i = c.control_number - 20;
                SetParam(i == P_NOISE ? SrcIdx(Src(), 0) : i, c.value / 127.f);
                Relock(i);
                dirty = true;
            }
            break;
        }
        default: break;
    }
    hw.SetLed(true);
    (void)now;
}

// ---------------------------------------------------------------- potentiomètres
static void PotUpdate(int i, float raw, uint32_t now)
{
    potRaw[i] = raw;
    const int t = KTarget(i);
    if(potLock[i])
    {
        int8_t side = raw < cur[t] ? -1 : 1;
        if(fabsf(raw - cur[t]) < .02f || side != potSide[i]) potLock[i] = false;
        else
        {
            if(fabsf(raw - potLast[i]) > .015f) { potLast[i] = raw; if(screen != SCR_PONG) ShowParam(i, now); }
            return;
        }
    }
    if(fabsf(raw - potLast[i]) > .004f)
    {
        bool moved = fabsf(raw - potLast[i]) > .012f || popParam == i;
        potLast[i] = raw;
        SetParam(t, raw);
        dirty = true;
        if(moved && screen != SCR_PONG) ShowParam(i, now);
    }
}

// ---------------------------------------------------------------- boutons
static bool Hit(int b, uint32_t now) // appui + répétition si maintenu (flèches)
{
    static uint32_t next[B_COUNT];
    if(btn[b].RisingEdge()) { next[b] = now + 400; return true; }
    if(b <= B_RIGHT && btn[b].Pressed() && now >= next[b]) { next[b] = now + 80; return true; }
    return false;
}

static int CharIndex(char c)
{
    for(int i = 0; kChars[i]; i++) if(kChars[i] == c) return i;
    return 0;
}

static void Cycle(int p, int n, int d)
{
    SetParam(p, (float)(((int)cur[p] + n + d) % n));
    dirty = true;
}

static void UiButtons(uint32_t now)
{
    bool up = Hit(B_UP, now), dn = Hit(B_DOWN, now), lf = Hit(B_LEFT, now), rt = Hit(B_RIGHT, now);
    bool ok = Hit(B_OK, now), bk = Hit(B_BACK, now);
    if(bk) backLong = false;
    if(screen == SCR_PONG)
    {
        if(bk) { Push(EV_PANIC, 0); pOnN = pHeldN = 0; pOff = 0; screen = SCR_HOME; popUntil = 0; }
        if(ok) { pScore[0] = pScore[1] = 0; PongServe(now, -1); }
        return;
    }
    // BACK maintenu 1,5 s sur l'accueil : PONG
    if(!backLong && screen == SCR_HOME && now >= popUntil && btn[B_BACK].Pressed() && btn[B_BACK].TimeHeldMs() > 1500)
    {
        backLong = true;
        PongStart(now);
        return;
    }
    if(!(up || dn || lf || rt || ok || bk)) return;

    // Page d'un LFO ouverte : gauche / droite changent sa destination
    bool lfoPage = now < popUntil && popParam >= P_L1RATE && popParam <= P_L2AMT;
    if(lfoPage && (lf || rt || up || dn)) // gauche / droite : destination, haut / bas : courbe
    {
        bool l1 = popParam <= P_L1AMT;
        if(lf || rt) Cycle(l1 ? P_L1DST : P_L2DST, DST_COUNT, rt ? 1 : -1);
        else Cycle(l1 ? P_L1WAV : P_L2WAV, LW_COUNT, up ? 1 : -1);
        popUntil = kStay;
        return;
    }
    bool srcPage = now < popUntil && popParam == P_NOISE;
    if(srcPage && (lf || rt || up || dn)) // NOISE/OTHERS : haut / bas la source, gauche / droite le réglage
    {
        if(up || dn)
        {
            Cycle(P_SRC, SR_COUNT, dn ? 1 : -1);
            srcSel = 0;
        }
        else
        {
            int n  = kSrcParams[Src()];
            srcSel = (srcSel + n + (rt ? 1 : -1)) % n;
        }
        Relock(P_NOISE); // le bouton doit rejoindre la valeur du nouveau réglage avant de la changer
        popUntil = kStay;
        return;
    }
    bool oscPage = now < popUntil && popParam < P_NOISE;
    if(oscPage && (lf || rt || up || dn)) // page OSC : gauche / droite choisissent l'oscillateur, haut / bas HARD <-> SOFT
    {
        if(lf || rt) oscSel = rt ? 1 : 0;
        else Cycle(oscSel ? P_OSCB : P_OSCA, 2, 1);
        popParam = oscSel ? P_WFB : P_WFA;
        popUntil = kStay;
        return;
    }
    // Pages des boutons : chaque flèche a un réglage de caractère (ou rien), jamais un changement de preset
    if(now < popUntil && (up || dn || lf || rt))
    {
        int d = (up || rt) ? 1 : -1, pp = -1, n = 0;
        bool v = up || dn;
        if(popParam >= P_CUT && popParam <= P_HP) { pp = v ? P_FTYPE : P_DRIVE; n = v ? FT_COUNT : DR_COUNT; }
        else if(popParam >= P_ATT && popParam <= P_SUS) { pp = v ? P_ECURVE : P_VEL; n = v ? EC_COUNT : VL_COUNT; }
        else if(popParam == P_GLIDE && v) { pp = P_GLMODE; n = GM_COUNT; }
        else if(popParam == P_VOL) { pp = v ? P_AGE : P_OUT; n = v ? AG_COUNT : OS_COUNT; }
        if(pp >= 0) Cycle(pp, n, d);
        popUntil = kStay;
        return;
    }
    if(bk && now < popUntil) // BACK ferme la page et ramène toujours à l'écran des presets
    {
        if(screen == SCR_MENU) storage.Save();
        popUntil = 0;
        screen   = SCR_HOME;
        return;
    }
    popUntil = 0; // tout autre bouton ferme la page du potentiomètre

    Bank &b = storage.GetSettings();
    switch(screen)
    {
        case SCR_HOME:
            if(lf) LoadSlot(slot - 1);
            if(rt) LoadSlot(slot + 1);
            if(up || dn) // haut / bas : Poly -> Unison -> Mono
            {
                Push(EV_PANIC, 0);
                Cycle(P_MODE, 3, up ? 1 : -1);
                Flash(kModeName[(int)cur[P_MODE]], now);
            }
            if(ok) { screen = SCR_MENU; menuSel = 0; }
            if(bk) { Push(EV_PANIC, 0); Flash("ALL OFF", now); }
            break;

        case SCR_MENU:
        {
            if(up) menuSel = (menuSel + kMenuCount - 1) % kMenuCount;
            if(dn) menuSel = (menuSel + 1) % kMenuCount;
            int d = rt ? 1 : lf ? -1 : 0;
            if(d)
            {
                switch(menuSel)
                {
                    case M_MODE: Push(EV_PANIC, 0); Cycle(P_MODE, 3, d); break;
                    case M_OSCA: Cycle(P_OSCA, 2, d); break;
                    case M_OSCB: Cycle(P_OSCB, 2, d); break;
                    case M_FILTER: Cycle(P_FTYPE, FT_COUNT, d); break;
                    case M_L1DST: Cycle(P_L1DST, DST_COUNT, d); break;
                    case M_L2DST: Cycle(P_L2DST, DST_COUNT, d); break;
                    case M_L1WAV: Cycle(P_L1WAV, LW_COUNT, d); break;
                    case M_L2WAV: Cycle(P_L2WAV, LW_COUNT, d); break;
                    case M_MIDICH: b.midiCh = (uint8_t)((b.midiCh + 17 + d) % 17); break;
                    case M_BEND:
                    {
                        int r = b.bendRange + d;
                        b.bendRange   = (uint8_t)(r < 1 ? 1 : r > 12 ? 12 : r);
                        eng.bendRange = b.bendRange;
                        break;
                    }
                }
            }
            if((ok || rt) && menuSel == M_SAVE)
            {
                screen   = SCR_SAVE;
                saveSlot = slot;
                saveCur  = 1;
                memcpy(saveName, b.slot[slot].name, kNameLen + 1);
            }
            if((ok || rt) && menuSel == M_REVERT) { LoadSlot(slot); Flash("REVERTED", now); screen = SCR_HOME; }
            if(ok && menuSel == M_UPDATE) // mise à jour par USB sans ouvrir le boîtier (bouton BOOT de la Seed)
            {
                oled.Fill(false);
                TxtC(64, 16, "USB UPDATE", 1);
                TxtC(64, 32, "MAKE PROGRAM-DFU", 1); // même commande, le bootloader de la Daisy attend
                oled.Update();
                System::Delay(300);
                System::ResetToBootloader(System::BootloaderMode::DAISY_INFINITE_TIMEOUT); // reste en attente jusqu'au flash
            }
            if(bk)
            {
                storage.Save(); // canal MIDI et bend mémorisés en sortant du menu
                screen = SCR_HOME;
            }
            break;
        }

        case SCR_SAVE:
        {
            if(lf) saveCur = saveCur > 0 ? saveCur - 1 : 0;
            if(rt) saveCur = saveCur < kNameLen ? saveCur + 1 : kNameLen;
            int d = up ? 1 : dn ? -1 : 0;
            if(d)
            {
                if(saveCur == 0) saveSlot = (saveSlot + kSlots + d) % kSlots;
                else
                {
                    int n  = (int)strlen(kChars);
                    int ci = (CharIndex(saveName[saveCur - 1]) + n + d) % n;
                    saveName[saveCur - 1] = kChars[ci];
                }
            }
            if(ok)
            {
                Preset &p = b.slot[saveSlot];
                memcpy(p.name, saveName, kNameLen + 1);
                memcpy(p.v, cur, sizeof(p.v));
                b.lastSlot = (uint8_t)saveSlot;
                storage.Save();
                slot   = saveSlot;
                dirty  = false;
                screen = SCR_HOME;
                Flash("SAVED", now);
            }
            if(bk) screen = SCR_HOME; // BACK ramène toujours à l'écran des presets
            break;
        }
    }
}

// ---------------------------------------------------------------- main
int main(void)
{
    hw.Init(true); // CPU à 480 MHz
    hw.SetAudioBlockSize(48);
    hw.SetAudioSampleRate(SaiHandle::Config::SampleRate::SAI_48KHZ);

    // ADC : 0 = SIG du mux, 1..3 = potentiomètres directs
    AdcChannelConfig adc[4];
    adc[0].InitSingle(A0);
    adc[1].InitSingle(A1);
    adc[2].InitSingle(A2);
    adc[3].InitSingle(A3);
    hw.adc.Init(adc, 4);
    hw.adc.Start();

    for(int i = 0; i < 4; i++) muxSel[i].Init(kMuxSel[i], GPIO::Mode::OUTPUT);
    for(int i = 0; i < B_COUNT; i++) btn[i].Init(kBtnPins[i], 0.f);

    OledDisplay<SSD130xI2c128x64Driver>::Config oc;
    oc.driver_config.transport_config.i2c_config.pin_config.scl = D11;
    oc.driver_config.transport_config.i2c_config.pin_config.sda = D12;
    oled.Init(oc);

    MidiUartHandler::Config mc; // USART1 : RX D14, TX D13
    midi.Init(mc);
    midi.StartReceive();
    MidiUsbHandler::Config uc;
    uc.transport_config.periph = MidiUsbTransport::Config::INTERNAL;
    usbMidi.Init(uc);
    usbMidi.StartReceive();

    storage.Init(FactoryBank(), kStorageOffset);
    if(storage.GetSettings().magic != kMagic) storage.RestoreDefaults();

    eng.Init(hw.AudioSampleRate());
    eng.bendRange = storage.GetSettings().bendRange;

    // Lecture initiale de tous les potentiomètres avant de charger le preset
    for(int ch = 0; ch < 16; ch++)
    {
        for(int b = 0; b < 4; b++) muxSel[b].Write((ch >> b) & 1);
        System::Delay(2);
        potRaw[kMuxMap[ch]] = potLast[kMuxMap[ch]] = hw.adc.GetFloat(0);
    }
    for(int d = 0; d < 3; d++) potRaw[kDirectMap[d]] = potLast[kDirectMap[d]] = hw.adc.GetFloat(1 + d);
    LoadSlot(storage.GetSettings().lastSlot);

    hw.StartAudio(AudioCallback);

    int      muxCh = 0;
    uint32_t lastTick = 0, lastDraw = 0, ledOff = 0;
    float    smooth[P_KNOB_COUNT];
    for(int i = 0; i < P_KNOB_COUNT; i++) smooth[i] = potRaw[i];

    for(;;)
    {
        uint32_t now = System::GetNow();

        midi.Listen();
        while(midi.HasEvents()) { HandleMidi(midi.PopEvent(), now); ledOff = now + 30; }
        usbMidi.Listen();
        while(usbMidi.HasEvents()) { HandleMidi(usbMidi.PopEvent(), now); ledOff = now + 30; }
        if(now > ledOff) hw.SetLed(false);

        if(now != lastTick) // 1 kHz : un canal du mux + boutons
        {
            lastTick = now;
            // le canal sélectionné à la ms précédente a eu le temps de se stabiliser
            int   pi = kMuxMap[muxCh];
            smooth[pi] += .5f * (hw.adc.GetFloat(0) - smooth[pi]);
            PotUpdate(pi, smooth[pi], now);
            muxCh = (muxCh + 1) & 15;
            for(int b = 0; b < 4; b++) muxSel[b].Write((muxCh >> b) & 1);

            for(int d = 0; d < 3; d++)
            {
                int i = kDirectMap[d];
                smooth[i] += .1f * (hw.adc.GetFloat(1 + d) - smooth[i]);
                PotUpdate(i, smooth[i], now);
            }

            for(auto &b : btn) b.Debounce();
            UiButtons(now);
        }

        if(srcSel != 0 && !(popParam == P_NOISE && now < popUntil)) // page NOISE/OTHERS fermée : le bouton revient à AMOUNT
        {
            srcSel = 0;
            Relock(P_NOISE);
        }

        if(screen == SCR_PONG) PongStep(now);

        if(now - lastDraw >= 33) // ~30 images/s
        {
            lastDraw = now;
            Draw(now);
        }
    }
}
