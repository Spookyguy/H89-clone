// ===== Datenbus =====
#define DATA_PORT PORTA
#define DATA_DDR  DDRA

// ===== Adressbus =====
#define ADDR_LOW_PIN  PINC   // A0–A7
#define ADDR_HIGH_PIN PINL   // A8–A15

// ===== Steuerleitungen =====
const int PIN_MREQ = 46;
const int PIN_RD   = 47;

// Einfaches Test-ROM
uint8_t rom[4] = {
  0x00, // NOP
  0x00, // NOP
  0x00, // NOP
  0x76  // HLT
};

uint8_t rom2[7] = {
  0x06, // LD B, n
  0xFF, // n = 255
  0x00, // NOP
  0x05, // DEC B
  0x20, // JR NZ
  0xFC, // Offset = -3 (zurück zu NOP)
  0x76  // HLT
};

bool halted = false;

void setup() {
  Serial.begin(115200);

  // Datenbus initial High-Z
  DATA_DDR = 0x00;

  // Adressbus immer Input
  DDRC = 0x00; // A0–A7
  DDRL = 0x00; // A8–A15

  pinMode(PIN_MREQ, INPUT);
  pinMode(PIN_RD, INPUT);

  Serial.println("Z80 ROM-Emulator mit Adressbus-Logging gestartet");
}

void loop() {
  
  if (digitalRead(PIN_MREQ) == LOW && digitalRead(PIN_RD) == LOW) {
//    Serial.println("=============== Read cycle started ================");
    // Adresse lesen
    uint16_t address = ((uint16_t)ADDR_HIGH_PIN << 8) | (uint16_t)ADDR_LOW_PIN;

    uint8_t data = 0xFF; // Default (offener Bus)

    if (address < 4) {
      data = rom[address];
    } else {
      data = 0x00;
    }

    // Daten auf Bus legen
    DATA_PORT = data;
    DATA_DDR  = 0xFF;

    // Logging
    Serial.print("CPU requests address=0x");
    Serial.print(address, HEX);
    Serial.print("  data=0x");
    Serial.print(data, HEX);
    Serial.println();

    // Warten, bis Read-Zyklus vorbei ist
    while (digitalRead(PIN_RD) == LOW) {
      // nichts
    }

    //Serial.println("=============== Read cycle finished ================");

    // Bus freigeben
    DATA_DDR = 0x00;

    
  }
}
