// Host stand-in for the Wire library, master only. A test answers the transactions.
#pragma once
#include <Arduino.h>
#include <vector>

typedef std::vector<uint8_t> HostBytes;
inline bool (*hostI2cWrite)(uint8_t address, const HostBytes &data) = nullptr; // false: no answer
inline HostBytes (*hostI2cRead)(uint8_t address, uint8_t n) = nullptr;
inline bool hostI2cStuck = false; // the bus hangs: a transaction ends by the timeout, if there is one
inline bool hostI2cHangs = false; // and there was none
inline int hostI2cTransactions = 0;

struct TwoWire
{
    unsigned long timeoutUs = 0;
    bool resets = false, flag = false, on = false;
    uint8_t to = 0;
    HostBytes data;
    size_t at = 0;
    void pullUps() { digitalWrite(SDA, HIGH), digitalWrite(SCL, HIGH); }
    void begin() { on = true, pullUps(); }
    void setWireTimeout(uint32_t us, bool reset) { timeoutUs = us, resets = reset; }
    bool getWireTimeoutFlag() { return flag; }
    void clearWireTimeoutFlag() { flag = false; }
    bool stuck()
    {
        hostI2cTransactions++;
        if (!hostI2cStuck)
            return false;
        hostI2cHangs |= !timeoutUs || !on;
        hostMs += timeoutUs / 1000;
        flag = true;
        if (resets)
            pullUps();
        return true;
    }
    void beginTransmission(uint8_t address) { to = address, data.clear(); }
    size_t write(uint8_t v) { data.push_back(v); return 1; }
    uint8_t endTransmission() { return stuck() ? 5 : hostI2cWrite(to, data) ? 0 : 2; }
    uint8_t requestFrom(uint8_t address, uint8_t n)
    {
        data.clear(), at = 0;
        if (!stuck())
            data = hostI2cRead(address, n);
        return data.size();
    }
    int read() { return at < data.size() ? data[at++] : -1; }
};
inline TwoWire Wire;
