// CHAOS SEED V1 : firmware pour Daisy Seed (carte principale rev C a F).
// Sans la carte, la Seed joue seule une demonstration : voir README.
#include "daisy_seed.h"
#include "dev/mpr121.h"
#include "ui.h"
#include "power.h"

using namespace daisy;
using namespace daisy::seed;
using namespace chaos;

// ---------------------------------------------------------------- a verifier au premier allumage
constexpr int  kEncDir     = 1;    // -1 si les encodeurs tournent a l'envers
constexpr bool kVolReverse = true; // la broche 1 du potentiometre est au 3,3 V
constexpr int  kPerDetent  = 2;    // transitions par cran (EC11E18 : 18 impulsions, 36 crans)
constexpr uint8_t kTouchOn = 10, kTouchOff = 5; // seuils tactiles, plus petit = plus sensible

static DaisySeed hw;
static Engine    eng;
static Ui        ui;
static CpuLoadMeter cpu;
static PersistentStorage<Bank> storage(hw.qspi);
static float DSY_SDRAM_BSS dlL[kDelay], DSY_SDRAM_BSS dlR[kDelay], DSY_SDRAM_BSS grain[kGrain];

static GPIO srClk, srLoad, srData, unmute, touchIrq, dc, rst, sleepSw;
static bool board = false;

// ---------------------------------------------------------------- registres : 9 encodeurs en 3 fils
static inline void Nop() { for(int i = 0; i < 24; i++) __NOP(); } // environ 50 ns
static uint32_t ReadShift()
{
    srLoad.Write(false); Nop(); Nop(); srLoad.Write(true); Nop();
    uint32_t v = 0;
    for(int i = 31; i >= 0; i--) { Nop(); if(srData.Read()) v |= 1u << i; srClk.Write(true); Nop(); srClk.Write(false); }
    return v;
}
// bits 27 a 31 cables a 1 0 1 1 0 : prouve que la carte est la et que la chaine est complete
static bool SignatureOk(uint32_t v) { return (v >> 27) == 0b01101; }

// Ecrit par l'interruption audio, lu par la boucle principale
static volatile int      encPos[9];
static volatile uint32_t encSw = 0;
static uint8_t           encSt[9];
static void ScanEncoders()
{
    static const int8_t q[16] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};
    static uint32_t hist[3] = {0, 0, 0}; static int acc[9]; static int h = 0;
    const uint32_t v = ReadShift(); if(!SignatureOk(v)) return; // lecture douteuse : on l'ignore
    uint32_t sw = 0;
    for(int i = 0; i < 9; i++)
    {
        const uint8_t ab = v >> (i * 3) & 3; encSt[i] = (encSt[i] << 2 | ab) & 15; acc[i] += q[encSt[i]] * kEncDir;
        if(acc[i] >= kPerDetent) { acc[i] -= kPerDetent; encPos[i] = encPos[i] + 1; }
        if(acc[i] <= -kPerDetent) { acc[i] += kPerDetent; encPos[i] = encPos[i] - 1; }
        if(!(v >> (i * 3 + 2) & 1)) sw |= 1 << i;
    }
    // anti-rebond : trois lectures identiques, 3 ms
    hist[h] = sw; h = (h + 1) % 3; const uint32_t a = hist[0] & hist[1] & hist[2], o = hist[0] | hist[1] | hist[2];
    encSw = (encSw | a) & o;
}

// ---------------------------------------------------------------- audio
static Power         pw;
static volatile bool asleep = false; // veille : le moteur s'arrete, les sorties restent a zero
static Params        next;
static volatile bool fresh = false;
static void Audio(AudioHandle::InputBuffer in, AudioHandle::OutputBuffer out, size_t n)
{
    cpu.OnBlockStart();
    if(board) ScanEncoders();
    if(fresh) { eng.p = next; fresh = false; }
    if(asleep) { for(size_t i = 0; i < n; i++) out[0][i] = out[1][i] = 0; cpu.OnBlockEnd(); return; }
    // Sans la carte, les entrees de la Seed sont en l'air : on ne les ecoute pas
    eng.Process(board ? in[0] : nullptr, board ? in[1] : nullptr, out[0], out[1], (int)n);
    cpu.OnBlockEnd();
}
static void Send() { if(!fresh) { next = ui.p; if(!pw.on) next.on = false; __DMB(); fresh = true; } }

