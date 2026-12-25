// GrainMaster : firmware de l'instrument.
// Sans la carte, la Daisy joue seule une demonstration : voir LISEZMOI.md
#include "daisy_seed.h"
#include "ui.h"
#include "hands.h"
#include "store.h"
#include "files.h"
using namespace daisy;
using namespace daisy::seed;
using namespace gu;

// ---------------------------------------------------------------- a verifier au premier allumage
constexpr int     kEncDir = 1, kPerDetent = 2; // -1 si les encodeurs tournent a l'envers ; 4 si un cran avance de deux
constexpr bool    kVolReverse = true;          // la broche 1 du potentiometre est au 3,3 V
constexpr uint8_t kTouchOn = 10, kTouchOff = 5; // plus petit = plus sensible

static DaisySeed hw; static Engine eng; static Ui ui; static Encoders enc; static Factory factory; static CpuLoadMeter cpu; static PersistentStorage<Bank> storage(hw.qspi);
alignas(32) static Fr DSY_SDRAM_BSS bankA[kMax]; alignas(32) static Fr DSY_SDRAM_BSS bankB[kMax]; static float DSY_SDRAM_BSS echo[kEcho][2];
static bool board = false, chip[3] = {};

// ---------------------------------------------------------------- memoire permanente : reglages au debut de la puce, boucle ensuite
struct Qspi
{
    void Erase(uint32_t a, uint32_t n) { hw.qspi.Erase(a, a + n); }
    void Write(uint32_t a, const uint8_t *p, uint32_t n) { hw.qspi.Write(a, n, (uint8_t *)p); }
    const uint8_t *At(uint32_t a, uint32_t n) { uint8_t *p = (uint8_t *)hw.qspi.GetData(a); dsy_dma_invalidate_cache_for_buffer(p, n); return p; }
};
static Qspi flash; static Store<Qspi> store(flash);

// ---------------------------------------------------------------- carte microSD
static FileName DSY_SDRAM_BSS names[kFiles]; static FileWork work; static Files files(names, work); static SdmmcHandler sd;

// ---------------------------------------------------------------- encodeurs : 4 registres 74HC165 en 3 fils
static GPIO srClk, srLatch, srData, powerSw;
static inline void Nop() { for(int i = 0; i < 24; i++) __NOP(); }
static uint32_t ReadShift() { srLatch.Write(false); Nop(); Nop(); srLatch.Write(true); Nop(); uint32_t v = 0; for(int i = 0; i < 32; i++) { Nop(); if(srData.Read()) v |= 1u << i; srClk.Write(true); Nop(); srClk.Write(false); } return Unshift(v); }

// ---------------------------------------------------------------- audio
static Params next; static volatile bool fresh = false; static volatile Cmd cmdQ[8]; static volatile uint32_t cW = 0, cR = 0;
static void Send(Cmd c) { if(cW - cR >= 8) return; cmdQ[cW & 7] = c; __DMB(); cW = cW + 1; }
static void Callback(AudioHandle::InputBuffer in, AudioHandle::OutputBuffer out, size_t n)
{
    static int calm = 0; const uint32_t t0 = DWT->CYCCNT; cpu.OnBlockStart();
    if(board) { const uint32_t v = ReadShift(); if(BoardOk(v)) enc.Scan(v); }
    if(fresh) { eng.p = next; fresh = false; }
    if(cR != cW && !eng.Busy()) { eng.Command(cmdQ[cR & 7]); cR = cR + 1; }
    // Sans la carte, les entrees de la Daisy sont en l'air : on ne les ecoute pas
    eng.Process(board ? in[0] : nullptr, board ? in[1] : nullptr, out[0], out[1], (int)n); cpu.OnBlockEnd();
    // Filet : si le processeur est presque plein, moins de grains a la fois ; ils reviennent quand ca se calme
    const uint32_t c = DWT->CYCCNT - t0, full = 480000u * n / 48;
    if(c > full / 100 * 85) { if(eng.maxVoices > 6) eng.maxVoices--; calm = 0; } else if(c < full / 100 * 70 && eng.maxVoices < kVoices && ++calm > 200) { calm = 0; eng.maxVoices++; }
}
static void Push() { if(!fresh) { ui.Fill(next); __DMB(); fresh = true; ui.dirty = false; } }

