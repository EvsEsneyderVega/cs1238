#ifndef CS1238_H
#define CS1238_H

#include <Arduino.h>

class CS1238
{

public:
    // --- Constantes de Configuración ---
    static const byte GAIN_1   = 0x00;
    static const byte GAIN_2   = 0x01;
    static const byte GAIN_64  = 0x02;
    static const byte GAIN_128 = 0x03;

    static const byte CH_A     = 0x00;
    static const byte CH_B     = 0x01;
    static const byte CH_TEMP  = 0x02;
    static const byte CH_SHORT = 0x03;

    static const byte RATE_10HZ  = 0x00;
    static const byte RATE_40HZ  = 0x01;
    static const byte RATE_640HZ = 0x02;
    static const byte RATE_1200HZ = 0x03;

    // --- Métodos de Conveniencia (Wrappers) ---
    
    // Ganancia
    void setGain1()   { setGain(GAIN_1);   }
    void setGain2()   { setGain(GAIN_2);   }
    void setGain64()  { setGain(GAIN_64);  }
    void setGain128() { setGain(GAIN_128); }

    // Canales
    void selectChannelA()     { setChannel(CH_A);     }
    void selectChannelB()     { setChannel(CH_B);     }
    void selectChannelTemp()  { setChannel(CH_TEMP);  }
    void selectChannelShort() { setChannel(CH_SHORT); }

    // Sample Rate (SPS)
    void setRate10Hz()   { setSampleRate(RATE_10HZ);   }
    void setRate40Hz()   { setSampleRate(RATE_40HZ);   }
    void setRate640Hz()  { setSampleRate(RATE_640HZ);  }
    void setRate1200Hz() { setSampleRate(RATE_1200HZ); }

    CS1238(byte dataPin, byte clockPin);

    void begin();

    bool isReady();
    bool waitReady(unsigned long timeout = 1000);

    long readRaw();
    bool readNonBlocking(long &value);

    long readAverage(byte times = 10);
    long readMedian(byte times = 7);
    long readFiltered(byte times = 10);
    long getInternalOffset();
    
    float readEMA();

    void tare(byte times = 10);
    void autoTare();

    void setScale(float scale);
    float getUnits(byte times = 10);

    void powerDown();
    void powerUp();

    void setGain(byte gain);
    void setChannel(byte channel);
    void setSampleRate(byte rate);

    byte readRegister(byte reg);
    void writeRegister(byte reg, byte value);

private:

    byte _dataPin;
    byte _clockPin;

    long _offset;
    float _scale;

    byte _configReg;

    float _emaAlpha;
    float _emaValue;
    bool _emaInitialized;

    void sendBit(bool bit);
    bool readBit();
    void enterCommandMode();

};

#endif