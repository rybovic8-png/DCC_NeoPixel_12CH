#include "efekty.h"

namespace {

struct StripState {
  bool enabled;
  uint8_t ledCount;
  NeoFx_t fx;
  uint8_t speedPct;     // 100 = výchozí (50 = 2x rychlejší kroky, 200 = 2x pomalejší)
  uint8_t intervalPct;  // 100 = výchozí (50 = 2x kratší pauzy, 200 = 2x delší pauzy)
  uint8_t step;
  uint32_t nextUpdateMs;
  uint32_t ledNextMs[MAX_LEDS_PER_STRIP];
  uint8_t ledState[MAX_LEDS_PER_STRIP];
  uint8_t ledMode[MAX_LEDS_PER_STRIP];
  uint8_t startupLeft[MAX_LEDS_PER_STRIP];
};

Adafruit_NeoPixel neoHW[NEO_STRIP_COUNT] = {
  Adafruit_NeoPixel(MAX_LEDS_PER_STRIP, PIN_STRIP_0,  NEO_GRB + NEO_KHZ800),
  Adafruit_NeoPixel(MAX_LEDS_PER_STRIP, PIN_STRIP_1,  NEO_GRB + NEO_KHZ800),
  Adafruit_NeoPixel(MAX_LEDS_PER_STRIP, PIN_STRIP_2,  NEO_GRB + NEO_KHZ800),
  Adafruit_NeoPixel(MAX_LEDS_PER_STRIP, PIN_STRIP_3,  NEO_GRB + NEO_KHZ800),
  Adafruit_NeoPixel(MAX_LEDS_PER_STRIP, PIN_STRIP_4,  NEO_GRB + NEO_KHZ800),
  Adafruit_NeoPixel(MAX_LEDS_PER_STRIP, PIN_STRIP_5,  NEO_GRB + NEO_KHZ800),
  Adafruit_NeoPixel(MAX_LEDS_PER_STRIP, PIN_STRIP_6,  NEO_GRB + NEO_KHZ800),
  Adafruit_NeoPixel(MAX_LEDS_PER_STRIP, PIN_STRIP_7,  NEO_GRB + NEO_KHZ800),
  Adafruit_NeoPixel(MAX_LEDS_PER_STRIP, PIN_STRIP_8,  NEO_GRB + NEO_KHZ800),
  Adafruit_NeoPixel(MAX_LEDS_PER_STRIP, PIN_STRIP_9,  NEO_GRB + NEO_KHZ800),
  Adafruit_NeoPixel(MAX_LEDS_PER_STRIP, PIN_STRIP_10, NEO_GRB + NEO_KHZ800),
  Adafruit_NeoPixel(MAX_LEDS_PER_STRIP, PIN_STRIP_11, NEO_GRB + NEO_KHZ800)
};

StripState strips[NEO_STRIP_COUNT];

uint32_t scaleMs(uint32_t baseMs, uint8_t pct) {
  uint32_t res = (baseMs * (uint32_t)pct) / 100UL;
  return (res < 5) ? 5 : res;
}

uint32_t randSpeedMs(const StripState &s, uint32_t minVal, uint32_t maxVal) {
  return scaleMs((uint32_t)random(minVal, maxVal + 1), s.speedPct);
}

uint32_t randIntervalMs(const StripState &s, uint32_t minVal, uint32_t maxVal) {
  return scaleMs((uint32_t)random(minVal, maxVal + 1), s.intervalPct);
}

uint32_t neonColor(uint8_t ch, uint8_t mode, uint8_t scalePct = 100) {
  uint8_t r = 120, g = 150, b = 180;
  if (mode == 1) {
    r = 180; g = 125; b = 65;
  } else if (mode == 2) {
    r = 110; g = 75;  b = 35;
  }
  r = (uint8_t)((uint16_t)r * scalePct / 100);
  g = (uint8_t)((uint16_t)g * scalePct / 100);
  b = (uint8_t)((uint16_t)b * scalePct / 100);
  return neoHW[ch].Color(r, g, b);
}

void clearStrip(uint8_t ch) {
  neoHW[ch].clear();
  neoHW[ch].show();
}

void startNeonIgnition(StripState &s, uint8_t i, uint32_t now) {
  s.ledMode[i] = (uint8_t)random(0, 2);
  if (random(0, 100) < 75) {
    s.ledState[i] = 2;
    s.startupLeft[i] = (uint8_t)random(3, 7);
    s.ledNextMs[i] = now + randSpeedMs(s, 40, 140);
  } else {
    s.ledState[i] = 1;
    s.startupLeft[i] = 0;
    s.ledNextMs[i] = now + randIntervalMs(s, 25000, 90000);
  }
}

// ============================================================================
// EFEKT 1: KANCELÁŘE (ZÁŘIVKY S PAUZAMI + STARTOVÁNÍ)
// ============================================================================
void updateNeon(uint8_t ch, StripState &s, uint32_t now) {
  bool changed = false;
  for (uint8_t i = 0; i < s.ledCount; i++) {
    if (now < s.ledNextMs[i]) continue;

    if (s.ledState[i] == 2) {
      if (s.startupLeft[i] > 0) {
        s.startupLeft[i]--;
        if (s.startupLeft[i] % 2 == 1) {
          neoHW[ch].setPixelColor(i, neonColor(ch, s.ledMode[i], (uint8_t)random(35, 95)));
          s.ledNextMs[i] = now + randSpeedMs(s, 45, 160);
        } else {
          neoHW[ch].setPixelColor(i, 0);
          s.ledNextMs[i] = now + randSpeedMs(s, 90, 380);
        }
        changed = true;
      } else {
        s.ledState[i] = 1;
        neoHW[ch].setPixelColor(i, neonColor(ch, s.ledMode[i], 100));
        s.ledNextMs[i] = now + randIntervalMs(s, 25000, 90000);
        changed = true;
      }
    } else if (s.ledState[i] == 1) {
      s.ledState[i] = 0;
      neoHW[ch].setPixelColor(i, 0);
      s.ledNextMs[i] = now + randIntervalMs(s, 15000, 60000);
      changed = true;
    } else {
      startNeonIgnition(s, i, now);
      uint8_t scale = (s.ledState[i] == 1) ? 100 : 45;
      neoHW[ch].setPixelColor(i, neonColor(ch, s.ledMode[i], scale));
      changed = true;
    }
  }
  if (changed) neoHW[ch].show();
}

// ============================================================================
// EFEKT 2: NÁDRAŽNÍ HALA / ČEKÁRNA (1. LED STÁLE, ZBYTEK START/BLIK)
// ============================================================================
void updateStationHall(uint8_t ch, StripState &s, uint32_t now) {
  bool changed = false;
  if (s.ledCount > 0) {
    neoHW[ch].setPixelColor(0, neoHW[ch].Color(170, 125, 65));
  }
  for (uint8_t i = 1; i < s.ledCount; i++) {
    if (now < s.ledNextMs[i]) continue;
    if (s.ledMode[i] == 0) {
      s.ledMode[i] = 1;
      s.startupLeft[i] = 4;
      s.ledState[i] = 0;
      neoHW[ch].setPixelColor(i, 0);
      s.ledNextMs[i] = now + randIntervalMs(s, 4000, 9000);
      changed = true;
    } else if (s.startupLeft[i] > 0) {
      s.startupLeft[i]--;
      s.ledState[i] = !s.ledState[i];
      if (s.ledState[i]) {
        neoHW[ch].setPixelColor(i, neoHW[ch].Color(55, 100, 135));
        s.ledNextMs[i] = now + randSpeedMs(s, 35, 95);
      } else {
        neoHW[ch].setPixelColor(i, 0);
        s.ledNextMs[i] = now + randSpeedMs(s, 55, 170);
      }
      changed = true;
    } else {
      s.ledMode[i] = 0;
      s.ledState[i] = 1;
      neoHW[ch].setPixelColor(i, neoHW[ch].Color(110, 175, 210));
      s.ledNextMs[i] = now + randIntervalMs(s, 10000, 25000);
      changed = true;
    }
  }
  if (changed) neoHW[ch].show();
}

// ============================================================================
// EFEKT 3: DÍLNA (STARÉ VÝBOJKY PO DVOJICÍCH, NÁBĚH)
// ============================================================================
void setWorkshopPair(uint8_t ch, uint8_t pairIdx, uint8_t pct, uint8_t maxLed) {
  uint8_t r = (uint8_t)((uint16_t)130 * pct / 100);
  uint8_t g = (uint8_t)((uint16_t)185 * pct / 100);
  uint8_t b = (uint8_t)((uint16_t)165 * pct / 100);
  uint8_t i0 = pairIdx * 2;
  if (i0 < maxLed)     neoHW[ch].setPixelColor(i0,     neoHW[ch].Color(r, g, b));
  if (i0 + 1 < maxLed) neoHW[ch].setPixelColor(i0 + 1, neoHW[ch].Color(r, g, b));
}

void updateWorkshop(uint8_t ch, StripState &s, uint32_t now) {
  uint8_t pairCount = (s.ledCount + 1) / 2;
  if (pairCount > 4) pairCount = 4;
  bool changed = false;

  for (uint8_t p = 0; p < pairCount; p++) {
    if (now < s.ledNextMs[p]) continue;

    if (s.ledState[p] == 0) {
      s.ledState[p] = 1;
      s.startupLeft[p] = (uint8_t)random(3, 6);
      s.ledMode[p] = 0;
      setWorkshopPair(ch, p, 40, s.ledCount);
      s.ledNextMs[p] = now + randSpeedMs(s, 45, 110);
      changed = true;
    } else if (s.ledState[p] == 1) {
      if (s.startupLeft[p] > 0) {
        s.startupLeft[p]--;
        uint8_t pct = (s.startupLeft[p] % 2 == 1) ? 55 : 0;
        setWorkshopPair(ch, p, pct, s.ledCount);
        s.ledNextMs[p] = now + (pct ? randSpeedMs(s, 40, 100) : randSpeedMs(s, 80, 220));
        changed = true;
      } else {
        s.ledState[p] = 2;
        s.ledMode[p] = 8;
        setWorkshopPair(ch, p, s.ledMode[p], s.ledCount);
        s.ledNextMs[p] = now + scaleMs(95, s.speedPct);
        changed = true;
      }
    } else if (s.ledState[p] == 2) {
      if (s.ledMode[p] < 100) {
        s.ledMode[p] = min<uint8_t>(100, s.ledMode[p] + 4);
        setWorkshopPair(ch, p, s.ledMode[p], s.ledCount);
        s.ledNextMs[p] = now + scaleMs(85, s.speedPct);
        changed = true;
      } else {
        s.ledState[p] = 3;
        s.ledNextMs[p] = now + randIntervalMs(s, 30000, 95000);
      }
    } else {
      s.ledState[p] = 0;
      setWorkshopPair(ch, p, 0, s.ledCount);
      s.ledNextMs[p] = now + randIntervalMs(s, 18000, 65000);
      changed = true;
    }
  }
  if (changed) neoHW[ch].show();
}

// ============================================================================
// EFEKT 4: SVAŘOVNA CO2 (OBLOUK + JISKRY + ŽÁR)
// ============================================================================
void updateWelding(uint8_t ch, StripState &s, uint32_t now) {
  if (now < s.nextUpdateMs) return;
  uint8_t n = (s.ledCount < 3) ? s.ledCount : 3;

  if (s.step == 0) {
    neoHW[ch].clear();
    if (n > 2 && s.ledMode[2] > 0) {
      uint8_t glow = s.ledMode[2];
      neoHW[ch].setPixelColor(2, neoHW[ch].Color(glow, glow / 6, 0));
      s.ledMode[2] = (glow > 28) ? (glow - 28) : 0;
      s.nextUpdateMs = now + scaleMs(50, s.speedPct);
      neoHW[ch].show();
      return;
    }
    s.step = 1;
    s.ledState[0] = (uint8_t)random(5, 13);
    s.nextUpdateMs = now + randSpeedMs(s, 20, 70);
    return;
  }

  if (s.ledState[0] == 0) {
    s.step = 0;
    if (n > 2) s.ledMode[2] = (uint8_t)random(110, 185);
    s.nextUpdateMs = now + randIntervalMs(s, 220, 950);
    return;
  }

  s.ledState[0]--;
  neoHW[ch].clear();
  if (n > 0) {
    uint8_t core = (uint8_t)random(200, 255);
    uint8_t shift = (uint8_t)random(15, 50);
    neoHW[ch].setPixelColor(0, neoHW[ch].Color(
      (uint8_t)max(0, (int)core - shift),
      (uint8_t)max(0, (int)core - shift / 2),
      255
    ));
  }
  if (n > 1 && random(0, 100) < 75) {
    neoHW[ch].setPixelColor(1, neoHW[ch].Color(
      (uint8_t)random(190, 255),
      (uint8_t)random(50, 145),
      (random(0, 6) == 0) ? 45 : 0
    ));
  }
  if (n > 2) {
    uint8_t weldGlow = (uint8_t)random(85, 180);
    neoHW[ch].setPixelColor(2, neoHW[ch].Color(weldGlow, weldGlow / 5, 0));
    s.ledMode[2] = weldGlow;
  }
  neoHW[ch].show();
  s.nextUpdateMs = now + ((random(0, 100) < 18) ? randSpeedMs(s, 55, 110) : randSpeedMs(s, 18, 48));
}

// ============================================================================
// EFEKT 5: OHEŇ / TÁBORÁK / VÝHEŇ
// ============================================================================
void updateFire(uint8_t ch, StripState &s, uint32_t now) {
  if (now < s.nextUpdateMs) return;
neoHW[ch].clear();
for (uint8_t i = 0; i < s.ledCount; i++) {
uint8_t heat = (uint8_t)random(95, 255);
uint8_t grn = (uint8_t)min<uint16_t>(255, (heat * (18 + i * 10 + random(0, 15))) / 100);
neoHW[ch].setPixelColor(i, neoHW[ch].Color(heat, grn, (random(0, 15) == 0) ? 3 : 0));
}
s.nextUpdateMs = now + randSpeedMs(s, 45, 95);
neoHW[ch].show();
}
// ============================================================================
// EFEKT 6: SILNIČÁŘI / STAVBA (SVÁDĚNÍ DO PRUHU + MAJÁK)
// ============================================================================
void updateRoadwork(uint8_t ch, StripState &s, uint32_t now) {
if (now < s.nextUpdateMs) return;
neoHW[ch].clear();
if (s.ledCount > 0) {
uint8_t pos = s.step % s.ledCount;
neoHW[ch].setPixelColor(pos, neoHW[ch].Color(230, 80, 0));
if (s.ledCount > 1) {
neoHW[ch].setPixelColor((pos + 1) % s.ledCount, neoHW[ch].Color(110, 35, 0));
}
if (((now / scaleMs(450, s.speedPct)) & 1) != 0) {
neoHW[ch].setPixelColor(s.ledCount - 1, neoHW[ch].Color(255, 60, 0));
}
s.step = (s.step + 1) % s.ledCount;
}
s.nextUpdateMs = now + scaleMs(150, s.speedPct);
neoHW[ch].show();
}
// ============================================================================
// EFEKT 7: LUNAPARK (DUHA + POUŤOVÝ KOLOTOČ + BAREVNÉ ZÁBLESKY)
// ============================================================================
void updateLuna(uint8_t ch, StripState &s, uint32_t now) {
if (now < s.nextUpdateMs) return;
if (s.ledNextMs[0] == 0 || now >= s.ledNextMs[0]) {
s.ledMode[0] = (s.ledMode[0] + 1) % 3;
s.ledNextMs[0] = now + randIntervalMs(s, 8000, 18000);
}
if (s.ledMode[0] == 0) {
for (uint8_t i = 0; i < s.ledCount; i++) {
uint16_t hue = (uint16_t)(((uint32_t)i * 65536UL / max<uint8_t>(1, s.ledCount)) + (uint32_t)s.step * 1400UL);
neoHW[ch].setPixelColor(i, neoHW[ch].gamma32(neoHW[ch].ColorHSV(hue, 255, 170)));
}
s.nextUpdateMs = now + scaleMs(75, s.speedPct);
} else if (s.ledMode[0] == 1) {
for (uint8_t i = 0; i < s.ledCount; i++) {
if ((i + s.step) % 2 == 0) {
uint16_t hue = (uint16_t)((uint32_t)(s.step * 3500UL + i * 8000UL));
neoHW[ch].setPixelColor(i, neoHW[ch].gamma32(neoHW[ch].ColorHSV(hue, 255, 200)));
} else {
neoHW[ch].setPixelColor(i, neoHW[ch].Color(40, 15, 0));
}
}
s.nextUpdateMs = now + scaleMs(160, s.speedPct);
} else {
for (uint8_t i = 0; i < s.ledCount; i++) {
if (random(0, 100) < 55) {
uint16_t hue = (uint16_t)random(0, 65535);
neoHW[ch].setPixelColor(i, neoHW[ch].gamma32(neoHW[ch].ColorHSV(hue, 240, 210)));
} else {
neoHW[ch].setPixelColor(i, 0);
}
}
s.nextUpdateMs = now + scaleMs(120, s.speedPct);
}
s.step++;
neoHW[ch].show();
}
// ============================================================================
// EFEKT 8: RODINNÝ DŮM / ČINŽÁK (NÁHODNÁ OKNA)
// ============================================================================
void updateHouse(uint8_t ch, StripState &s, uint32_t now) {
bool changed = false;
for (uint8_t i = 0; i < s.ledCount; i++) {
if (now >= s.ledNextMs[i]) {
s.ledState[i] = (s.ledState[i] == 0) ? 1 : 0;
s.ledMode[i] = (uint8_t)random(0, 3);
if (s.ledState[i] == 0) {
neoHW[ch].setPixelColor(i, 0);
s.ledNextMs[i] = now + randIntervalMs(s, 12000, 45000);
} else {
neoHW[ch].setPixelColor(i, neonColor(ch, s.ledMode[i], 90));
s.ledNextMs[i] = now + randIntervalMs(s, 20000, 75000);
}
changed = true;
}
}
if (changed) neoHW[ch].show();
}
// ============================================================================
// EFEKT 9: VÝTOPNA / DEPO (STARÉ ZÁŘIVKY)
// ============================================================================
void updateEngineShed(uint8_t ch, StripState &s, uint32_t now) {
bool changed = false;
for (uint8_t i = 0; i < s.ledCount; i++) {
if (now < s.ledNextMs[i]) continue;
if (s.ledMode[i] == 0) {
s.ledMode[i] = 1;
s.ledState[i] = 1;
neoHW[ch].setPixelColor(i, neoHW[ch].Color(95, 145, 140));
s.ledNextMs[i] = now + randSpeedMs(s, 40, 120);
changed = true;
} else if (s.ledMode[i] == 1) {
if (random(0, 4) == 0) {
s.ledMode[i] = 2;
s.ledState[i] = 1;
neoHW[ch].setPixelColor(i, neoHW[ch].Color(140, 195, 185));
s.ledNextMs[i] = now + randIntervalMs(s, 9000, 22000);
} else {
s.ledState[i] = !s.ledState[i];
neoHW[ch].setPixelColor(i, s.ledState[i] ? neoHW[ch].Color(80, 130, 125) : 0);
s.ledNextMs[i] = now + randSpeedMs(s, 35, 140);
}
changed = true;
} else {
s.ledMode[i] = 0;
s.ledState[i] = 0;
neoHW[ch].setPixelColor(i, 0);
s.ledNextMs[i] = now + randIntervalMs(s, 5000, 16000);
changed = true;
}
}
if (changed) neoHW[ch].show();
}
// ============================================================================
// EFEKT 10: NÁSTUPIŠTĚ / PODCHOD (POSTUPNÉ ROZSVĚCENÍ LAMP ZA SEBOU)
// ============================================================================
void updatePlatform(uint8_t ch, StripState &s, uint32_t now) {
if (now < s.nextUpdateMs) return;
bool changed = false;
if (s.step < s.ledCount) {
if (s.ledNextMs[s.step] == 0 || now >= s.ledNextMs[s.step]) {
s.ledState[s.step] = 1;
s.step++;
if (s.step < s.ledCount) {
s.ledNextMs[s.step] = now + scaleMs(350, s.speedPct);
}
}
}
for (uint8_t i = 0; i < s.ledCount; i++) {
if (s.ledState[i] == 1 && s.ledMode[i] < 100) {
s.ledMode[i] = min<uint8_t>(100, s.ledMode[i] + 10);
uint8_t r = (uint8_t)((uint16_t)195 * s.ledMode[i] / 100);
uint8_t g = (uint8_t)((uint16_t)155 * s.ledMode[i] / 100);
uint8_t b = (uint8_t)((uint16_t)95  * s.ledMode[i] / 100);
neoHW[ch].setPixelColor(i, neoHW[ch].Color(r, g, b));
changed = true;
}
}
s.nextUpdateMs = now + scaleMs(35, s.speedPct);
if (changed) neoHW[ch].show();
}
// ============================================================================
// EFEKT 11: SKLADIŠTĚ – NOVÉ MODERNÍ LED OSVĚTLENÍ
// ============================================================================
void updateWarehouseNew(uint8_t ch, StripState &s, uint32_t now) {
bool changed = false;
uint8_t mainLeds = (s.ledCount > 2) ? (s.ledCount - 1) : s.ledCount;
if (s.step < 100 && now >= s.nextUpdateMs) {
s.step = min<uint8_t>(100, s.step + 10);
uint8_t r = (uint8_t)((uint16_t)210 * s.step / 100);
uint8_t g = (uint8_t)((uint16_t)215 * s.step / 100);
uint8_t b = (uint8_t)((uint16_t)220 * s.step / 100);
for (uint8_t i = 0; i < mainLeds; i++) {
neoHW[ch].setPixelColor(i, neoHW[ch].Color(r, g, b));
}
s.nextUpdateMs = now + scaleMs(30, s.speedPct);
changed = true;
}
if (s.ledCount > 2) {
uint8_t last = s.ledCount - 1;
if (now >= s.ledNextMs[last]) {
s.ledState[last] = !s.ledState[last];
if (s.ledState[last]) {
neoHW[ch].setPixelColor(last, neoHW[ch].Color(220, 225, 230));
s.ledNextMs[last] = now + randIntervalMs(s, 15000, 45000);
} else {
neoHW[ch].setPixelColor(last, 0);
s.ledNextMs[last] = now + randIntervalMs(s, 20000, 60000);
}
changed = true;
}
}
if (changed) neoHW[ch].show();
}
// ============================================================================
// EFEKT 12: SKLADIŠTĚ – STARÉ VÝBOJKY (POMALÝ START + 1 VADNÁ LAMPA)
// ============================================================================
void updateWarehouseOld(uint8_t ch, StripState &s, uint32_t now) {
bool changed = false;
for (uint8_t i = 0; i < s.ledCount; i++) {
if (now < s.ledNextMs[i]) continue;
bool isFaultyLamp = (s.ledCount >= 3 && i == s.ledCount - 1);
if (s.ledState[i] == 0) {
s.ledState[i] = 1;
s.startupLeft[i] = (uint8_t)random(4, 9);
s.ledMode[i] = 0;
s.ledNextMs[i] = now + randSpeedMs(s, 50, 150);
} else if (s.ledState[i] == 1) {
if (s.startupLeft[i] > 0) {
s.startupLeft[i]--;
uint8_t pct = (s.startupLeft[i] % 2 == 1) ? random(30, 65) : 0;
neoHW[ch].setPixelColor(i, neoHW[ch].Color(
(uint8_t)(115 * pct / 100),
(uint8_t)(165 * pct / 100),
(uint8_t)(160 * pct / 100)
));
s.ledNextMs[i] = now + randSpeedMs(s, 45, 180);
changed = true;
} else {
s.ledState[i] = 2;
s.ledMode[i] = 15;
s.ledNextMs[i] = now + scaleMs(120, s.speedPct);
}
} else if (s.ledState[i] == 2) {
if (s.ledMode[i] < 100) {
s.ledMode[i] = min<uint8_t>(100, s.ledMode[i] + 5);
uint8_t p = s.ledMode[i];
neoHW[ch].setPixelColor(i, neoHW[ch].Color(
(uint8_t)(125 * p / 100),
(uint8_t)(175 * p / 100),
(uint8_t)(165 * p / 100)
));
s.ledNextMs[i] = now + scaleMs(110, s.speedPct);
changed = true;
} else {
s.ledState[i] = 3;
s.ledNextMs[i] = now + (isFaultyLamp ? randIntervalMs(s, 8000, 22000) : randIntervalMs(s, 60000, 180000));
}
} else {
if (isFaultyLamp) {
s.ledState[i] = 0;
neoHW[ch].setPixelColor(i, 0);
s.ledNextMs[i] = now + randIntervalMs(s, 2500, 7000);
changed = true;
} else {
s.ledNextMs[i] = now + 60000;
}
}
}
if (changed) neoHW[ch].show();
}
} // namespace
void efektyInit(uint8_t brightness) {
for (uint8_t ch = 0; ch < NEO_STRIP_COUNT; ch++) {
strips[ch] = {false, 4, NEO_FX_OFF, 100, 100, 0, 0, {0}, {0}, {0}, {0}};
neoHW[ch].begin();
neoHW[ch].setBrightness(brightness);
clearStrip(ch);
}
}
void efektyNastavJas(uint8_t brightness) {
for (uint8_t ch = 0; ch < NEO_STRIP_COUNT; ch++) {
neoHW[ch].setBrightness(brightness);
neoHW[ch].show();
}
}
void efektyNastavPocetLed(uint8_t ch, uint8_t count) {
if (ch >= NEO_STRIP_COUNT) return;
strips[ch].ledCount = min<uint8_t>(count, MAX_LEDS_PER_STRIP);
clearStrip(ch);
if (strips[ch].enabled) efektyNastavStav(ch, true);
}
uint8_t efektyZiskejPocetLed(uint8_t ch) {
return (ch < NEO_STRIP_COUNT) ? strips[ch].ledCount : 0;
}
void efektyNastavRychlost(uint8_t ch, uint8_t speedPct) {
if (ch < NEO_STRIP_COUNT) strips[ch].speedPct = speedPct;
}
void efektyNastavInterval(uint8_t ch, uint8_t intervalPct) {
if (ch < NEO_STRIP_COUNT) strips[ch].intervalPct = intervalPct;
}
void efektyNastavStav(uint8_t ch, bool zap) {
if (ch >= NEO_STRIP_COUNT) return;
StripState &s = strips[ch];
s.enabled = zap;
s.step = 0;
s.nextUpdateMs = 0;
for (uint8_t i = 0; i < MAX_LEDS_PER_STRIP; i++) {
s.ledState[i] = s.ledMode[i] = s.startupLeft[i] = 0;
s.ledNextMs[i] = 0;
}
if (!zap || s.fx == NEO_FX_OFF) {
clearStrip(ch);
return;
}
uint32_t now = millis();
if (s.fx == NEO_FX_PLATFORM || s.fx == NEO_FX_WAREHOUSE_NEW) {
clearStrip(ch);
return;
}
if (s.fx == NEO_FX_WAREHOUSE_OLD) {
clearStrip(ch);
for (uint8_t i = 0; i < s.ledCount; i++) {
s.ledNextMs[i] = now + randSpeedMs(s, 100, 1200);
}
return;
}
if (s.fx == NEO_FX_STATION_HALL) {
if (s.ledCount > 0) neoHW[ch].setPixelColor(0, neoHW[ch].Color(170, 125, 65));
for (uint8_t i = 1; i < s.ledCount; i++) {
s.ledState[i] = 1;
s.ledMode[i] = 0;
neoHW[ch].setPixelColor(i, neoHW[ch].Color(110, 175, 210));
s.ledNextMs[i] = now + randIntervalMs(s, 5000, 14000);
}
neoHW[ch].show();
return;
}
for (uint8_t i = 0; i < s.ledCount; i++) {
if (s.fx == NEO_FX_NEON && random(0, 100) < 45) {
s.ledState[i] = 1;
s.ledMode[i] = (uint8_t)random(0, 2);
neoHW[ch].setPixelColor(i, neonColor(ch, s.ledMode[i], 100));
s.ledNextMs[i] = now + randIntervalMs(s, 15000, 60000);
} else {
s.ledState[i] = 0;
s.ledNextMs[i] = now + randSpeedMs(s, 200, 2500);
}
}
neoHW[ch].show();
}
void efektyNastavEfekt(uint8_t ch, NeoFx_t fx) {
if (ch >= NEO_STRIP_COUNT) return;
strips[ch].fx = fx;
clearStrip(ch);
if (strips[ch].enabled) efektyNastavStav(ch, true);
}
NeoFx_t efektyZiskejEfekt(uint8_t ch) {
return (ch < NEO_STRIP_COUNT) ? strips[ch].fx : NEO_FX_OFF;
}
const char* efektyNazev(NeoFx_t fx) {
switch (fx) {
case NEO_FX_NEON:          return "NEON";
case NEO_FX_STATION_HALL:  return "HALA";
case NEO_FX_WORKSHOP:      return "DILNA";
case NEO_FX_WELDING:       return "SVAR";
case NEO_FX_FIRE:          return "OHEN";
case NEO_FX_ROADWORK:      return "MAJAK";
case NEO_FX_LUNA:          return "LUNA";
case NEO_FX_HOUSE:         return "OKNA";
case NEO_FX_ENGINE_SHED:   return "DEPO";
case NEO_FX_PLATFORM:      return "NASTUP";
case NEO_FX_WAREHOUSE_NEW: return "SKLAD_N";
case NEO_FX_WAREHOUSE_OLD: return "SKLAD_S";
default:                   return "VYP";
}
}
bool efektyJeAktivni(uint8_t ch) {
return (ch < NEO_STRIP_COUNT) ? strips[ch].enabled : false;
}
void efektyUpdate(void) {
uint32_t now = millis();
for (uint8_t ch = 0; ch < NEO_STRIP_COUNT; ch++) {
StripState &s = strips[ch];
if (!s.enabled || s.ledCount == 0 || s.fx == NEO_FX_OFF) continue;
switch (s.fx) {
case NEO_FX_NEON:          updateNeon(ch, s, now); break;          // 1
case NEO_FX_STATION_HALL:  updateStationHall(ch, s, now); break;   // 2
case NEO_FX_WORKSHOP:      updateWorkshop(ch, s, now); break;      // 3
case NEO_FX_WELDING:       updateWelding(ch, s, now); break;       // 4
case NEO_FX_FIRE:          updateFire(ch, s, now); break;          // 5
case NEO_FX_ROADWORK:      updateRoadwork(ch, s, now); break;      // 6
case NEO_FX_LUNA:          updateLuna(ch, s, now); break;          // 7
case NEO_FX_HOUSE:         updateHouse(ch, s, now); break;         // 8
case NEO_FX_ENGINE_SHED:   updateEngineShed(ch, s, now); break;   // 9
case NEO_FX_PLATFORM:      updatePlatform(ch, s, now); break;      // 10
case NEO_FX_WAREHOUSE_NEW: updateWarehouseNew(ch, s, now); break;  // 11
case NEO_FX_WAREHOUSE_OLD: updateWarehouseOld(ch, s, now); break;  // 12
default: break;
}
}
}
