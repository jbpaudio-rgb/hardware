// GrainMaster : firmware de TEST. Marche avec la Daisy seule, avec l'ecran, puis avec les deux cartes.
#include "daisy_seed.h"
#include "test_core.h"
#include "ff.h"
using namespace daisy;
using namespace daisy::seed;
using namespace gu;

// ---------------------------------------------------------------- a verifier au premier allumage
constexpr int     kEncDir = 1, kPerDetent = 2; // -1 si les encodeurs tournent a l'envers ; 4 si un cran avance de deux
constexpr bool    kVolReverse = true;          // la broche 1 du potentiometre est au 3,3 V
constexpr uint8_t kTouchOn = 10, kTouchOff = 5; // plus petit = plus sensible

static DaisySeed    hw;
static Audio        au;
static Encoders     enc;
static Screen       scr;
static State        st;
static CpuLoadMeter cpu;
static float DSY_SDRAM_BSS loopL[kLoop], DSY_SDRAM_BSS loopR[kLoop];

// ---------------------------------------------------------------- encodeurs : 4 registres 74HC165 en 3 fils
static GPIO srClk, srLatch, srData, powerSw;
static inline void Nop() { for(int i = 0; i < 24; i++) __NOP(); }
static uint32_t ReadShift()
{
    srLatch.Write(false); Nop(); Nop(); srLatch.Write(true); Nop();
    uint32_t v = 0;
    for(int i = 0; i < 32; i++) { Nop(); if(srData.Read()) v |= 1u << i; srClk.Write(true); Nop(); srClk.Write(false); }
    return Unshift(v);
}

static void Callback(AudioHandle::InputBuffer in, AudioHandle::OutputBuffer out, size_t n)
{
    cpu.OnBlockStart();
    if(st.board) { const uint32_t v = ReadShift(); if(BoardOk(v)) enc.Scan(v); }
    au.Process(in[0], in[1], out[0], out[1], (int)n);
    cpu.OnBlockEnd();
}

// ---------------------------------------------------------------- ecran SSD1309
static SpiHandle spi; static GPIO dc, rst; static bool oledOn = false;
static void Cmd(uint8_t c) { dc.Write(false); spi.BlockingTransmit(&c, 1); }
static void OledInit()
{
    SpiHandle::Config c;
    c.periph = SpiHandle::Config::Peripheral::SPI_1; c.mode = SpiHandle::Config::Mode::MASTER; c.direction = SpiHandle::Config::Direction::TWO_LINES_TX_ONLY;
    c.datasize = 8; c.clock_polarity = SpiHandle::Config::ClockPolarity::LOW; c.clock_phase = SpiHandle::Config::ClockPhase::ONE_EDGE;
    c.nss = SpiHandle::Config::NSS::HARD_OUTPUT; c.baud_prescaler = SpiHandle::Config::BaudPrescaler::PS_16;
    c.pin_config.sclk = D8; c.pin_config.mosi = D10; c.pin_config.miso = Pin(); c.pin_config.nss = D7;
    spi.Init(c); dc.Init(D9, GPIO::Mode::OUTPUT); rst.Init(D16, GPIO::Mode::OUTPUT);
    rst.Write(true); System::Delay(2); rst.Write(false); System::Delay(10); rst.Write(true); System::Delay(10);
    for(uint8_t x : {0xAE, 0xD5, 0x80, 0xA8, 0x3F, 0xD3, 0x00, 0x40, 0xA1, 0xC8, 0xDA, 0x12, 0x81, 0x80, 0xD9, 0x22, 0xDB, 0x34, 0x20, 0x02, 0xA4, 0xA6}) Cmd(x);
}
static void OledShow()
{
    // Plus il y a de pixels allumes, plus on baisse la luminosite : le courant de l'ecran reste bas
    const float f = scr.Lit() / 8192.f; Cmd(0x81); Cmd((uint8_t)(f < .25f ? 0xB0 : 0xB0 * .25f / f));
    for(int p = 0; p < 8; p++) { Cmd(0xB0 | p); Cmd(0x00); Cmd(0x10); dc.Write(true); spi.BlockingTransmit(scr.fb + p * 128, 128); }
    if(!oledOn) { Cmd(0xAF); oledOn = true; }
}

// ---------------------------------------------------------------- tactile : 3 MPR121 sur la facade
static I2CHandle i2c;
static bool Wr(int k, uint8_t reg, uint8_t v) { uint8_t d[2] = {reg, v}; return i2c.TransmitBlocking(0x5A + k, d, 2, 5) == I2CHandle::Result::OK; }
static bool Rd(int k, uint8_t reg, uint8_t *d, int n) { return i2c.ReadDataAtAddress(0x5A + k, reg, 1, d, n, 5) == I2CHandle::Result::OK; }
static bool TouchInit(int k)
{
    if(!Wr(k, 0x80, 0x63)) return false; // remise a zero
    System::Delay(1); uint8_t id = 0; if(!Rd(k, 0x5D, &id, 1) || id != 0x24) return false;
    Wr(k, 0x5E, 0);
    for(int i = 0; i < 12; i++) { Wr(k, 0x41 + 2 * i, kTouchOn); Wr(k, 0x42 + 2 * i, kTouchOff); }
    static const uint8_t f[][2] = {{0x2B, 1}, {0x2C, 1}, {0x2D, 14}, {0x2E, 0}, {0x2F, 1}, {0x30, 5}, {0x31, 1}, {0x32, 0}, {0x33, 0}, {0x34, 0}, {0x35, 0},
                                   {0x5B, 0x11}, {0x5C, 0x10}, {0x5D, 0x20}, {0x7B, 0x0B}, {0x7D, 201}, {0x7E, 131}, {0x7F, 181}}; // reglage automatique pour 3,3 V
    for(auto &r : f) Wr(k, r[0], r[1]);
    return Wr(k, 0x5E, 0x8C); // 12 zones
}

