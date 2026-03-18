#include "CS1238.h"

#define CS1238_REG_CONFIG 0x00

CS1238::CS1238(byte dataPin, byte clockPin)
{
    _dataPin = dataPin;
    _clockPin = clockPin;

    _offset = 0;
    _scale = 1.0;

    _configReg = 0x0C;

    _emaAlpha = 0.1;
    _emaValue = 0;
    _emaInitialized = false;
}

void CS1238::begin()
{
    pinMode(_dataPin, INPUT);
    pinMode(_clockPin, OUTPUT);

    digitalWrite(_clockPin, LOW);
}

bool CS1238::isReady()
{
    return digitalRead(_dataPin) == LOW;
}

bool CS1238::waitReady(unsigned long timeout)
{
    unsigned long start = millis();

    while(!isReady())
    {
        if(millis() - start > timeout)
        return false;
    }

    return true;
}

long CS1238::readRaw()
{
    waitReady();

    long value = 0;

    for(byte i=0;i<24;i++)
    {
        digitalWrite(_clockPin,HIGH);

        value <<=1;

        digitalWrite(_clockPin,LOW);

        if(digitalRead(_dataPin))
        value++;
    }

    if(value & 0x800000)
    value |= ~0xFFFFFF;

    return value;
}

bool CS1238::readNonBlocking(long &value)
{
    if(!isReady())
    return false;

    value = readRaw();

    return true;
}

long CS1238::readAverage(byte times)
{
    long sum = 0;

    for(byte i=0;i<times;i++)
    sum += readRaw();

    return sum / times;
}

long CS1238::readMedian(byte times)
{
    if(times > 15) times = 15;

    long buffer[15];

    for(byte i=0;i<times;i++)
    buffer[i] = readRaw();

    for(byte i=0;i<times-1;i++)
    for(byte j=i+1;j<times;j++)
    if(buffer[j] < buffer[i])
    {
        long t = buffer[i];
        buffer[i] = buffer[j];
        buffer[j] = t;
    }

    return buffer[times/2];
}

long CS1238::readFiltered(byte times)
{
    long sum = 0;

    for(byte i=0;i<times;i++)
    sum += readMedian(5);

    return sum / times;
}

float CS1238::readEMA()
{
    long raw = readRaw();

    if(!_emaInitialized)
    {
        _emaValue = raw;
        _emaInitialized = true;
        return _emaValue;
    }

    _emaValue = (_emaAlpha * raw) + ((1.0 - _emaAlpha) * _emaValue);

    return _emaValue;
}

void CS1238::tare(byte times)
{
    _offset = readAverage(times);
}

void CS1238::autoTare()
{
    long current = readAverage(5);

    long diff = abs(current - _offset);

    if(diff < 50)
    {
        _offset = (_offset * 0.99) + (current * 0.01);
    }
}

void CS1238::setScale(float scale)
{
    _scale = scale;
}

float CS1238::getUnits(byte times)
{
    long value = readAverage(times);

    return (value - _offset) / _scale;
}

void CS1238::powerDown()
{
    digitalWrite(_clockPin,HIGH);
    delayMicroseconds(100);
}

void CS1238::powerUp()
{
    digitalWrite(_clockPin,LOW);
}

void CS1238::sendBit(bool bit)
{
    pinMode(_dataPin,OUTPUT);

    digitalWrite(_dataPin,bit);

    digitalWrite(_clockPin,HIGH);
    delayMicroseconds(1);

    digitalWrite(_clockPin,LOW);
    delayMicroseconds(1);

    pinMode(_dataPin,INPUT);
}

bool CS1238::readBit()
{
    digitalWrite(_clockPin,HIGH);
    delayMicroseconds(1);

    bool bit = digitalRead(_dataPin);

    digitalWrite(_clockPin,LOW);
    delayMicroseconds(1);

    return bit;
}

void CS1238::enterCommandMode()
{
    readRaw();

    for(byte i=0;i<3;i++)
    {
        digitalWrite(_clockPin,HIGH);
        delayMicroseconds(1);
        digitalWrite(_clockPin,LOW);
    }
}

byte CS1238::readRegister(byte reg)
{
    enterCommandMode();

    byte value = 0;

    for(byte i=0;i<8;i++)
    {
        bool bit = (reg >> (7-i)) & 1;
        sendBit(bit);
    }

    for(byte i=0;i<8;i++)
    {
        value <<=1;

        if(readBit())
        value++;
    }

    return value;
}

void CS1238::writeRegister(byte reg, byte value)
{
    enterCommandMode();

    reg |= 0x40;

    for(byte i=0;i<8;i++)
    {
        bool bit = (reg >> (7-i)) & 1;
        sendBit(bit);
    }

    for(byte i=0;i<8;i++)
    {
        bool bit = (value >> (7-i)) & 1;
        sendBit(bit);
    }

    _configReg = value;
}

void CS1238::setGain(byte gain)
{
    _configReg &= ~(0b11 << 4);

    _configReg |= (gain << 4);

    writeRegister(CS1238_REG_CONFIG,_configReg);
}

void CS1238::setChannel(byte channel)
{
    _configReg &= ~(0b11 << 6);

    _configReg |= (channel << 6);

    writeRegister(CS1238_REG_CONFIG,_configReg);
}

void CS1238::setSampleRate(byte rate)
{
    if(rate > 3) rate = 3;

    // limpiar bits RATE
    _configReg &= ~(0b11 << 2);

    // escribir nuevos bits
    _configReg |= (rate << 2);

    writeRegister(CS1238_REG_CONFIG, _configReg);
}
long CS1238::getInternalOffset() {
    byte originalConfig = _configReg; // Guardamos config actual
    selectInternalShort();            // Ponemos entradas en corto
    delay(100);                       // Esperamos a que el ADC se estabilice
    
    long noiseBase = readAverage(20); // Medimos el ruido base
    
    writeRegister(CS1238_REG_CONFIG, originalConfig); // Restauramos
    return noiseBase;
}