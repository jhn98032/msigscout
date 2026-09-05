/**
This is a sketch to run on Arduino Uno providing test signals
for a logical analyzer.

The pins used are:

| Uno Pin    | Signal Name | Protocol                   | Decoder Settings in Software          |
| :---       | :---        | :---                       | :---                                  |
| Pin 1 (TX) | Hardware TX | UART Serial                | 115200 Baud, 8N1 (No Parity)          |
| Pin 2 (TX) | Software TX | UART Serial                | 9600 Baud, 8N1 (No Parity)            |
| Pin 3      | PWM Low     | Ordinary PWM               | ~490 Hz, 25% Duty Cycle               |
| Pin 4      | Bit-Bang    | Custom Pulse Train         | Raw Timing Analysis (50 µs pulses)    |
| Pin 5 (TX) | Error Serial| UART Serial (Error Testing)| 9600 Baud, **8E1 (Even Parity)**      |
| Pin 7      | Trigger     | Capture Sync               | Set to **Rising Edge Trigger**        |
| Pin 9      | PWM High    | High-Speed Square Wave     | **1.00 MHz**, 50% Duty Cycle          |
| Pin 10     | SPI CS      | SPI Chip Select            | Active Low                            |
| Pin 11     | SPI MOSI    | SPI Master Out             | Mode 0 (CPOL=0, CPHA=0), MSB First    |
| Pin 13     | SPI SCK     | SPI Clock                  | Synchronous Clock                     |
| Pin A4     | I2C SDA     | I2C Data                   | 7-bit Target Address: `0x50`          |
| Pin A5     | I2C SCL     | I2C Clock                  | Standard I2C                          |
| GND        | Ground      | Common Ground              | **Must connect to Analyzer Ground**   |

*/

#include <Wire.h>
#include <SPI.h>
#include <SoftwareSerial.h>

// Pin Definitions
const int TRIGGER_PIN = 7;
const int ORDINARY_PWM = 3; // Controlled by Timer 2 (~490 Hz)
const int HIGH_SPEED_PWM = 9; // Controlled by Timer 1 (1 MHz)
const int CUSTOM_PIN  = 4;
const int SPI_CS      = 10;
const int SOFT_TX_PIN = 2;
const int BIT_BANG_TX = 5;

SoftwareSerial softSerial(8, SOFT_TX_PIN); 

int errorCycle = 0; 

void setup() {
  // 1. Setup Trigger and Custom Pulse pins
  pinMode(TRIGGER_PIN, OUTPUT);
  digitalWrite(TRIGGER_PIN, LOW);
  pinMode(CUSTOM_PIN, OUTPUT);
  digitalWrite(CUSTOM_PIN, LOW);

  // 2. Setup Ordinary PWM (Pin 3)
  // Generates a standard ~490 Hz wave. Setting it to 64 gives a 25% duty cycle.
  pinMode(ORDINARY_PWM, OUTPUT);
  analogWrite(ORDINARY_PWM, 64); 

  // 3. Setup High-Speed Square Wave PWM (Pin 9)
  pinMode(HIGH_SPEED_PWM, OUTPUT);
  // Configure Timer 1 into CTC (Clear Timer on Compare Match) mode
  TCCR1A = _BV(COM1A0);             // Toggle Pin 9 automatically on match
  TCCR1B = _BV(WGM12) | _BV(CS10);  // CTC Mode, Prescaler = 1 (No clock division)
  // OCR1A = 7 means the timer counts 0,1,2,3,4,5,6,7 (8 ticks) then toggles the pin.
  // 16,000,000 Hz system clock / 8 ticks = 2,000,000 toggles/sec = 1 MHz Square Wave.
  OCR1A = 7; 

  // 4. Initialize Communications
  pinMode(BIT_BANG_TX, OUTPUT);
  digitalWrite(BIT_BANG_TX, HIGH); // Serial lines idle HIGH

  Serial.begin(115200);   
  softSerial.begin(9600); 

  SPI.begin();
  pinMode(SPI_CS, OUTPUT);
  digitalWrite(SPI_CS, HIGH);
  Wire.begin();
}

void loop() {
  // Fire the Trigger Pulse to synchronize capture start
  digitalWrite(TRIGGER_PIN, HIGH); 
  delayMicroseconds(20); 
  digitalWrite(TRIGGER_PIN, LOW);
  delayMicroseconds(100); 

  // Send baseline UART & Software Serial data
  Serial.println("UART"); 
  softSerial.print("NONE"); 
  delay(5);

  // Error Cycle Engine for the Bit-Banged 8E1 Serial (Pin 5)
  if (errorCycle == 0) {
    printSerial8E1(BIT_BANG_TX, "GOOD", 0); // Perfect packet
    errorCycle = 1;
  } 
  else if (errorCycle == 1) {
    printSerial8E1(BIT_BANG_TX, "BADP", 1); // Parity Error injected
    errorCycle = 2;
  } 
  else if (errorCycle == 2) {
    printSerial8E1(BIT_BANG_TX, "BADF", 2); // Framing Error injected
    errorCycle = 0; 
  }
  delay(5);

  // SPI Transmission
  digitalWrite(SPI_CS, LOW);
  SPI.transfer(0x55);    
  SPI.transfer(0xAA);    
  digitalWrite(SPI_CS, HIGH);
  delay(5);

  // I2C Transmission
  Wire.beginTransmission(0x50); 
  Wire.write(0xDE);             
  Wire.endTransmission();
  delay(5);

  // Custom Bit-Banged Pulse Train
  for (int i = 0; i < 4; i++) {
    digitalWrite(CUSTOM_PIN, HIGH); delayMicroseconds(50);
    digitalWrite(CUSTOM_PIN, LOW);  delayMicroseconds(50);
  }
  
  // Wait 1 second before executing the next diagnostic loop sweep
  delay(1000); 
}

// Bit-bang 8E1 transmission engine
void printSerial8E1(int pin, const char* str, int errorMode) {
  const uint16_t bitPeriod = 104; 
  while (*str) {
    char c = *str++;
    int highBitsCount = 0;

    digitalWrite(pin, LOW);
    delayMicroseconds(bitPeriod);

    for (int i = 0; i < 8; i++) {
      int bit = (c >> i) & 1;
      digitalWrite(pin, bit);
      if (bit == 1) highBitsCount++;
      delayMicroseconds(bitPeriod);
    }

    int parityBit = (highBitsCount % 2 == 0) ? 0 : 1;
    if (errorMode == 1) parityBit = !parityBit; 
    digitalWrite(pin, parityBit);
    delayMicroseconds(bitPeriod);

    int stopBit = HIGH;
    if (errorMode == 2) stopBit = LOW; 
    digitalWrite(pin, stopBit);
    delayMicroseconds(bitPeriod);

    digitalWrite(pin, HIGH); 
    delayMicroseconds(bitPeriod * 2);
  }
}




