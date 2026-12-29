/* ============================================================================
 * PROJEKT:       DCC_NeoPixel_Dekoder_12CH (ESP32)
 * POPIS:         DCC dekodér pro 12 NeoPixel pásků / 12 efektů:
 *                - Sudý OutputAddr (0, 2, 4, 6) = Rovně -> ZAP
 *                - Lichý OutputAddr (1, 3, 5, 7) = Odbočka -> VYP
 *                - 3 NMRA bloky (baseBoardAddr .. baseBoardAddr+2) = 12 pásků
 *                - Výstupy P1..P12 jsou z výroby seřazeny podle efektů 1..12
 * Autor:         Pavel Rybovič
 * ============================================================================ */

#include <NmraDcc.h>
#include <EEPROM.h>
#include "efekty.h"

#define DCC_PIN 27  // GPIO 27 (vstup z optočlenu 6N137)

// Základní DCC CV
#define CV_ACCESSORY_DECODER_ADDRESS_LSB 1   // CV1  - Adresa dekodéru LSB (výchozí 1)
#define CV_BRIGHTNESS                    3   // CV3  - Globální jas pásků (1..255, výchozí 80)
#define CV_VERSION_ID                    7   // CV7  - Verze dekodéru (12)
#define CV_MANUFACTURER_ID               8   // CV8  - ID Výrobce (zápis 8 nebo 33 = tovární reset)
#define CV_ACCESSORY_DECODER_ADDRESS_MSB 9   // CV9  - Adresa dekodéru MSB
#define CV_29_CONFIG                     29  // CV29 - Konfigurace dekodéru

// Konfigurace kanálů (12 pásků, pro každý pásek 4 CV registry: CV35 až CV82)
#define CV_CHANNEL_START 35

// Adresy v EEPROM (posunuto na 700+, aby nekolidovaly s CV knihovny NmraDcc)
#define EEPROM_SIZE               1024
#define EEPROM_MAGIC_ADDRESS      700
#define EEPROM_MAGIC_VALUE        0xC2
#define EEPROM_STRIP_STATE_ADDR   701  // 2 bajty (16 bitů) pro stav 12 pásků
#define BUILD_SIGNATURE_ADDR      900

NmraDcc Dcc;
bool stripEnabled[NEO_STRIP_COUNT] = {false};

// =============================================================
// UKLÁDÁNÍ A OBNOVA STAVU ZAPNUTÍ 12 PÁSKŮ V EEPROM
// =============================================================
void saveStripStatesToEEPROM() {
  uint16_t stateWord = 0;
  for (uint8_t i = 0; i < NEO_STRIP_COUNT; i++) {
    if (stripEnabled[i]) stateWord |= ((uint16_t)1 << i);
  }
  uint8_t lowB  = lowByte(stateWord);
  uint8_t highB = highByte(stateWord);

  if (EEPROM.read(EEPROM_STRIP_STATE_ADDR) != lowB ||
      EEPROM.read(EEPROM_STRIP_STATE_ADDR + 1) != highB) {
    EEPROM.write(EEPROM_STRIP_STATE_ADDR, lowB);
    EEPROM.write(EEPROM_STRIP_STATE_ADDR + 1, highB);
    EEPROM.commit();
  }
}

void loadStripStatesFromEEPROM() {
  uint16_t stateWord = EEPROM.read(EEPROM_STRIP_STATE_ADDR) |
                       ((uint16_t)EEPROM.read(EEPROM_STRIP_STATE_ADDR + 1) << 8);
  for (uint8_t i = 0; i < NEO_STRIP_COUNT; i++) {
    stripEnabled[i] = (stateWord & ((uint16_t)1 << i)) != 0;
  }
}

// =============================================================
// TOVÁRNÍ NASTAVENÍ CV (SEŘAZENO PŘESNĚ PODLE CASE 1..12)
// =============================================================
void setFactoryCV(uint16_t cv, uint8_t value) {
  Dcc.setCV(cv, value);
}