// ---------------------------------------------------------------- memoire : 64 Mo ecrits puis relus, deux fois
static int MemTest()
{
    volatile uint32_t *m = (volatile uint32_t *)0xC0000000; const uint32_t mb = 1u << 18; int good = 64;
    for(int pass = 0; pass < 2; pass++)
    {
        const uint32_t x = pass ? 0xFFFFFFFF : 0x5A5A0000;
        for(int step = 0; step < 128; step++)
        {
            const int b = step & 63; volatile uint32_t *p = m + b * mb;
            if(step < 64) for(uint32_t i = 0; i < mb; i++) p[i] = (b * mb + i) * 2654435761u ^ x;
            else { bool ok = true; for(uint32_t i = 0; i < mb; i++) if(p[i] != ((b * mb + i) * 2654435761u ^ x)) ok = false; if(!ok && b < good) good = b; }
            if(step % 16 == 0) { st.memPct = (pass * 128 + step) * 100 / 256; scr.Draw(BILAN, 0, st, au, enc); OledShow(); }
        }
    }
    return good;
}

// ---------------------------------------------------------------- carte microSD : 64 ko ecrits, relus, puis effaces
struct alignas(32) SdWork { uint8_t b[8192]; FATFS fs; FIL f; }; static SdWork wk; static SdmmcHandler sdh;
static int SdTest()
{
    if(f_mount(&wk.fs, "", 1) != FR_OK) return 0; UINT k; int r = 1; if(f_open(&wk.f, "GMTEST.TMP", FA_CREATE_ALWAYS | FA_WRITE | FA_READ) != FR_OK) return 2;
    for(int p = 0; p < 8; p++) { for(int i = 0; i < 8192; i++) wk.b[i] = (uint8_t)(i * 7 + p * 31 + (i >> 8)); if(f_write(&wk.f, wk.b, 8192, &k) != FR_OK || k != 8192) r = 2; }
    if(f_lseek(&wk.f, 0) != FR_OK) r = 2; for(int p = 0; p < 8 && r == 1; p++) { if(f_read(&wk.f, wk.b, 8192, &k) != FR_OK || k != 8192) r = 2; for(int i = 0; i < 8192; i++) if(wk.b[i] != (uint8_t)(i * 7 + p * 31 + (i >> 8))) r = 2; }
    f_close(&wk.f); f_unlink("GMTEST.TMP"); return r;
}

// ---------------------------------------------------------------- commandes par USB
static volatile uint8_t rx[64]; static volatile uint32_t rxW = 0; static uint32_t rxR = 0;
static void UsbRx(uint8_t *b, uint32_t *n) { for(uint32_t i = 0; i < *n; i++) { rx[rxW & 63] = b[i]; rxW = rxW + 1; } }

