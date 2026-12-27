// Slice_AOEM bench test sketch, for steps 3 to 10 of docs/testing.md. It is not the
// product firmware: no calibration, no compensation, no software I2C on D6 and D7.
//
// Serial, 115200 baud, single characters:
//   1 to 4  that module's supply on
//   a       all four supplies on, in the same moment
//   x       all four off, at any time
//   s       a scan of the I2C bus
//   r       1000 reads of each module that answers, and the errors in them
// One line per second:
//   D2=1 ON=12-- SDA=1 SCL=1 0x64 EC 1413.00 uS, 0x65 pH 7.012, 0x66 ORP no answer,
//   0x67 DO no answer
#include <Arduino.h>
#include <Wire.h>
#include <avr/wdt.h>
#include <bread_slice_core.h>
#include <bsc_status_led.h>

static const uint8_t ESTOP_PIN = 2;
static const uint8_t INT_PIN = 3;
static const uint8_t SYNC_PIN = 4;
static const uint8_t EN[4] = {11, 10, 9, 8}; // EN1 to EN4, HIGH is on

static const unsigned long PRINT_MS = 1000;
static const unsigned long RX_IDLE_MS = 100;
// 8 bytes take 1 ms. A bus that hangs also keeps the stop's interrupt waiting this long.
static const unsigned long I2C_TIMEOUT_US = 10000;
static const int ROUNDS = 1000;
static const int LINE_MAX = 140;

// The registers of the Atlas Scientific OEM data sheets. All have the type in 0, their
// address in 3, "active" in 6 and "new reading" in 7. The pages, in that order, and of the
// reading with its divisor:
//   EC  V3.4: 15, 17, 20, 21, 28
//   pH  V4.7: 14, 16, 19, 20, 25
//   ORP V3.3: 13, 15, 18, 19, 22
//   DO  V3.5: 14, 16, 19, 20, 26 (mg/L)
enum { TYPE = 0, ADDRESS = 3, ACTIVE = 6, NEW_READING = 7, COMMON = 8 };
struct Module
{
    uint8_t address, type;
    const char *name, *unit;
    uint8_t reading; // first of four registers, the highest byte first
    uint8_t digits;  // behind the decimal point
    bool answers;    // in the last second
    int errors;      // in a run of 1000 reads, -1 if it is not in the run
};
static Module modules[4] = {
    {0x64, 4, "EC ", " uS", 0x18, 2, false, -1},
    {0x65, 1, "pH ", "", 0x16, 3, false, -1},
    {0x66, 2, "ORP ", " mV", 0x0E, 1, false, -1},
    {0x67, 3, "DO ", " mg/L", 0x22, 2, false, -1},
};

static bsc::EStop estop(ESTOP_PIN, bsc::EStop::NoPullUp);
static bsc::StatusLed statusLed;
static volatile bool stopEdge = false; // D2 has changed since the last pass
static int rounds = 0;                 // left of a run of reads
static bool runDone = false, scanWanted = false;

static void suppliesOff()
{
    for (uint8_t pin : EN)
        digitalWrite(pin, LOW);
}

// A stop can be shorter than a pass, and nothing in the hardware switches the supplies off.
static void onStopChange()
{
    stopEdge = true;
    suppliesOff();
}

static void allOff()
{
    suppliesOff();
    rounds = 0;
}

// Not if a stop has come since the pass began. One that comes later is seen by
// onStopChange() as soon as interrupts are on again.
static void switchOn(uint8_t first, uint8_t last)
{
    noInterrupts();
    if (!stopEdge)
        for (uint8_t i = first; i <= last; i++)
            digitalWrite(EN[i], HIGH);
    interrupts();
}

// Wire switches the Nano's pull-ups on. Without them SDA= and SCL= show the bus itself.
static void pullUpsOff()
{
    digitalWrite(SDA, LOW);
    digitalWrite(SCL, LOW);
}

