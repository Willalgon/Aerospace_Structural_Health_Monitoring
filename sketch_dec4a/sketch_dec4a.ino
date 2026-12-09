#include <Wire.h>

#define ADXL345_ADDR 0x53 // Dirección I2C del sensor

void setup() {
  Serial.begin(115200);
  Wire.begin();
  
  // Encender el ADXL345 (poner registro Power Control 0x2D a 8)
  Wire.beginTransmission(ADXL345_ADDR);
  Wire.write(0x2D);
  Wire.write(8);
  Wire.endTransmission();
}

void loop() {
  // Solicitar 6 bytes de datos a partir del registro DATAX0 (0x32)
  Wire.beginTransmission(ADXL345_ADDR);
  Wire.write(0x32);
  Wire.endTransmission(false);
  Wire.requestFrom(ADXL345_ADDR, 6, true);

  if (Wire.available() == 6) {
    int16_t rawX = Wire.read() | (Wire.read() << 8);
    int16_t rawY = Wire.read() | (Wire.read() << 8);
    int16_t rawZ = Wire.read() | (Wire.read() << 8);

    // Convertir datos crudos a aceleración en 'g'
    float accX = rawX * 0.0039;
    float accY = rawY * 0.0039;
    float accZ = rawZ * 0.0039;

    // Imprimir por el puerto serie: Tiempo_ms, AccX, AccY, AccZ
    Serial.print(millis());
    Serial.print(",");
    Serial.print(accX, 4);
    Serial.print(",");
    Serial.print(accY, 4);
    Serial.print(",");
    Serial.println(accZ, 4);
  }
  delay(10); // Muestreo a ~100 Hz
}