// ---------------------------------------------------------------- ecran SSD1309
static SpiHandle spi;
static void OledCmd(uint8_t c) { dc.Write(false); spi.BlockingTransmit(&c, 1); }
static void OledInit()
{
    SpiHandle::Config c;
    c.periph = SpiHandle::Config::Peripheral::SPI_1; c.mode = SpiHandle::Config::Mode::MASTER; c.direction = SpiHandle::Config::Direction::TWO_LINES_TX_ONLY;
    c.datasize = 8; c.clock_polarity = SpiHandle::Config::ClockPolarity::LOW; c.clock_phase = SpiHandle::Config::ClockPhase::ONE_EDGE;
    c.nss = SpiHandle::Config::NSS::HARD_OUTPUT; c.baud_prescaler = SpiHandle::Config::BaudPrescaler::PS_16;
    c.pin_config.sclk = D8; c.pin_config.mosi = D10; c.pin_config.miso = Pin(); c.pin_config.nss = D7;
    spi.Init(c); dc.Init(D9, GPIO::Mode::OUTPUT); rst.Init(D30, GPIO::Mode::OUTPUT);
    rst.Write(true); System::Delay(2); rst.Write(false); System::Delay(10); rst.Write(true); System::Delay(10);
    for(uint8_t x : {0xAE, 0xD5, 0x80, 0xA8, 0x3F, 0xD3, 0x00, 0x40, 0xA1, 0xC8, 0xDA, 0x12, 0x81, 0x60, 0xD9, 0x22, 0xDB, 0x34, 0x20, 0x02, 0xA4, 0xA6}) OledCmd(x);
}
static bool oledOn = false;
static void OledShow()
{
    uint8_t row[128];
    // Courant : plus il y a de pixels allumes, plus on baisse la luminosite (196 mA tout allume a fond, selon Waveshare)
    const float f = ui.lit / 8192.f; const int con = f < .25f ? 0xB0 : (int)(0xB0 * .25f / f);
    OledCmd(0x81); OledCmd((uint8_t)con);
    for(int pg = 0; pg < 8; pg++)
    {
        for(int x = 0; x < 128; x++) { uint8_t b = 0; for(int k = 0; k < 8; k++) b |= ui.fb[(pg * 8 + k) * 128 + x] << k; row[x] = b; }
        OledCmd(0xB0 | pg); OledCmd(0x00); OledCmd(0x10); dc.Write(true); spi.BlockingTransmit(row, 128);
    }
    if(!oledOn) { OledCmd(0xAF); oledOn = true; }
}

// ---------------------------------------------------------------- tactile MPR121
static Mpr121<Mpr121I2CTransport> mpr;
static Mpr121I2CTransport bus; // lecture directe, pour detecter une erreur I2C
static bool     touchOk = false;
static bool TouchInit()
{
    Mpr121<Mpr121I2CTransport>::Config c;
    c.transport_config.scl = D11; c.transport_config.sda = D12; c.transport_config.dev_addr = 0x5A; c.touch_threshold = kTouchOn; c.release_threshold = kTouchOff;
    bus.Init(c.transport_config);
    return mpr.Init(c) == Mpr121<Mpr121I2CTransport>::OK;
}
static uint16_t TouchRead()
{
    uint8_t d[2] = {0, 0}; if(bus.ReadDataAtAddress(0x00, d, 2)) { touchOk = false; return 0; }
    const uint16_t v = (d[0] | d[1] << 8) & 0x0FFF;
    uint16_t z = v & 7; // FREEZE RANDOM MODE
    for(int i = 0; i < 9; i++) if(v >> (11 - i) & 1) z |= 1 << (3 + i); // DESTROY 1 a 9 sont cables a l'envers, EL11 a EL3
    return z;
}

