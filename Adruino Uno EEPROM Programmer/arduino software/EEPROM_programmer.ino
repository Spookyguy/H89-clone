// -----------------------------
// Pin Definitionen
// -----------------------------
#define WE 10
#define OE 11
#define CE 12

#define SR_SER 13   // SER Eingang
#define SR_CLK A0   // SRCLK
#define SR_LATCH A1 // RCLK

#define DATA_START 2 // D0-D7 → Arduino Pins D2-D9

// -----------------------------
// Hilfsfunktionen
// -----------------------------
void setDataBusOutput() {
  for (int i = 0; i < 8; i++) pinMode(DATA_START + i, OUTPUT);
}

void setDataBusInput() {
  for (int i = 0; i < 8; i++) pinMode(DATA_START + i, INPUT);
}

void writeDataBus(uint8_t data) {
  for (int i = 0; i < 8; i++) {
    digitalWrite(DATA_START + i, (data >> i) & 1);
  }
}

uint8_t readDataBus() {
  uint8_t value = 0;
  for (int i = 0; i < 8; i++) {
    if (digitalRead(DATA_START + i)) value |= (1 << i);
  }
  return value;
}

// -----------------------------
// Adresse setzen via 2×74HC595
// -----------------------------
void setAddress(uint16_t addr) {
  digitalWrite(SR_LATCH, LOW);
  
  // High-Byte zuerst (A8-A14)
  shiftOut(SR_SER, SR_CLK, MSBFIRST, (addr >> 8) & 0x7F);
  // Low-Byte (A0-A7)
  shiftOut(SR_SER, SR_CLK, MSBFIRST, addr & 0xFF);
  
  digitalWrite(SR_LATCH, HIGH);
}

// -----------------------------
// Byte schreiben
// -----------------------------
void writeByte(uint16_t addr, uint8_t data) {
  setAddress(addr);
  setDataBusOutput();
  writeDataBus(data);

  digitalWrite(CE, LOW);
  digitalWrite(OE, HIGH);
  digitalWrite(WE, LOW);

  delayMicroseconds(5);
  digitalWrite(WE, HIGH);
  digitalWrite(CE, HIGH);

  delay(15); // sicherer Write Cycle
}

// -----------------------------
// Byte lesen
// -----------------------------
uint8_t readByte(uint16_t addr) {
  setAddress(addr);
  setDataBusInput();

  digitalWrite(CE, LOW);
  digitalWrite(OE, LOW);
  digitalWrite(WE, HIGH);

  delayMicroseconds(1);
  uint8_t data = readDataBus();

  digitalWrite(CE, HIGH);
  digitalWrite(OE, HIGH);

  return data;
}

// -----------------------------
// Setup
// -----------------------------
void setup() {
  Serial.begin(115200);

  pinMode(WE, OUTPUT);
  pinMode(OE, OUTPUT);
  pinMode(CE, OUTPUT);

  pinMode(SR_SER, OUTPUT);
  pinMode(SR_CLK, OUTPUT);
  pinMode(SR_LATCH, OUTPUT);

  setDataBusOutput();
  digitalWrite(WE, HIGH);
  digitalWrite(OE, HIGH);
  digitalWrite(CE, HIGH);

  // 74HC595 Steuerpins
  digitalWrite(SR_LATCH, LOW);
  digitalWrite(SR_CLK, LOW);

  Serial.println("READY");
}

// -----------------------------
// Loop – Protokoll: W = Write+Verify, R = Read
// -----------------------------
void loop() {
  if (!Serial.available()) return;

  char cmd = Serial.read();

  // ----------------- WRITE -----------------
  if (cmd == 'W') {
    while (Serial.available() < 4);
    uint32_t size = 0;
    size |= Serial.read();
    size |= Serial.read() << 8;
    size |= Serial.read() << 16;
    size |= Serial.read() << 24;

    for (uint32_t i = 0; i < size; i++) {
      while (!Serial.available());
      uint8_t b = Serial.read();
      writeByte(i, b);
    }

    Serial.println("WRITE_OK");

    // Verify – nur Rohdaten
    for (uint32_t i = 0; i < size; i++) {
      uint8_t b = readByte(i);
      Serial.write(b);
    }

    Serial.println("VERIFY_DONE");
  }

  // ----------------- READ -----------------
  if (cmd == 'R') {
    while (Serial.available() < 4);
    uint32_t size = 0;
    size |= Serial.read();
    size |= Serial.read() << 8;
    size |= Serial.read() << 16;
    size |= Serial.read() << 24;

    for (uint32_t i = 0; i < size; i++) {
      uint8_t b = readByte(i);
      Serial.write(b);
    }

    Serial.println("READ_DONE");
  }
}