// ---------------------------------------------------------------- ecran SSD1309
static SpiHandle spi; static GPIO dc, rst; static bool oledOn = false;
static void Cmd8(uint8_t c) { dc.Write(false); spi.BlockingTransmit(&c, 1); }
static void OledInit()
{
    SpiHandle::Config c; c.periph = SpiHandle::Config::Peripheral::SPI_1; c.mode = SpiHandle::Config::Mode::MASTER; c.direction = SpiHandle::Config::Direction::TWO_LINES_TX_ONLY;
    c.datasize = 8; c.clock_polarity = SpiHandle::Config::ClockPolarity::LOW; c.clock_phase = SpiHandle::Config::ClockPhase::ONE_EDGE; c.nss = SpiHandle::Config::NSS::HARD_OUTPUT; c.baud_prescaler = SpiHandle::Config::BaudPrescaler::PS_16;
    c.pin_config.sclk = D8; c.pin_config.mosi = D10; c.pin_config.miso = Pin(); c.pin_config.nss = D7; spi.Init(c); dc.Init(D9, GPIO::Mode::OUTPUT); rst.Init(D16, GPIO::Mode::OUTPUT);
    rst.Write(true); System::Delay(2); rst.Write(false); System::Delay(10); rst.Write(true); System::Delay(10);
    for(uint8_t x : {0xAE, 0xD5, 0x80, 0xA8, 0x3F, 0xD3, 0x00, 0x40, 0xA1, 0xC8, 0xDA, 0x12, 0x81, 0x80, 0xD9, 0x22, 0xDB, 0x34, 0x20, 0x02, 0xA4, 0xA6}) Cmd8(x);
}
static void OledShow()
{
    const float f = ui.Lit() / 8192.f; Cmd8(0x81); Cmd8((uint8_t)(f < .25f ? 0xB0 : 0xB0 * .25f / f)); // beaucoup de pixels allumes = moins de lumiere, pour garder le courant bas
    for(int p = 0; p < 8; p++) { Cmd8(0xB0 | p); Cmd8(0x00); Cmd8(0x10); dc.Write(true); spi.BlockingTransmit(ui.fb + p * 128, 128); } if(!oledOn) { Cmd8(0xAF); oledOn = true; }
}

// ---------------------------------------------------------------- tactile : 0x5A anneau, 0x5B touches rondes, 0x5C blocs
static I2CHandle i2c;
static bool Wr(int k, uint8_t reg, uint8_t v) { uint8_t d[2] = {reg, v}; return i2c.TransmitBlocking(0x5A + k, d, 2, 5) == I2CHandle::Result::OK; }
static bool Rd(int k, uint8_t reg, uint8_t *d, int n) { return i2c.ReadDataAtAddress(0x5A + k, reg, 1, d, n, 5) == I2CHandle::Result::OK; }
static bool TouchInit(int k)
{
    if(!Wr(k, 0x80, 0x63)) return false; System::Delay(1); uint8_t id = 0; if(!Rd(k, 0x5D, &id, 1) || id != 0x24) return false;
    Wr(k, 0x5E, 0); for(int i = 0; i < 12; i++) { Wr(k, 0x41 + 2 * i, kTouchOn); Wr(k, 0x42 + 2 * i, kTouchOff); }
    static const uint8_t f[][2] = {{0x2B, 1}, {0x2C, 1}, {0x2D, 14}, {0x2E, 0}, {0x2F, 1}, {0x30, 5}, {0x31, 1}, {0x32, 0}, {0x33, 0}, {0x34, 0}, {0x35, 0}, {0x5B, 0x11}, {0x5C, 0x10}, {0x5D, 0x20}, {0x7B, 0x0B}, {0x7D, 201}, {0x7E, 131}, {0x7F, 181}};
    for(auto &r : f) Wr(k, r[0], r[1]); return Wr(k, 0x5E, 0x8C);
}
static RingReader ring;
static void TouchRead(uint32_t now)
{
    static uint16_t last[3] = {}; uint8_t d[42];
    if(chip[0])
    {
        if(!Rd(0, 0, d, 42)) { chip[0] = false; ui.Ring(0, 0, 0, now); }
        else { int delta[12]; for(int i = 0; i < 12; i++) delta[i] = d[0x1E + i] * 4 - (d[4 + 2 * i] | d[5 + 2 * i] << 8); ring.Read(d[0] | d[1] << 8, delta); ui.Ring(ring.n, ring.pos[0], ring.pos[1], now); }
    }
    for(int k = 1; k < 3; k++)
    {
        uint16_t v = 0; if(chip[k]) { if(Rd(k, 0, d, 2)) v = (d[0] | d[1] << 8) & (k == 1 ? 0xFF : 0x7F); else chip[k] = false; }
        const uint16_t x = v ^ last[k]; last[k] = v; for(int i = 0; i < 8; i++) if(x >> i & 1) { const int key = (k == 1 ? 0 : K_TAPE) + i; if(v >> i & 1) ui.Down(key, now, eng.st); else ui.Up(key, now); }
    }
}

