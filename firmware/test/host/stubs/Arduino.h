// Host stand-in for the Arduino core: the calls the firmware makes, no more.
// A test sets the pins and the clock and reads what the firmware printed.
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string>

#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define CHANGE 1
#define HEX 16
enum { SDA = 18, SCL = 19 };

// millis() returns hostMs and then adds hostMsStep, so a wait loop can end.
inline unsigned long hostMs = 0;
inline unsigned long hostMsStep = 0;
inline int hostLevel[22]; // what digitalRead sees, and the last digitalWrite to an output
// The last pinMode, -1 before the first.
inline int hostMode[22] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
                           -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};
inline int hostWritten[22]; // the last digitalWrite: on an input it is the pull-up
inline void (*hostOnRead)() = nullptr;
inline void (*hostBeforePin)(uint8_t pin, int level) = nullptr;
inline void (*hostOnMode)(uint8_t pin, int mode) = nullptr;
inline void (*hostIsr)() = nullptr; // of attachInterrupt()
inline int hostIsrPin = -1, hostIsrMode = -1;
inline bool hostMasked = false, hostIsrPending = false;
// A change of the pin that has the interrupt.
inline void hostEdge()
{
    if (hostMasked)
        hostIsrPending = true;
    else if (hostIsr)
        hostIsr();
}

inline unsigned long millis() { const unsigned long t = hostMs; hostMs += hostMsStep; return t; }
inline void noInterrupts() { hostMasked = true; }
inline void interrupts()
{
    hostMasked = false;
    if (hostIsrPending)
    {
        hostIsrPending = false;
        hostEdge();
    }
}
#define digitalPinToInterrupt(pin) (pin)
inline void attachInterrupt(uint8_t pin, void (*isr)(), int mode)
{
    hostIsrPin = pin;
    hostIsrMode = mode;
    hostIsr = isr;
}
inline void pinMode(uint8_t pin, uint8_t mode)
{
    if (hostOnMode)
        hostOnMode(pin, mode);
    hostMode[pin] = mode;
    if (mode == OUTPUT)
        hostLevel[pin] = hostWritten[pin];
}
inline int digitalRead(uint8_t pin)
{
    if (hostOnRead)
        hostOnRead();
    return hostLevel[pin];
}
inline void digitalWrite(uint8_t pin, uint8_t level)
{
    if (hostBeforePin)
        hostBeforePin(pin, level);
    hostWritten[pin] = level;
    if (hostMode[pin] == OUTPUT)
        hostLevel[pin] = level;
}

#define F(s) (s)

#define SERIAL_RX_BUFFER_SIZE 64 // holds 63 bytes; `in` is not limited
class HardwareSerial
{
public:
    std::string in, out;
    unsigned long baud = 0;
    int room = 159; // what availableForWrite() says
    void begin(unsigned long b) { baud = b; }
    // A byte can come right after the firmware asked for one: this may add it.
    void (*onAvailable)() = nullptr;
    int available()
    {
        const int n = (int)in.size();
        if (onAvailable)
            onAvailable();
        return n;
    }
    int read()
    {
        if (in.empty())
            return -1;
        const int c = (unsigned char)in[0];
        in.erase(0, 1);
        return c;
    }
    int availableForWrite() { return room; }
    void print(const char *s) { out += s; }
    void print(char c) { out += c; }
    void print(int v) { out += std::to_string(v); }
    void print(int v, int base) { print(v, base == HEX ? "%X" : "%d"); }
    void print(double v, int digits)
    {
        char b[48];
        snprintf(b, sizeof b, "%.*f", digits, v);
        out += b;
    }
    void println() { out += "\r\n"; }
    void println(const char *s) { out += s, println(); }

private:
    void print(int v, const char *format)
    {
        char b[24];
        snprintf(b, sizeof b, format, v);
        out += b;
    }
};
inline HardwareSerial Serial;
