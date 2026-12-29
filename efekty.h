#pragma once
#include <Arduino.h>
#include <Adafruit_NeoPixel.h>

#define NEO_STRIP_COUNT    12
#define MAX_LEDS_PER_STRIP 16

// 12 bezpečných GPIO pinů ESP32 (seřazeno podle efektů 1..12)
#define PIN_STRIP_0  16  // P1  -> Efekt 1: Kanceláře (NEON)
#define PIN_STRIP_1  17  // P2  -> Efekt 2: Nádražní hala (HALA)
#define PIN_STRIP_2  25  // P3  -> Efekt 3: Dílna (DILNA)
#define PIN_STRIP_3  26  // P4  -> Efekt 4: Svařovna CO2 (SVAR)
#define PIN_STRIP_4  13  // P5  -> Efekt 5: Oheň (OHEN)
#define PIN_STRIP_5  14  // P6  -> Efekt 6: Silničáři / maják (MAJAK)
#define PIN_STRIP_6  18  // P7  -> Efekt 7: Lunapark (LUNA)
#define PIN_STRIP_7  19  // P8  -> Efekt 8: Rodinný dům (OKNA)
#define PIN_STRIP_8  21  // P9  -> Efekt 9: Výtopna / depo (DEPO)
#define PIN_STRIP_9  22  // P10 -> Efekt 10: Nástupiště / podchod (NASTUP)
#define PIN_STRIP_10 32  // P11 -> Efekt 11: Skladiště – nové LED (SKLAD_N)
#define PIN_STRIP_11 33  // P12 -> Efekt 12: Skladiště – staré výbojky (SKLAD_S)

enum NeoFx_t {
  NEO_FX_OFF = 0,
  NEO_FX_NEON = 1,          // 1: Kanceláře
  NEO_FX_STATION_HALL = 2,  // 2: Nádražní hala / čekárna
  NEO_FX_WORKSHOP = 3,      // 3: Dílna (výbojky po dvojicích)
  NEO_FX_WELDING = 4,       // 4: CO2 svařování
  NEO_FX_FIRE = 5,          // 5: Oheň
  NEO_FX_ROADWORK = 6,      // 6: Silničáři / maják
  NEO_FX_LUNA = 7,          // 7: Lunapark
  NEO_FX_HOUSE = 8,         // 8: Rodinný dům (okna)
  NEO_FX_ENGINE_SHED = 9,   // 9: Výtopna / depo
  NEO_FX_PLATFORM = 10,     // 10: Nástupiště / podchod
  NEO_FX_WAREHOUSE_NEW = 11,// 11: Skladiště – nové LED osvětlení
  NEO_FX_WAREHOUSE_OLD = 12,// 12: Skladiště – staré výbojky
  NEO_FX_COUNT
};

void efektyInit(uint8_t brightness = 80);
void efektyNastavJas(uint8_t brightness);
void efektyNastavPocetLed(uint8_t ch, uint8_t count);
uint8_t efektyZiskejPocetLed(uint8_t ch);
void efektyNastavStav(uint8_t ch, bool zap);
void efektyNastavEfekt(uint8_t ch, NeoFx_t fx);
void efektyNastavRychlost(uint8_t ch, uint8_t speedPct);
void efektyNastavInterval(uint8_t ch, uint8_t intervalPct);
NeoFx_t efektyZiskejEfekt(uint8_t ch);
const char* efektyNazev(NeoFx_t fx);
bool efektyJeAktivni(uint8_t ch);
void efektyUpdate(void);