enum Result : uint8_t { OK, NO_ANSWER, BUS_STUCK };

static Result result(bool ok)
{
    if (Wire.getWireTimeoutFlag())
    {
        Wire.clearWireTimeoutFlag();
        pullUpsOff(); // the reset after a timeout has switched them on
        return BUS_STUCK;
    }
    return ok ? OK : NO_ANSWER;
}

static Result readRegisters(uint8_t address, uint8_t first, uint8_t *data, uint8_t n)
{
    Wire.beginTransmission(address);
    Wire.write(first);
    const Result r = result(Wire.endTransmission() == 0 && Wire.requestFrom(address, n) == n);
    for (uint8_t i = 0; r == OK && i < n; i++)
        data[i] = Wire.read();
    return r;
}

static Result writeRegister(uint8_t address, uint8_t reg, uint8_t value)
{
    Wire.beginTransmission(address);
    Wire.write(reg);
    Wire.write(value);
    return result(Wire.endTransmission() == 0);
}

static void printResult(Result r)
{
    Serial.print(r == BUS_STUCK ? F("BUS STUCK") : F("no answer"));
}

static void printModule(Module &m)
{
    Serial.print(F("0x"));
    Serial.print(m.address, HEX);
    Serial.print(' ');
    Serial.print(m.name);
    uint8_t r[COMMON];
    Result res = readRegisters(m.address, TYPE, r, COMMON);
    m.answers = res == OK;
    if (res != OK)
        return printResult(res);
    if (r[TYPE] != m.type)
    {
        Serial.print(F("wrong type "));
        Serial.print(r[TYPE]);
        return;
    }
    // A module sleeps after its supply comes on.
    if (r[ACTIVE] != 1)
    {
        res = writeRegister(m.address, ACTIVE, 1);
        if (res != OK)
            return printResult(res);
        Serial.print(F("starting"));
        return;
    }
    // It never clears the flag, so I do. A reading takes at most 0.64 s.
    if (r[NEW_READING] != 1)
    {
        Serial.print(F("no new reading"));
        return;
    }
    res = readRegisters(m.address, m.reading, r, 4);
    if (res == OK)
        res = writeRegister(m.address, NEW_READING, 0);
    if (res != OK)
        return printResult(res);
    int32_t value = 0;
    for (uint8_t i = 0; i < 4; i++)
        value = value << 8 | r[i];
    float scaled = value;
    for (uint8_t i = 0; i < m.digits; i++)
        scaled /= 10;
    Serial.print(scaled, m.digits);
    Serial.print(m.unit);
}

static void printState(bool stopped)
{
    Serial.print(F("D2="));
    Serial.print(digitalRead(ESTOP_PIN));
    Serial.print(F(" ON="));
    for (uint8_t i = 0; i < 4; i++)
        Serial.print(digitalRead(EN[i]) ? char('1' + i) : '-');
    Serial.print(F(" SDA="));
    Serial.print(digitalRead(SDA));
    Serial.print(F(" SCL="));
    Serial.print(digitalRead(SCL));
    Serial.print(' ');
    for (Module &m : modules)
    {
        if (&m != modules)
            Serial.print(F(", "));
        printModule(m);
    }
    if (stopped)
        Serial.print(F(" STOP"));
    Serial.println();
}

static void printScan()
{
    Serial.print(F("scan:"));
    uint8_t found = 0;
    for (uint8_t address = 0x08; address < 0x78 && found < 20; address++)
    {
        Wire.beginTransmission(address);
        const Result r = result(Wire.endTransmission() == 0);
        if (r == BUS_STUCK)
        {
            Serial.println(F(" BUS STUCK"));
            return;
        }
        if (r == NO_ANSWER)
            continue;
        found++;
        Serial.print(F(" 0x"));
        if (address < 0x10)
            Serial.print('0');
        Serial.print(address, HEX);
    }
    if (!found)
        Serial.print(F(" no answer at any address"));
    Serial.println();
}