void initializeFactoryEEPROM() {
  if (EEPROM.read(EEPROM_MAGIC_ADDRESS) == EEPROM_MAGIC_VALUE) return;

  setFactoryCV(CV_ACCESSORY_DECODER_ADDRESS_LSB, 1);    // Výchozí adresa 1 (3 bloky = výhybky 1..12)
  setFactoryCV(CV_BRIGHTNESS,                    80);   // Výchozí jas (1..255)
  setFactoryCV(CV_VERSION_ID,                    12);   // Verze 12 kanálů / 12 efektů
  setFactoryCV(CV_MANUFACTURER_ID,               13);
  setFactoryCV(CV_ACCESSORY_DECODER_ADDRESS_MSB, 0);
  setFactoryCV(CV_29_CONFIG,                     0x80);

  // Výchozí nastavení pro 12 pásků: {počet LED, typ efektu (1..12), rychlost %, interval %}
  const uint8_t defaults[NEO_STRIP_COUNT][4] = {
    {8, NEO_FX_NEON,          100, 100}, // P1  (GPIO 16) -> Efekt 1: Kanceláře (NEON)
    {4, NEO_FX_STATION_HALL,  100, 100}, // P2  (GPIO 17) -> Efekt 2: Nádražní hala (HALA)
    {6, NEO_FX_WORKSHOP,      100, 100}, // P3  (GPIO 25) -> Efekt 3: Dílna (DILNA)
    {3, NEO_FX_WELDING,       100, 100}, // P4  (GPIO 26) -> Efekt 4: Svařovna CO2 (SVAR)
    {3, NEO_FX_FIRE,          100, 100}, // P5  (GPIO 13) -> Efekt 5: Oheň (OHEN)
    {6, NEO_FX_ROADWORK,      100, 100}, // P6  (GPIO 14) -> Efekt 6: Silničáři / maják (MAJAK)
    {6, NEO_FX_LUNA,          100, 100}, // P7  (GPIO 18) -> Efekt 7: Lunapark (LUNA)
    {5, NEO_FX_HOUSE,         100, 100}, // P8  (GPIO 19) -> Efekt 8: Rodinný dům (OKNA)
    {4, NEO_FX_ENGINE_SHED,   100, 100}, // P9  (GPIO 21) -> Efekt 9: Výtopna / depo (DEPO)
    {5, NEO_FX_PLATFORM,      100, 100}, // P10 (GPIO 22) -> Efekt 10: Nástupiště / podchod (NASTUP)
    {4, NEO_FX_WAREHOUSE_NEW, 100, 100}, // P11 (GPIO 32) -> Efekt 11: Skladiště – nové LED (SKLAD_N)
    {4, NEO_FX_WAREHOUSE_OLD, 100, 100}  // P12 (GPIO 33) -> Efekt 12: Skladiště – staré výbojky (SKLAD_S)
  };

  for (uint8_t ch = 0; ch < NEO_STRIP_COUNT; ch++) {
    uint16_t base = CV_CHANNEL_START + (ch * 4);
    setFactoryCV(base + 0, defaults[ch][0]);
    setFactoryCV(base + 1, defaults[ch][1]);
    setFactoryCV(base + 2, defaults[ch][2]);
    setFactoryCV(base + 3, defaults[ch][3]);
  }

  EEPROM.write(EEPROM_MAGIC_ADDRESS, EEPROM_MAGIC_VALUE);
  EEPROM.commit();
}

void forceFactoryReset() {
  EEPROM.write(EEPROM_MAGIC_ADDRESS, 0x00);
  EEPROM.write(EEPROM_STRIP_STATE_ADDR, 0x00);
  EEPROM.write(EEPROM_STRIP_STATE_ADDR + 1, 0x00);
  EEPROM.commit();
  initializeFactoryEEPROM();
}

bool isFreshUpload() {
  const char buildTime[] = __DATE__ " " __TIME__;
  bool mismatch = false;
  for (uint8_t i = 0; i < sizeof(buildTime); i++) {
    if (EEPROM.read(BUILD_SIGNATURE_ADDR + i) != buildTime[i]) {
      mismatch = true;
      break;
    }
  }
  if (mismatch) {
    for (uint8_t i = 0; i < sizeof(buildTime); i++) {
      EEPROM.write(BUILD_SIGNATURE_ADDR + i, buildTime[i]);
    }
    EEPROM.commit();
    return true;
  }
  return false;
}

// =============================================================
// NAČTENÍ KONFIGURACE Z CV DO KNIHOVNY EFEKTŮ
// =============================================================
void applyAllCVsToEffects() {
  uint8_t br = Dcc.getCV(CV_BRIGHTNESS);
  if (br == 0) br = 80;
  efektyNastavJas(br);

  for (uint8_t ch = 0; ch < NEO_STRIP_COUNT; ch++) {
    uint16_t base   = CV_CHANNEL_START + (ch * 4);
    uint8_t count   = Dcc.getCV(base + 0);
    uint8_t fx      = Dcc.getCV(base + 1);
    uint8_t speed   = Dcc.getCV(base + 2);
    uint8_t intervl = Dcc.getCV(base + 3);

    if (count > MAX_LEDS_PER_STRIP) count = MAX_LEDS_PER_STRIP;
    if (fx >= NEO_FX_COUNT) fx = NEO_FX_OFF;
    if (speed < 10) speed = 10;
    if (intervl < 10) intervl = 10;

    efektyNastavPocetLed(ch, count);
    efektyNastavEfekt(ch, (NeoFx_t)fx);
    efektyNastavRychlost(ch, speed);
    efektyNastavInterval(ch, intervl);
  }
}