// ---------------------------------------------------------------- commandes par USB, et demonstration de la Daisy seule
static volatile uint8_t rx[64]; static volatile uint32_t rxW = 0; static uint32_t rxR = 0; static bool demo = false;
static void UsbRx(uint8_t *b, uint32_t *n) { for(uint32_t i = 0; i < *n; i++) { rx[rxW & 63] = b[i]; rxW = rxW + 1; } }
static void Tap(int k, uint32_t now) { ui.Down(k, now, eng.st); ui.Up(k, now); }
static void KeyIn(char c, uint32_t now)
{
    static const char keys[] = "rpftsmnu1234567"; if(c != '?' && c != 'o') demo = false;
    for(int i = 0; i < KEYS; i++) if(c == keys[i]) { Tap(i, now); return; }
    if(c >= 'a' && c <= 'd') { ui.Morph((c - 'a') * .25f); ui.Say("MORPH", now); } else if(c == '[' || c == ']') ui.LoadTex(ui.tex + (c == ']' ? 1 : -1), now); else if(c == 'l') ui.LoadSon(ui.son + 1, now);
    else if(c == '+' || c == '-') { if(!board) ui.Volume(Cl(ui.vol + (c == '+' ? .05f : -.05f)), now, true); } else if(c == 'o') demo = true;
    else if(c == '?')
    {
        static char t[200]; const int n = snprintf(t, sizeof t, "GRAINMASTER 0.3  carte:%d tactile:%d%d%d  texture:%s  etat:%d  boucle:%d ms  cpu moyen:%d%% max:%d%%  grains max:%d  reparations:%d\r\n", board, chip[0], chip[1], chip[2], kTex[ui.tex].name, eng.st, eng.len / 48, (int)(cpu.GetAvgCpuLoad() * 100), (int)(cpu.GetMaxCpuLoad() * 100), eng.maxVoices, (int)eng.heals);
        hw.usb_handle.TransmitInternal((uint8_t *)t, n);
    }
}
static void Demo(uint32_t now) // une texture toutes les 14 s, un geste au milieu, un autre son toutes les trois textures
{
    static uint32_t t0 = 0; static int n = 0, step = 0; const uint32_t t = now - t0;
    if(!t0 || t > 14000) { t0 = now ? now : 1; step = 0; ui.stut = ui.scat = ui.freeze = false; if(n % 3 == 0) ui.LoadSon(n / 3, now); ui.LoadTex(n * 5 + 1, now); n++; }
    else if(step == 0 && t > 7000) { step = 1; Tap(n % 3 == 0 ? K_FREEZE : n % 3 == 1 ? K_STUTTER : K_SCATTER, now); }
    else if(step == 1 && t > 9000) { step = 2; ui.stut = ui.scat = ui.freeze = false; ui.dirty = true; }
}
static void FileMsg(Files::Msg m, uint32_t now) { static const char *const T[] = {"", "PAS DE CARTE", "CARTE PLEINE", "FICHIER REFUSE", "SAUVEGARDE ARRETEE", "", "", "ERREUR DE CARTE", "EFFACE"}; if(m != Files::NONE) ui.Say(m == Files::SAVED || m == Files::LOADED ? files.Name() : T[m], now); }