// ---------------------------------------------------------------- commandes par USB (voir README)
static volatile uint8_t rx[64]; static volatile uint32_t rxW = 0; static uint32_t rxR = 0;
static void UsbRx(uint8_t *b, uint32_t *n) { for(uint32_t i = 0; i < *n; i++) { rx[rxW & 63] = b[i]; rxW = rxW + 1; } }
static uint16_t keyTouch = 0; static uint32_t keyT = 0;
static int      demo = 0; static uint32_t demoT = 0; static bool demoOn = true;
static void Key(char c, uint32_t now)
{
    if(c >= 'A' && c <= 'Z') c += 32;
    static const char up[] = "qwertyui", dn[] = "asdfghjk"; // 8 encodeurs : rangee du haut = monter, rangee du milieu = descendre
    for(int i = 0; i < 8; i++) if(c == up[i] || c == dn[i]) { demoOn = false; ui.Turn(i, c == up[i] ? 2 : -2, now); return; }
    if((c >= '1' && c <= '9') || c == 'z' || c == 'x' || c == 'c' || c == 'p') demoOn = false; // on prend la main
    if(c >= '1' && c <= '9') { keyTouch = 1 << (3 + c - '1'); keyT = now + 600; }
    else if(c == 'z') { keyTouch = 1; keyT = now + 40; }
    else if(c == 'x') { keyTouch = 2; keyT = now + 40; }
    else if(c == 'c') { keyTouch = 4; keyT = now + 40; }
    else if(c == 'p') ui.Load((ui.bank.cur + 1) % kPresets, now);
    else if(c == '+') ui.Volume(ui.p.vol + .05f, now, true);
    else if(c == '-') ui.Volume(ui.p.vol - .05f, now, true);
    else if(c == 'o') { demoOn = true; demoT = 0; }
    else if(c == '?')
    {
        static char t[160];
        const int n = snprintf(t, sizeof t, "CHAOS SEED  carte:%d tactile:%d  preset:%s  mode:%s  volume:%d%%  cpu moyen:%d%% max:%d%%  resets:%d\r\n", board, touchOk, ui.bank.pre[ui.bank.cur].name, kModeN[ui.p.mode], (int)(ui.p.vol * 100), (int)(cpu.GetAvgCpuLoad() * 100), (int)(cpu.GetMaxCpuLoad() * 100), eng.resets);
        hw.usb_handle.TransmitInternal((uint8_t *)t, n);
    }
}
// Seed seule : les 8 presets a tour de role, 12 s chacun, avec deux accidents au hasard
static uint16_t Demo(uint32_t now)
{
    static uint16_t a = 0, b = 0; const uint32_t t = now - demoT;
    if(demoT == 0 || t > 12000) { ui.Load(demo, now); demo = (demo + 1) % kPresets; demoT = now ? now : 1; a = 1 << (3 + Random::GetValue() % 9); b = 1 << (3 + Random::GetValue() % 9); return 0; }
    return t > 6000 && t < 7200 ? a : t > 9000 && t < 10000 ? b : 0;
}