static void startRun()
{
    rounds = ROUNDS;
    for (Module &m : modules)
        m.errors = m.answers ? 0 : -1;
}

static void readRound()
{
    for (Module &m : modules)
    {
        uint8_t r[COMMON];
        if (m.errors >= 0 && (readRegisters(m.address, TYPE, r, COMMON) != OK || r[TYPE] != m.type ||
                              r[ADDRESS] != m.address))
            m.errors++;
    }
    runDone = --rounds == 0;
}

static void printRun()
{
    Serial.print(ROUNDS);
    Serial.print(F(" reads:"));
    bool any = false;
    for (const Module &m : modules)
    {
        if (m.errors < 0)
            continue;
        any = true;
        Serial.print(F(" 0x"));
        Serial.print(m.address, HEX);
        Serial.print(F(" errors="));
        Serial.print(m.errors);
    }
    if (!any)
        Serial.print(F(" no module answers"));
    Serial.println();
}

static void command(char c)
{
    if (c >= '1' && c <= '4')
        switchOn(c - '1', c - '1');
    else if (c == 'a')
        switchOn(0, 3);
    else if (c == 'x')
        allOff();
    else if (c == 's')
        scanWanted = true;
    else if (c == 'r')
        startRun();
}

void setup()
{
    // The flag of a watchdog reset keeps the watchdog on, at 16 ms, whatever
    // wdt_disable() does. Without a bootloader nothing else clears it.
    MCUSR = 0;
    wdt_disable();
    for (uint8_t pin : EN)
    {
        digitalWrite(pin, LOW);
        pinMode(pin, OUTPUT);
    }
    // Both go straight to the slot bus, which other Slices share.
    pinMode(INT_PIN, INPUT);
    pinMode(SYNC_PIN, INPUT);
    estop.begin();
    statusLed.begin();
    statusLed.set(bsc::StatusLed::Boot);
    Serial.begin(115200);
    Wire.begin(); // 100 kHz, the modules' limit
    Wire.setWireTimeout(I2C_TIMEOUT_US, true);
    pullUpsOff();
    bsc::bootWait(estop, 1000, nullptr); // nothing is on yet
    attachInterrupt(digitalPinToInterrupt(ESTOP_PIN), onStopChange, CHANGE);
    wdt_enable(WDTO_1S);
}

void loop()
{
    wdt_reset();
    const unsigned long now = millis();

    noInterrupts();
    const bool edge = stopEdge;
    stopEdge = false;
    interrupts();
    estop.update(edge || digitalRead(ESTOP_PIN) == LOW, now);
    const bool held = estop.asserted();
    if (held)
        allOff();
    statusLed.set(bsc::StatusLed::stateFor(held, false));

    static unsigned long lastPrint = 0, lastRx = 0;
    static bool wasHeld = true; // so that nothing sent before the start counts
    static bool flood = false;
    int n = Serial.available();
    // A full buffer may have lost an x.
    if (n >= SERIAL_RX_BUFFER_SIZE - 1)
    {
        allOff();
        flood = true;
    }
    if (n)
        lastRx = now;
    else if (now - lastRx >= RX_IDLE_MS)
        flood = false;
    // What came before the end of a stop or of a flood switches nothing on, whether it has
    // been read or not. An x among it has nothing left to do: all is off.
    if (held || wasHeld || flood)
    {
        while (n--)
            Serial.read();
    }
    else if (n)
        command(Serial.read()); // one a pass
    wasHeld = held;

    if (rounds > 0)
        readRound();

    // One line a pass, and only if it fits into the transmit buffer: printing never waits.
    if (Serial.availableForWrite() < LINE_MAX)
        return;
    if (runDone)
    {
        runDone = false;
        printRun();
    }
    else if (scanWanted)
    {
        scanWanted = false;
        printScan();
    }
    else if (now - lastPrint >= PRINT_MS)
    {
        lastPrint = now;
        printState(held);
    }
}
