// ===== Datenbus =====
#define DATA_PORT PORTA
#define DATA_DDR  DDRA

// ===== Adressbus =====
#define ADDR_LOW_PIN  PINC   // A0–A7
#define ADDR_HIGH_PIN PINL   // A8–A15

// ===== Steuerleitungen =====
const int PIN_MREQ = 46;
const int PIN_RD   = 47;

void setup() {
  Serial.begin(115200);

  // Datenbus initial High-Z
  DATA_DDR = 0x00;

  // Adressbus immer Input
  DDRC = 0x00; // A0–A7
  DDRL = 0x00; // A8–A15

  pinMode(PIN_MREQ, INPUT);
  pinMode(PIN_RD, INPUT);

  Serial.println("Setting databus to 0h00 (NOP)");
}

void loop() {
  DATA_PORT = 0x00;
  DATA_DDR  = 0xFF;
}
