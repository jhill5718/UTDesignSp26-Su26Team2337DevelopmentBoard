#include <SPI.h>
#include <Wire.h>

// ============================================
// DAC8550 PIN SETTINGS
// Jumper these to bypass the input-only GPIOs:
// GPIO23 -> DAC SCLK
// GPIO18 -> DAC DIN
// GPIO22 -> DAC SYNC
// ============================================
#define DAC_SCLK  23
#define DAC_SYNC  22
#define DAC_DIN   18

// ============================================
// ADS1114 PIN SETTINGS
// GPIO13 -> SDA
// GPIO33 -> SCL
// GPIO32 -> ADDR
//
// For this test:
// DAC VOUT -> ADS1114 AIN0
// ============================================
#define I2C_SDA       13
#define I2C_SCL       33
#define ADS_ADDR_PIN   32
#define ADS1114_ADDR   0x48

#define ADS_REG_CONVERSION  0x00
#define ADS_REG_CONFIG      0x01


// ============================================
// WRITE A 16-BIT VALUE TO THE DAC8550
// Sends 24 bits total:
// [8 control bits] [16 data bits]
// ============================================
void writeDAC(uint16_t value) {
  SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE1));

  digitalWrite(DAC_SYNC, LOW);

  SPI.transfer(0x00);           // Control byte
  SPI.transfer(value >> 8);     // Data bits 15:8
  SPI.transfer(value & 0xFF);   // Data bits 7:0

  digitalWrite(DAC_SYNC, HIGH);

  SPI.endTransaction();
}


// ============================================
// WRITE A 16-BIT ADS1114 REGISTER
// ============================================
bool writeADCRegister(uint8_t reg, uint16_t value) {
  Wire.beginTransmission(ADS1114_ADDR);
  Wire.write(reg);
  Wire.write(value >> 8);
  Wire.write(value & 0xFF);

  return Wire.endTransmission() == 0;
}


// ============================================
// READ ADS1114 CONVERSION REGISTER
// ============================================
bool readADC(int16_t &value) {
  // Select conversion register
  Wire.beginTransmission(ADS1114_ADDR);
  Wire.write(ADS_REG_CONVERSION);

  if (Wire.endTransmission() != 0) {
    return false;
  }

  // Read MSB + LSB
  uint8_t bytesReceived = Wire.requestFrom(
    (uint8_t)ADS1114_ADDR,
    (uint8_t)2
  );

  if (bytesReceived != 2) {
    return false;
  }

  uint8_t msb = Wire.read();
  uint8_t lsb = Wire.read();

  value = (int16_t)((msb << 8) | lsb);

  return true;
}


// ============================================
// SETUP
// ============================================
void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("================================");
  Serial.println("DAC8550 -> ADS1114 TEST");
  Serial.println("================================");

  // ---------- DAC SETUP ----------
  pinMode(DAC_SYNC, OUTPUT);
  digitalWrite(DAC_SYNC, HIGH);

  SPI.begin(DAC_SCLK, -1, DAC_DIN, -1);

  Serial.println("DAC SPI initialized");

  // ---------- ADC ADDRESS ----------
  // GPIO32 LOW -> ADS1114 address 0x48
  pinMode(ADS_ADDR_PIN, OUTPUT);
  digitalWrite(ADS_ADDR_PIN, LOW);

  delay(10);

  // ---------- ADC I2C SETUP ----------
  Wire.begin(I2C_SDA, I2C_SCL);

  // Optional slower speed while debugging
  Wire.setClock(100000);

  Serial.println("ADC I2C initialized");

  // ADS1114 configuration:
  //
  // OS       = 0  Continuous conversion
  // MUX      = 100 AIN0 relative to GND
  // PGA      = 001 +/-4.096V
  // MODE     = 0  Continuous
  // DR       = 100 128 SPS
  // COMP     = 11  Comparator disabled
  //
  // 0x4283
  if (writeADCRegister(ADS_REG_CONFIG, 0x4283)) {
    Serial.println("ADS1114 configured successfully");
  } else {
    Serial.println("ERROR: Could not configure ADS1114!");
    Serial.println("Check SDA, SCL, ADDR, power, and GND.");
  }

  // Start DAC at zero
  writeDAC(0);

  delay(500);
}


// ============================================
// MAIN TEST LOOP
// ============================================
void loop() {

  // Test several DAC levels
  uint16_t dacLevels[] = {
    0,
    8192,
    16384,
    24576,
    32768,
    40960,
    49152,
    57344,
    65535
  };

  int numberOfLevels =
    sizeof(dacLevels) / sizeof(dacLevels[0]);

  for (int i = 0; i < numberOfLevels; i++) {

    uint16_t dacValue = dacLevels[i];

    // Send value to DAC
    writeDAC(dacValue);

    // Give DAC output and ADC conversion time to settle
    delay(100);

    // Read ADC
    int16_t adcValue;

    bool success = readADC(adcValue);

    // Print results
    Serial.print("DAC: ");
    Serial.print(dacValue);

    Serial.print(" | ADC: ");

    if (success) {
      Serial.println(adcValue);
    } else {
      Serial.println("READ ERROR");
    }

    delay(1000);
  }

  Serial.println("--------------------------------");
}