// =============================================================
// CALLBACK PŘI ZMĚNĚ CV Z CENTRÁLY
// =============================================================
void notifyCVChange(uint16_t CV, uint8_t Value) {
  Serial.print("* CV ");
  Serial.print(CV);
  Serial.print(" = ");
  Serial.println(Value);

  if ((CV == 10 && Value == 33) || (CV == CV_MANUFACTURER_ID && (Value == 8 || Value == 33))) {
    Serial.println("-> Tovarni reset!");
    forceFactoryReset();
    applyAllCVsToEffects();
    for (uint8_t ch = 0; ch < NEO_STRIP_COUNT; ch++) {
      stripEnabled[ch] = false;
      efektyNastavStav(ch, false);
    }
    return;
  }

  if (CV == CV_ACCESSORY_DECODER_ADDRESS_LSB || CV == CV_ACCESSORY_DECODER_ADDRESS_MSB) {
    Dcc.setCV(CV, Value);
    Serial.print("-> Nova zakladni adresa (Dcc.getAddr()): ");
    Serial.println(Dcc.getAddr());
    return;
  }

  if (CV == CV_BRIGHTNESS) {
    efektyNastavJas(Value > 0 ? Value : 1);
    return;
  }

  if (CV >= CV_CHANNEL_START && CV < (CV_CHANNEL_START + NEO_STRIP_COUNT * 4)) {
    uint16_t offset = CV - CV_CHANNEL_START;
    uint8_t ch      = offset / 4;
    uint8_t param   = offset % 4;

    if (param == 0) {
      efektyNastavPocetLed(ch, min<uint8_t>(Value, MAX_LEDS_PER_STRIP));
    } else if (param == 1) {
      if (Value < NEO_FX_COUNT) efektyNastavEfekt(ch, (NeoFx_t)Value);
    } else if (param == 2) {
      efektyNastavRychlost(ch, max<uint8_t>(10, Value));
    } else if (param == 3) {
      efektyNastavInterval(ch, max<uint8_t>(10, Value));
    }
  }
}

// =============================================================
// NMRA DCC CALLBACK (3 BLOKY PO 4 VÝSTUPECH = 12 PÁSKŮ)
// =============================================================
void notifyDccAccState(uint16_t Addr, uint16_t BoardAddr, uint8_t OutputAddr, uint8_t State) {
  uint16_t baseBoardAddr = Dcc.getAddr();

  if (BoardAddr >= baseBoardAddr && BoardAddr < (baseBoardAddr + 3)) {
    uint8_t blockIndex  = BoardAddr - baseBoardAddr;      // 0, 1 nebo 2
    uint8_t localOutput = OutputAddr / 2;                 // 0..3
    uint8_t stripIdx    = (blockIndex * 4) + localOutput; // 0..11
    bool turnOn         = ((OutputAddr % 2) == 0);        // sudý = Rovně (ZAP), lichý = Odbočka (VYP)

    if (stripIdx < NEO_STRIP_COUNT && State != 0) {
      if (stripEnabled[stripIdx] != turnOn) {
        stripEnabled[stripIdx] = turnOn;
        efektyNastavStav(stripIdx, turnOn);
        saveStripStatesToEEPROM();
      }

      Serial.print("* Pasek P");
      Serial.print(stripIdx + 1);
      Serial.print(" (BoardAddr=");
      Serial.print(BoardAddr);
      Serial.print(", OutputAddr=");
      Serial.print(OutputAddr);
      Serial.print(") -> ");
      Serial.println(turnOn ? "ZAP (Rovne)" : "VYP (Odbocka)");
    }
  }
}

// =============================================================
// SETUP & LOOP
// =============================================================
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\nDCC NeoPixel Dekoder (ESP32) - 12 pasku / 12 efektu");

  if (!EEPROM.begin(EEPROM_SIZE)) {
    Serial.println("CHYBA: Nepodarilo se inicializovat EEPROM!");
  }

  efektyInit(80);

  Dcc.pin(digitalPinToInterrupt(DCC_PIN), DCC_PIN, 0);
  Dcc.init(MAN_ID_DIY, 12, FLAGS_DCC_ACCESSORY_DECODER, 0);

if (isFreshUpload()) {
forceFactoryReset();
applyAllCVsToEffects();
for (uint8_t ch = 0; ch < NEO_STRIP_COUNT; ch++) {
stripEnabled[ch] = false;
efektyNastavStav(ch, false);
}
} else {
initializeFactoryEEPROM();
applyAllCVsToEffects();
loadStripStatesFromEEPROM();
for (uint8_t ch = 0; ch < NEO_STRIP_COUNT; ch++) {
efektyNastavStav(ch, stripEnabled[ch]);
}
}
Serial.print("Zakladni adresa (BoardAddr): ");
Serial.println(Dcc.getAddr());
}
void loop() {
Dcc.process();
efektyUpdate();
}
