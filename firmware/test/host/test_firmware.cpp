// The firmware on a model of the I2C bus, the four supplies and four modules.
#include <Arduino.h>
#include "check.h"
#include "../../src/main.cpp"

enum { STOP = 2 };
static const int SUPPLY[4] = {11, 10, 9, 8};

// ---- The modules, as in Atlas Scientific's data sheets.
struct Model
{
    uint8_t address, type, reading;
    int supply; // the channel it sits on, -1 not fitted
    unsigned long period;
    uint8_t reg[0x2A];
    unsigned long activeAt;
    uint8_t pointer;
    long value;
    int lies; // so many reads from now give a wrong byte
};
static Model model[4] = {{0x64, 4, 0x18, 0, 640, {}, 0, 0, 141300, 0},
                         {0x65, 1, 0x16, 1, 420, {}, 0, 0, 7012, 0},
                         {0x66, 2, 0x0E, 2, 420, {}, 0, 0, -2813, 0},
                         {0x67, 3, 0x22, 3, 420, {}, 0, 0, 834, 0}};
static bool other;     // another device at 0x20, not behind a supply
static bool outOfRange, badWrite;
static bool isOn(int channel) { return hostMode[SUPPLY[channel]] == OUTPUT && hostLevel[SUPPLY[channel]] == HIGH; }
static Model *at(uint8_t address)
{
    for (Model &m : model)
    {
        if (m.supply < 0 || !isOn(m.supply))
        {
            for (uint8_t &r : m.reg)
                r = 0;
            m.reg[0] = m.type;
            m.reg[1] = 2;
            m.reg[2] = 1;
            m.reg[3] = m.address;
            continue;
        }
        if (m.address == address)
        {
            if (m.reg[6] == 1 && hostMs - m.activeAt >= m.period)
            {
                m.reg[7] = 1;
                m.activeAt = hostMs;
                for (int i = 0; i < 4; i++)
                    m.reg[m.reading + i] = (uint32_t)m.value >> (24 - 8 * i);
            }
            return &m;
        }
    }
    return nullptr;
}
static bool onWrite(uint8_t address, const HostBytes &data)
{
    outOfRange |= address < 0x08 || address > 0x77;
    if (other && address == 0x20)
    {
        badWrite |= !data.empty(); // it gets no register of a module
        return true;
    }
    Model *m = at(address);
    if (!m)
        return false;
    if (data.empty())
        return true;
    m->pointer = data[0];
    for (size_t i = 1; i < data.size(); i++)
    {
        // Only these two: a write to the address or a calibration register would stay.
        badWrite |= !(data[0] == 6 && data[1] == 1) && !(data[0] == 7 && data[1] == 0);
        m->reg[data[0]] = data[i];
        if (data[0] == 6)
            m->activeAt = hostMs;
    }
    return true;
}
static HostBytes onReadBytes(uint8_t address, uint8_t n)
{
    Model *m = at(address);
    HostBytes b;
    for (int i = 0; m && i < n; i++)
        b.push_back(m->pointer < sizeof m->reg ? m->reg[m->pointer++] : 0xFF);
    if (m && m->lies && b.size() == 8)
        b[m->lies-- % 2 ? 0 : 3] ^= 0x10;
    return b;
}

// ---- The supplies.
static bool cameOn; // one that was off is on
static void onPin(uint8_t pin, int level)
{
    for (int s : SUPPLY)
        cameOn |= s == pin && level == HIGH && hostWritten[pin] == LOW;
}
static bool startLow = true; // a supply is LOW before it is an output
static void onMode(uint8_t pin, int mode)
{
    if (mode == OUTPUT)
        startLow &= hostWritten[pin] == LOW;
}
static std::string supplies()
{
    std::string s;
    for (int i = 0; i < 4; i++)
        s += isOn(i) ? char('1' + i) : '-';
    return s;
}