int main()
{
    hw.Init(true); OledInit(); ui.Splash("GRAIN", "MASTER"); OledShow(); // 480 MHz
    srClk.Init(D0, GPIO::Mode::OUTPUT); srLatch.Init(D14, GPIO::Mode::OUTPUT); srData.Init(D13, GPIO::Mode::INPUT, GPIO::Pull::PULLUP); srClk.Write(false); srLatch.Write(true);
    powerSw.Init(D27, GPIO::Mode::INPUT, GPIO::Pull::PULLUP); System::Delay(5); board = true; for(int k = 0; k < 8; k++) if(!BoardOk(ReadShift())) board = false;
    const uint32_t first = ReadShift(); enc.dir = kEncDir; enc.perDetent = kPerDetent; enc.Start(first);
    // MENU tenu a l'allumage : mode programmation, sans ouvrir le boitier
    if(board && !(first >> 26 & 1)) { System::Delay(800); if(!(ReadShift() >> 26 & 1)) System::ResetToBootloader(System::BootloaderMode::STM); }
    ui.Init(daisy::Random::GetValue()); eng.Init(bankA, bankB, echo, daisy::Random::GetValue()); eng.SetBlock(48);
    static Bank def; ui.Store(def); storage.Init(def); if(board) ui.Recall(storage.GetSettings());
    if(board) // la boucle d'avant, arretee : PLAY la fait partir
    {
        const Head h = store.Look(); bool ok = true;
        if(h.kind == 1) { ok = store.Read(h, bankA); if(ok) { eng.Prepare(h.len); eng.Command(C_RESTORED); } } else if(h.kind == 2) { factory.Make(h.son, (float *)bankB, bankA, 7); eng.Prepare(kFactory, h.son); eng.Command(C_LOADED); }
        if(h.kind) { ui.play = !ok; ui.Say(ok ? "BOUCLE PRETE" : "BOUCLE ABIMEE", System::GetNow()); }
    }
    { SdmmcHandler::Config c; c.Defaults(); c.speed = SdmmcHandler::Speed::STANDARD; sd.Init(c); } ui.fileName = [](int i) { return (const char *)names[i].show; };
    float pot = .5f; if(board) { AdcChannelConfig a; a.InitSingle(D15); hw.adc.Init(&a, 1); hw.adc.Start(); System::Delay(5); pot = hw.adc.GetFloat(0); if(kVolReverse) pot = 1 - pot; }
    ui.Volume(pot, 0, false); bool sleep = !powerSw.Read(); ui.on = !sleep; demo = !board;
    I2CHandle::Config ic; ic.periph = I2CHandle::Config::Peripheral::I2C_1; ic.speed = I2CHandle::Config::Speed::I2C_400KHZ; ic.mode = I2CHandle::Config::Mode::I2C_MASTER; ic.pin_config.scl = D11; ic.pin_config.sda = D12; i2c.Init(ic);
    if(board) for(int k = 0; k < 3; k++) chip[k] = TouchInit(k);
    hw.usb_handle.Init(UsbHandle::FS_INTERNAL); hw.usb_handle.SetReceiveCallback(UsbRx, UsbHandle::FS_INTERNAL);
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk; DWT->LAR = 0xC5ACCE55; DWT->CYCCNT = 0; DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    ui.Fill(next); eng.p = next; hw.SetAudioSampleRate(SaiHandle::Config::SampleRate::SAI_48KHZ); hw.SetAudioBlockSize(48); cpu.Init(hw.AudioSampleRate(), hw.AudioBlockSize()); hw.StartAudio(Callback);

    Accel accel; int last[9]; for(int i = 0; i < 9; i++) last[i] = enc.pos[i]; uint32_t swL = 0, menuT = 0, frameT = 0, tickT = 0, padT = 0, tryT = 0, offT = 0, saveT = 0; bool menuLong = false, loading = false; uint32_t seenRev = eng.rev, savedRev = eng.rev, curRev = 0, revT = 0, sleepT = 0, byeT = 0; bool bye = false; float shown = pot; int loadN = 0; static Bank fileBank; bool hasBank = false; uint32_t fileRev = 0, pctT = 0;
    for(;;)
    {
        const uint32_t now = System::GetNow();
        while(rxR != rxW) { if(rxW - rxR > 64) rxR = rxW - 64; const char c = (char)rx[rxR++ & 63]; KeyIn(c, now); }
        if(now != tickT)
        {
            tickT = now;
            if(powerSw.Read() != sleep) offT = now; // d'accord avec la switch
            else if(now - offT > 30) { sleep = !sleep; offT = now; ui.on = !sleep; ui.dirty = true; sleepT = now; bye = false; if(sleep) { if(eng.st == 1 || eng.st == 3) Send(C_REC); } else { for(int i = 0; i < 9; i++) last[i] = enc.pos[i]; } }
            if(board && !sleep)
            {
                for(int i = 0; i < 9; i++) { const int p = enc.pos[i], d = p - last[i]; if(!d) continue; last[i] = p; if(i < 8) ui.Turn(i, accel.Step(i, d, now), now); else ui.MenuTurn(d, now); }
                const uint32_t sw = enc.sw, dn = sw & ~swL, up = swL & ~sw; swL = sw; for(int i = 0; i < 8; i++) if(dn >> i & 1) ui.Press(i, now);
                if(dn >> 8 & 1) { menuT = now; menuLong = false; } if((sw >> 8 & 1) && !menuLong && now - menuT > 550) { menuLong = true; ui.MenuBack(); } if((up >> 8 & 1) && !menuLong) ui.MenuPress(now);
                float r = hw.adc.GetFloat(0); if(kVolReverse) r = 1 - r; pot += (r - pot) * .05f; const float v = pot < .012f ? 0 : pot > .988f ? 1 : pot; const bool mv = fabsf(v - shown) > .012f; if(mv) shown = v; if(mv || fabsf(v - ui.vol) > .002f) ui.Volume(v, now, mv);
                if(now - padT >= 8) { padT = now; TouchRead(now); }
                if(now - tryT > 1000) { tryT = now; for(int k = 0; k < 3; k++) if(!chip[k]) { chip[k] = TouchInit(k); if(!chip[k]) ui.Say("TACTILE ?", now); } }
            }
            if(demo && !sleep) Demo(now);
            ui.Tick(now); if(!files.Loading()) for(int i = 0; i < ui.cmds; i++) Send(ui.wantCmd[i]); ui.cmds = 0; if(ui.dirty) Push();
            // Son d'usine : le moteur vide sa memoire en fondu, on la remplit, il repart
            if(ui.wantLoad >= 0 && !loading && !files.Active()) { loadN = ui.wantLoad; ui.wantLoad = -1; loading = true; Send(C_EMPTY); }
            if(loading && eng.empty) { factory.Make(loadN, (float *)bankB, bankA, eng.Random()); eng.Prepare(kFactory, loadN); Send(C_LOADED); loading = false; }
            // Reglages gardes en memoire : 5 s apres le dernier geste, jamais avec un doigt dessus
            if(ui.changed) { saveT = ui.changed; } if(board && saveT && now - saveT > 5000 && ui.Idle() && !store.Active()) { ui.changed = 0; saveT = 0; ui.Store(storage.GetSettings()); storage.Save(); }
            hw.SetLed(!sleep && (eng.lvl > .2f || now % 1000 < 40));
        }
        // Carte microSD : un morceau de fichier a chaque tour, le son et l'ecran continuent
        if(ui.wantFile >= 0 && !files.Active() && !loading)
        {
            const int w = ui.wantFile; ui.wantFile = -1; Files::Msg m = Files::NONE;
            if(w == 0) files.Scan();
            else if(w == 1) { if(eng.st != 2) ui.Say(eng.st ? "FERME LA BOUCLE" : "RIEN A SAUVER", now); else { ui.Store(fileBank); fileRev = eng.rev; m = files.Save(eng.len, fileBank); } }
            else if(ui.act == 2) m = files.Delete(w - 2);
            else { m = files.Open(w - 2, fileBank, hasBank); if(m == Files::NONE) Send(C_EMPTY); }
            FileMsg(m, now);
        }
        if(files.Active())
        {
            Files::Msg m = Files::NONE;
            if(files.Loading()) { if(eng.empty) m = files.LoadStep(bankA); } else m = eng.rev != fileRev ? files.Drop(Files::STOPPED) : files.SaveStep([](int i) { return eng.Frame(i); });
            if(m == Files::LOADED)
            {
                const bool all = hasBank && !ui.act && ui.Recall(fileBank); if(!all) { ui.s.v[START] = 0; ui.s.v[LEN] = 1; } ui.play = true; ui.freeze = false; ui.dirty = true; ui.changed = now;
                eng.Prepare(files.Frames()); Send(hasBank ? C_RESTORED : C_LOADED);
            }
            if(m != Files::NONE) FileMsg(m, now); else if(now - pctT > 150) { pctT = now; char t[20]; snprintf(t, sizeof t, "%s %d%%", files.Loading() ? "CHARGE" : "SAUVE", files.Percent()); ui.Say(t, now); }
        }
        ui.card = files.card; ui.files = files.count;
        // La boucle se sauve toute seule : 8 s apres le dernier changement, ou tout de suite en veille. Un doigt sur la machine met la sauvegarde en pause
        if(board)
        {
            if(eng.rev != seenRev) { seenRev = eng.rev; revT = now; }
            const bool quiet = ui.Idle() && (!ui.changed || now - ui.changed > 700), still = eng.st == 0 || eng.st == 2;
            if(!store.Active() && !loading && !files.Active() && still && eng.rev != savedRev && (sleep ? now - sleepT > 400 : now - revT > 8000 && quiet)) { curRev = eng.rev; store.Begin(eng.st == 0 ? 0 : eng.source >= 0 ? 2 : 1, eng.len, eng.source >= 0 ? eng.source : 0); }
            if(store.Active())
            {
                if(eng.rev != curRev) store.Abort();
                else if((sleep || quiet) && store.Step([](int i) { return eng.Frame(i); }, sleep))
                {
                    if(store.Good()) { savedRev = curRev; if(!sleep && eng.st) ui.Say("BOUCLE SAUVEE", now); } else { revT = now + 30000; savedRev = sleep ? curRev : savedRev; ui.Say("SAUVEGARDE ?", now); }
                }
            }
        }
        if(sleep)
        {
            // En veille : l'ecran reste allume tant que la boucle n'est pas a l'abri
            const bool busy = board && (files.Active() || store.Active() || eng.rev != savedRev) && now - sleepT < 90000;
            if(busy) { if(now - frameT >= 200) { frameT = now; char t[12]; snprintf(t, sizeof t, "%d%%", store.Percent()); ui.Splash("SAUVE", t); OledShow(); } }
            else if(!bye) { bye = true; byeT = now; if(board) { ui.Splash("A", "BIENTOT"); OledShow(); } }
            else if(oledOn && now - byeT > 1500) { Cmd8(0xAE); oledOn = false; }
        }
        else if(now - frameT >= 33) { frameT = now; ui.Draw(now, eng); OledShow(); }
    }
}