int main()
{
    hw.Init(true); // 480 MHz
    unmute.Init(D14, GPIO::Mode::OUTPUT); unmute.Write(false); // silence tant que tout n'est pas pret
    srClk.Init(D1, GPIO::Mode::OUTPUT); srLoad.Init(D2, GPIO::Mode::OUTPUT); srClk.Write(false); srLoad.Write(true);

    // La carte est-elle branchee ? Huit lectures de suite, avec tirage vers le haut puis vers le bas
    board = true;
    for(int k = 0; k < 8; k++)
    {
        srData.Init(D3, GPIO::Mode::INPUT, k & 1 ? GPIO::Pull::PULLUP : GPIO::Pull::PULLDOWN); System::DelayUs(50);
        if(!SignatureOk(ReadShift())) board = false;
    }
    const uint32_t first = ReadShift();
    // MENU tenu a l'allumage : mode programmation, sans ouvrir le boitier
    if(board && !(first >> 26 & 1)) { System::Delay(800); if(!(ReadShift() >> 26 & 1)) System::ResetToBootloader(System::BootloaderMode::STM); }
    for(int i = 0; i < 9; i++) { const uint8_t ab = first >> (i * 3) & 3; encSt[i] = ab << 2 | ab; }

    ui.Init(Random::GetValue()); eng.Init(dlL, dlR, grain, Random::GetValue());
    Bank def; Ui::Factory(def); storage.Init(def);
    if(Ui::Valid(storage.GetSettings())) ui.SetBank(storage.GetSettings(), 0);

    float pot = .4f;
    if(board)
    {
        AdcChannelConfig a; a.InitSingle(D15); hw.adc.Init(&a, 1); hw.adc.Start();
        OledInit(); touchIrq.Init(D13, GPIO::Mode::INPUT, GPIO::Pull::PULLUP); touchOk = TouchInit(); System::Delay(5);
        pot = hw.adc.GetFloat(0); if(kVolReverse) pot = 1 - pot;
    }
    ui.Volume(pot, 0, false);
    // Switch arriere sur D4 : ouvert = marche, ferme a la masse = veille. Rien de branche = marche (rev C a E aussi)
    sleepSw.Init(D4, GPIO::Mode::INPUT, GPIO::Pull::PULLUP); System::Delay(2);
    pw.Boot(board && !sleepSw.Read()); asleep = pw.asleep;
    hw.usb_handle.Init(UsbHandle::FS_INTERNAL); hw.usb_handle.SetReceiveCallback(UsbRx, UsbHandle::FS_INTERNAL);

    hw.SetAudioSampleRate(SaiHandle::Config::SampleRate::SAI_48KHZ); hw.SetAudioBlockSize(48);
    cpu.Init(hw.AudioSampleRate(), hw.AudioBlockSize());
    eng.p = ui.p; if(!pw.on) eng.p.on = false; next = eng.p; hw.StartAudio(Audio);

    int last[9] = {}; uint32_t swL = 0, kickT[8] = {}, menuT = 0, frameT = 0, tickT = 0, touchT = 0, retryT = 0; bool menuLong = false; float potShown = pot; uint16_t tz = 0;
    for(;;)
    {
        const uint32_t now = System::GetNow();
        while(rxR != rxW) { if(rxW - rxR > 64) rxR = rxW - 64; Key((char)rx[rxR & 63], now); rxR++; }
        if(now != tickT)
        {
            tickT = now;
            // Le son s'ouvre 2 s apres le demarrage : VMID et les condensateurs sont alors stables, donc pas de clic
            const int ev = pw.Tick(board && !sleepSw.Read(), now);
            if(ev > 0) { swL = encSw; menuLong = true; for(int i = 0; i < 9; i++) last[i] = encPos[i]; }
            if(ev < 0) for(int i = 0; i < 8; i++) ui.Push(i, false, now);
            unmute.Write(pw.open); asleep = pw.asleep;
            if(asleep && oledOn) { OledCmd(0xAE); oledOn = false; hw.SetLed(false); }
            if(board && pw.on)
            {
                const uint32_t sw = encSw;
                for(int i = 0; i < 8; i++)
                {
                    if((sw & ~swL) >> i & 1) { ui.Push(i, true, now); kickT[i] = now; }
                    if(!(sw >> i & 1) && (ui.p.kick >> i & 1) && now - kickT[i] > 150) ui.Push(i, false, now); // une tape dure au moins 150 ms
                }
                if((sw & ~swL) >> 8 & 1) { menuT = now; menuLong = false; }
                if((sw >> 8 & 1) && !menuLong && now - menuT > 550) { menuLong = true; ui.MenuBack(); }
                if((swL & ~sw) >> 8 & 1) { if(!menuLong) ui.MenuPress(now); }
                swL = sw;
                float r = hw.adc.GetFloat(0); if(kVolReverse) r = 1 - r;
                pot += (r - pot) * .05f; const float v = pot < .012f ? 0 : pot > .988f ? 1 : pot; const bool mv = fabsf(v - potShown) > .012f;
                if(mv) potShown = v;
                ui.Volume(v, now, mv);
                if(touchOk && (now - touchT >= 20 || !touchIrq.Read())) { touchT = now; tz = TouchRead(); }
                if(!touchOk) { tz = 0; if(now - retryT > 1000) { retryT = now; touchOk = TouchInit(); if(!touchOk) ui.Say("TACTILE ?", now); } }
            }
            uint16_t z = pw.on ? tz : 0;
            if(keyTouch) { if((int32_t)(now - keyT) < 0) z |= keyTouch; else keyTouch = 0; }
            if(!board && demoOn) z |= Demo(now);
            ui.Touch(z, now); ui.Follow(eng); Send();
        }
        if(pw.on && now - frameT >= 33)
        {
            frameT = now;
            if(board) for(int i = 0; i < 9; i++) { const int c = encPos[i], d = c - last[i]; last[i] = c; if(d) { if(i < 8) ui.Turn(i, d, now); else ui.MenuTurn(d, now); } }
            float sc[128], x[8]; memcpy(sc, eng.scope, sizeof sc); memcpy(x, eng.x, sizeof x); eng.sc = 0;
            if(board) { ui.Draw(now, sc, x, eng.lvl); OledShow(); }
            hw.SetLed(board ? ui.p.destroy != 0 : (eng.lvl > .2f)); // Seed seule : la diode suit le son
        }
        if(ui.wantSave) { ui.wantSave = false; storage.GetSettings() = ui.bank; storage.Save(); }
    }
}