static bool led(int r, int g, int b)
{
    const uint8_t *f = bsc_host_led_frame; // green, red, blue
    return f[0] == g && f[1] == r && f[2] == b;
}
static std::string run(int ms)
{
    Serial.out.clear();
    for (const unsigned long end = hostMs + ms; (long)(end - hostMs) > 0;)
    {
        hostMs++;
        loop();
    }
    return Serial.out;
}
static std::string send(const char *s, int ms = 100)
{
    Serial.in += s;
    return run(ms);
}
static bool has(const std::string &s, const char *what)
{
    if (s.find(what) != std::string::npos)
        return true;
    printf("no [%s] in [%s]\n", what, s.c_str());
    return false;
}
static int lines(const std::string &s)
{
    int n = 0;
    for (char c : s)
        n += c == '\n';
    return n;
}
static void press() { hostLevel[STOP] = LOW; hostEdge(); }
static void release() { hostLevel[STOP] = HIGH; hostEdge(); }

int main()
{
    hostI2cWrite = onWrite;
    hostI2cRead = onReadBytes;
    hostBeforePin = onPin;
    hostOnMode = onMode;
    hostLevel[SDA] = hostLevel[SCL] = HIGH; // R1 and the others

    // Power-up with a stop in the first half of the boot wait. What was sent before the
    // start does not count.
    for (int p : SUPPLY)
        hostWritten[p] = HIGH;
    Serial.in = "a1234";
    static bool blue = true; // all through the boot wait
    hostOnRead = [] {
        blue = blue && led(0, 0, 50);
        hostLevel[STOP] = hostMs > 500;
    };
    hostMsStep = 1;
    setup();
    hostMsStep = 0;
    hostOnRead = nullptr;
    CHECK(blue && led(0, 0, 50));
    CHECK(startLow && supplies() == "----");
    CHECK(Serial.baud == 115200);
    CHECK(estop.count() == 1 && !estop.asserted()); // the boot wait sampled the line
    CHECK(hostWdtWentOff && hostWdtOffFirst);
    CHECK(hostWdtOn && hostWdtTimeout == WDTO_1S && hostWdtOnMs >= 1000);
    CHECK(hostIsrPin == STOP && hostIsrMode == CHANGE);
    for (int p = 0; p < 22; p++) // D6 and D7 stay inputs: JP1 and JP2 may join them to the bus
        CHECK(hostMode[p] == (p >= 2 && p <= 4 ? INPUT : p >= 8 && p <= 11 ? OUTPUT : -1));
    CHECK(Wire.on && Wire.timeoutUs == 10000 && Wire.resets);
    CHECK(hostWritten[SDA] == LOW && hostWritten[SCL] == LOW); // no pull-ups

    cameOn = false;
    run(3000);
    CHECK(!cameOn && supplies() == "----" && led(0, 25, 0));

    // In the stop nothing comes on, and the line says why.
    press();
    hostWdtResets = 0;
    CHECK(run(1000) == "D2=0 ON=---- SDA=1 SCL=1 0x64 EC no answer, 0x65 pH no answer, 0x66 ORP no answer, 0x67 DO no answer STOP\r\n");
    CHECK(hostWdtResets == 1000);
    CHECK(led(50, 0, 0));
    send("1234asr");
    CHECK(!cameOn && lines(run(5000)) == 5);
    release();
    run(20);
    CHECK(led(50, 0, 0));
    run(20);
    CHECK(led(0, 25, 0));
    run(3000);
    CHECK(!cameOn && supplies() == "----");

    // Each supply on its own pin, only on, and x.
    const char *const ONE[4] = {"1---", "-2--", "--3-", "---4"};
    for (int i = 0; i < 4; i++)
    {
        const char c[2] = {char('1' + i), 0};
        send(c);
        CHECK(supplies() == ONE[i]);
        send(c); // no toggle
        CHECK(supplies() == ONE[i]);
        send("x");
        CHECK(supplies() == "----");
    }
    send("\r\n05bAX", 200);
    CHECK(supplies() == "----");
    Serial.in = "a";
    loop();
    CHECK(supplies() == "1234"); // all in one pass
    send("x");
    CHECK(supplies() == "----");

    // The modules, one after the other: asleep at first, a reading within three seconds.
    send("1", 1000);
    std::string s = run(3000);
    CHECK(has(s, "D2=1 ON=1--- SDA=1 SCL=1 0x64 EC 1413.00 uS, 0x65 pH no answer, 0x66 ORP no answer, 0x67 DO no answer\r\n"));
    send("23", 1000);
    s = run(3000);
    CHECK(has(s, "D2=1 ON=123- SDA=1 SCL=1 0x64 EC 1413.00 uS, 0x65 pH 7.012, 0x66 ORP -281.3 mV, 0x67 DO no answer\r\n"));
    send("4", 1000);
    CHECK(has(run(3000), "D2=1 ON=1234 SDA=1 SCL=1 0x64 EC 1413.00 uS, 0x65 pH 7.012, 0x66 ORP -281.3 mV, 0x67 DO 8.34 mg/L\r\n"));
    CHECK(run(3000).find("no ") == std::string::npos); // a new one every second
    // The example in docs/testing.md.
    model[2].supply = -1;
    send("x");
    send("12", 3000);
    CHECK(has(run(1000), "D2=1 ON=12-- SDA=1 SCL=1 0x64 EC 1413.00 uS, 0x65 pH 7.012, 0x66 ORP no answer, 0x67 DO no answer\r\n"));
    model[2].supply = 2;
    send("x");
    send("3", 10);
    CHECK(has(run(1000), "0x66 ORP starting, "));
    // A module that takes no more readings shows no old one.
    run(2000);
    model[2].period = 1000000;
    run(2000);
    CHECK(has(run(1000), "0x66 ORP no new reading, "));
    model[2].period = 420;
    run(2000);
    // Another module at that address, and the pull-ups of a bus that is held LOW.
    model[2].type = 1;
    send("x", 1000);
    send("3");
    CHECK(has(run(1000), "0x66 ORP wrong type 1, "));
    model[2].type = 2;
    hostLevel[SDA] = LOW;
    CHECK(has(run(1000), " SDA=0 SCL=1 "));
    hostLevel[SDA] = HIGH;
    hostLevel[SCL] = LOW;
    CHECK(has(run(1000), " SDA=1 SCL=0 "));
    hostLevel[SCL] = HIGH;

    // The scan.
    send("x");
    CHECK(has(send("s"), "scan: no answer at any address\r\n"));
    other = true;
    CHECK(has(send("s"), "scan: 0x20\r\n"));
    send("a");
    CHECK(has(send("s"), "scan: 0x20 0x64 0x65 0x66 0x67\r\n"));
    other = false;
    CHECK(!outOfRange);

    // 1000 reads of the modules that answer, and each error in them counted once.
    run(2000);
    hostI2cTransactions = 0;
    s = send("r", 1500);
    CHECK(has(s, "1000 reads: 0x64 errors=0 0x65 errors=0 0x66 errors=0 0x67 errors=0\r\n"));
    CHECK(hostI2cTransactions >= 8000 && hostI2cTransactions < 8100);
    while (run(1).empty())
    {
    }
    model[1].lies = 7; // wrong types and wrong addresses
    CHECK(has(send("r", 1500), "0x64 errors=0 0x65 errors=7 0x66 errors=0 0x67 errors=0\r\n"));
    send("x");
    send("2", 2000);
    CHECK(has(send("r", 1500), "1000 reads: 0x65 errors=0\r\n"));
    // A module that goes away in a run.
    send("r", 300);
    model[1].supply = -1;
    CHECK(has(run(1000), "1000 reads: 0x65 errors=70"));
    run(1000);
    CHECK(has(send("r", 1500), "1000 reads: no module answers\r\n"));
    model[1].supply = 1;
    // x ends a run.
    run(2000);
    send("r", 300);
    CHECK(send("x", 2000).find("reads") == std::string::npos);
    send("2", 2000);
    send("r", 300);
    press();
    CHECK(run(2000).find("reads") == std::string::npos);
    release();
    run(100);

    // A bus that hangs: the timeout ends it, the line says so, and x and the stop work.
    send("a", 3000);
    hostI2cStuck = true;
    hostWdtResets = 0;
    s = run(3000);
    CHECK(has(s, "0x64 EC BUS STUCK, 0x65 pH BUS STUCK, 0x66 ORP BUS STUCK, 0x67 DO BUS STUCK\r\n"));
    CHECK(lines(s) == 3 && hostWdtResets > 2400);
    CHECK(hostWritten[SDA] == LOW && hostWritten[SCL] == LOW);
    while (run(1).empty())
    {
    }
    CHECK(send("s") == "scan: BUS STUCK\r\n");
    CHECK(!hostI2cHangs);
    CHECK(supplies() == "1234");
    send("x");
    CHECK(supplies() == "----");
    hostI2cStuck = false;
    send("a", 3000);
    CHECK(has(run(1000), "0x65 pH 7.012, "));

    // A stop: off at once, by the interrupt, and red in the next pass.
    hostLevel[STOP] = LOW;
    hostEdge();
    CHECK(supplies() == "----");
    loop();
    CHECK(led(50, 0, 0));
    cameOn = false;
    send("a1234");
    CHECK(has(run(1000), "D2=0 ON=---- "));
    release();
    run(3000);
    CHECK(!cameOn && supplies() == "----" && led(0, 25, 0));
    send("a");
    CHECK(supplies() == "1234");
    // One that is over between two passes, and what was sent before its end.
    int kept = 0, tried = 0;
    for (const char *before : {"", "1", "a", "1234"})
        for (int ms = 0; ms < 40; ms++, tried++)
        {
            send("xa");
            kept += supplies() != "1234";
            cameOn = false;
            press();
            for (int i = 0; i < ms; i++)
                run(1);
            Serial.in += before;
            release();
            run(100);
            kept += supplies() != "----" || cameOn;
        }
    // What comes in the time before the LED is green again does not count either.
    for (int ms = 0; ms < 40; ms++, tried++)
    {
        send("x");
        press();
        run(5);
        release();
        run(ms);
        const bool green = led(0, 25, 0);
        cameOn = false;
        send("a");
        kept += cameOn != green;
    }
    printf("%d stops\n", tried);
    CHECK(kept == 0);
    // A stop between the look at the flag and the switch, and one inside switchOn().
    send("x");
    Serial.in = "a";
    static bool once;
    once = true;
    Serial.onAvailable = [] {
        if (once)
            press(), release();
        once = false;
    };
    cameOn = false;
    run(100);
    Serial.onAvailable = nullptr;
    CHECK(!cameOn && supplies() == "----");
    run(100);
    Serial.in = "a";
    once = true;
    hostBeforePin = [](uint8_t pin, int level) {
        onPin(pin, level);
        if (once && level == HIGH)
        {
            once = false;
            press();
            release();
        }
    };
    loop();
    hostBeforePin = onPin;
    CHECK(!once && supplies() == "----");
    run(100);

    // x in a stop, and a full receive buffer, which may have lost one.
    send("a");
    CHECK(supplies() == "1234");
    Serial.in = std::string(63, '1');
    run(150);
    CHECK(supplies() == "----");
    send("1", 200);
    CHECK(supplies() == "1---");
    CHECK(hostWdtOn);

    // A full transmit buffer: no wait and no half a line. The longest line fits.
    Serial.room = LINE_MAX - 1;
    CHECK(send("sr", 3000).empty());
    Serial.room = 159;
    run(100);
    send("a", 3000);
    model[0].value = 50000000;
    model[1].value = -14000;
    model[2].value = -10199;
    model[3].value = 40000;
    run(1000);
    s = run(1000);
    CHECK(has(s, "0x64 EC 500000.00 uS, 0x65 pH -14.000, 0x66 ORP -1019.9 mV, 0x67 DO 400.00 mg/L\r\n"));
    CHECK(s.size() <= (size_t)LINE_MAX);
    for (Model &m : model)
        m.period = 1000000;
    run(2000);
    s = run(1000);
    CHECK(has(s, "EC no new reading, 0x65 pH no new reading, 0x66 ORP no new reading, "));
    CHECK(s.size() + 5 <= (size_t)LINE_MAX); // and " STOP"

    // Once a second also over more than the 65.5 s that 16 bits hold.
    CHECK(lines(run(70000)) == 70);

    CHECK(!badWrite);
    return checkReport("test_firmware");
}
