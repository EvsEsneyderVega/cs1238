#include "<CS1238.h>"

CS1238 adc(A0,A1);

void setup()
{
Serial.begin(115200);

adc.begin();

adc.setScale(2280);

adc.tare();
}

void loop()
{

long value;

if(adc.readNonBlocking(value))
{
   
    Serial.println(value);
}

}