int main()
{
    hw.Init(true); // 480 MHz
    OledInit(); scr.Clear(); OledShow();
    switch(hw.CheckBoardVersion())
    {
        case DaisySeed::BoardVersion::DAISY_SEED_3: st.daisy = "SEED3"; break;
        case DaisySeed::BoardVersion::DAISY_SEED_2_DFM: st.daisy = "SEED2 DFM"; break;
        case DaisySeed::BoardVersion::DAISY_SEED_1_1: st.daisy = "SEED 1.1"; break;
        case DaisySeed::BoardVersion::DAISY_SEED_1_2: st.daisy = "SEED 1.2"; break;
        default: st.daisy = "SEED"; break;
    }
    srClk.Init(D0, GPIO::Mode::OUTPUT); srLatch.Init(D14, GPIO::Mode::OUTPUT); srData.Init(D13, GPIO::Mode::INPUT, GPIO::Pull::PULLUP); srClk.Write(false); srLatch.Write(true);
    powerSw.Init(D27, GPIO::Mode::INPUT, GPIO::Pull::PULLUP); System::Delay(5);
    st.board = true; for(int k = 0; k < 8; k++) if(!BoardOk(ReadShift())) st.board = false;
    const uint32_t first = ReadShift(); enc.dir = kEncDir; enc.perDetent = kPerDetent; enc.Start(first);
    // MENU tenu a l'allumage : mode programmation, sans ouvrir le boitier
    if(st.board && !(first >> 26 & 1)) { System::Delay(800); if(!(ReadShift() >> 26 & 1)) System::ResetToBootloader(System::BootloaderMode::STM); }

    st.mem = MemTest(); au.Init(loopL, loopR); if(st.mem >= 64) au.MakeLoop();
    float pot = .5f; // sans la carte : moitie du volume
    if(st.board) { AdcChannelConfig a; a.InitSingle(D15); hw.adc.Init(&a, 1); hw.adc.Start(); System::Delay(5); pot = hw.adc.GetFloat(0); if(kVolReverse) pot = 1 - pot; }
    { SdmmcHandler::Config c; c.Defaults(); c.speed = SdmmcHandler::Speed::STANDARD; sdh.Init(c); } if(st.board) st.sd = SdTest();
    I2CHandle::Config ic; ic.periph = I2CHandle::Config::Peripheral::I2C_1; ic.speed = I2CHandle::Config::Speed::I2C_400KHZ; ic.mode = I2CHandle::Config::Mode::I2C_MASTER; ic.pin_config.scl = D11; ic.pin_config.sda = D12; i2c.Init(ic);
    hw.usb_handle.Init(UsbHandle::FS_INTERNAL); hw.usb_handle.SetReceiveCallback(UsbRx, UsbHandle::FS_INTERNAL);
    st.vol = pot; au.vol = pot * pot;
    hw.SetAudioSampleRate(SaiHandle::Config::SampleRate::SAI_48KHZ); hw.SetAudioBlockSize(48); cpu.Init(hw.AudioSampleRate(), hw.AudioBlockSize()); hw.StartAudio(Callback);

    int page = BILAN, menu = enc.pos[8]; bool automatic = true; uint32_t pageT = System::GetNow(), frameT = 0, tickT = 0, tryT = 0, padT = 0, offT = pageT;
    auto go = [&](int p) { page = (p + PAGES) % PAGES; pageT = System::GetNow(); };
    for(;;)
    {
        const uint32_t now = System::GetNow();
        while(rxR != rxW)
        {
            if(rxW - rxR > 64) rxR = rxW - 64; const char c = (char)rx[rxR++ & 63];
            if(c >= '1' && c <= '7') { automatic = false; go(c - '1'); }
            else if(c == ' ') { automatic = false; go(page + 1); }
            else if(c == 'a') { automatic = true; go(BILAN); }
            else if((c == '+' || c == '-') && !st.board) { pot += c == '+' ? .05f : -.05f; pot = pot < 0 ? 0 : pot > 1 ? 1 : pot; }
            else if(c == '?')
            {
                static char t[200];
                const int n = snprintf(t, sizeof t, "GRAINMASTER TEST  daisy:%s memoire:%d/64 carte:%d tactile:%d%d%d sd:%d cpu:%d%% entrees:%d %d volume:%d%%\r\n", st.daisy, st.mem, st.board, st.touch[0], st.touch[1], st.touch[2], st.sd, st.cpu, (int)(au.inL * 1000), (int)(au.inR * 1000), (int)(pot * 100));
                hw.usb_handle.TransmitInternal((uint8_t *)t, n);
            }
        }
        if(now != tickT)
        {
            tickT = now;
            // Switch POWER : fermee = veille. Il faut 30 ms stables
            if(powerSw.Read() != st.sleep) offT = now;
            else if(now - offT > 30) { st.sleep = !st.sleep; offT = now; if(st.sleep && oledOn) { Cmd(0xAE); oledOn = false; } }
            au.on = !st.sleep;
            if(st.board)
            {
                float r = hw.adc.GetFloat(0); if(kVolReverse) r = 1 - r; pot += (r - pot) * .05f;
                const int m = enc.pos[8]; if(m != menu) { if(!st.sleep) { automatic = false; go(page + (m > menu ? 1 : -1)); } menu = m; }
                if(now - tryT > 1000) { tryT = now; if(st.sd != 1 && page == BILAN) st.sd = SdTest(); for(int k = 0; k < 3; k++) if(!st.touch[k]) st.touch[k] = TouchInit(k); }
                if(now - padT >= 20) { padT = now; for(int k = 0; k < 3; k++) if(st.touch[k]) { uint8_t d[2]; if(Rd(k, 0, d, 2)) st.pads[k] = (d[0] | d[1] << 8) & 0xFFF; else { st.touch[k] = false; st.pads[k] = 0; } } }
            }
            st.vol = pot < .012f ? 0 : pot > .988f ? 1 : pot; au.vol = st.vol * st.vol;
            const uint32_t t = now - pageT; // SON : gauche, droite, les deux, silence
            au.step = page == SON ? (int)(t / 1500 % 4) : 3; au.page = page;
            if(automatic && t > (page == GRAINS ? 12000u : page == SON ? 6000u : 5000u)) { int p = page + 1; if(!st.board && p >= COMMANDES) p = BILAN; go(p); }
            hw.SetLed(!st.sleep && now % 1000 < 100); // la diode bat : le programme tourne
        }
        if(!st.sleep && now - frameT >= 33) { frameT = now; st.cpu = (int)(cpu.GetAvgCpuLoad() * 100 + .5f); scr.Draw(page, now, st, au, enc); OledShow(); }
    }
}
