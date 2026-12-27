#include <FastLED.h>

#define LED_PIN     6
#define NUM_LEDS    36
#define PIEZO_PIN   A0

// --- CALIBRARE ---
#define THRESHOLD       650   // Pragul minim de declanșare (ignoră micro-atingerile)
#define MAX_HIT_VAL     651   // Valoarea pentru luminozitate maximă
#define COOLDOWN_MS     75    // Timp de ignorare a reverberației feței de tobă
#define PEAK_WINDOW_MS  2     // Fereastră de 2ms pentru a prinde vârful real al loviturii
#define FADE_INTERVAL   10    // La câte milisecunde se face un pas de stingere
#define FADE_SPEED      45    // Cât de repede scade luminozitatea (mai mare = mai rapid)

CRGB leds[NUM_LEDS];

// Culoarea finală (poți schimba cu CRGB::Blue, CRGB::Purple, CRGB(255, 30, 0), etc.)
CRGB kickColor = CRGB::Red;

// Variabile de stare
unsigned long lastHitTime = 0;
unsigned long lastFadeTime = 0;
bool isSamplingPeak = false;
unsigned long peakStartTime = 0;
int peakValue = 0;
uint8_t currentBrightness = 0;

void setup() {
  FastLED.addLeds<WS2812B, LED_PIN, GRB>(leds, NUM_LEDS);
  
  // Limită sigură de 400mA pentru alimentarea din pinul 5V al plăcuței
  FastLED.setMaxPowerInVoltsAndMilliamps(5, 400);
  
  FastLED.clear();
  FastLED.show();
}

void loop() {
  unsigned long now = millis();
  int sensorValue = analogRead(PIEZO_PIN);

  // 1. Detectăm începutul unei lovituri valide
  if (!isSamplingPeak && sensorValue > THRESHOLD && (now - lastHitTime > COOLDOWN_MS)) {
    isSamplingPeak = true;
    peakStartTime = now;
    peakValue = sensorValue;
  }

  // 2. Urmărim vârful maxim timp de 2ms pentru dinamică reală
  if (isSamplingPeak) {
    if (sensorValue > peakValue) {
      peakValue = sensorValue;
    }

    if (now - peakStartTime >= PEAK_WINDOW_MS) {
      isSamplingPeak = false;
      lastHitTime = now;

      int mappedBrightness = map(peakValue, THRESHOLD, MAX_HIT_VAL, 70, 255);
      currentBrightness = constrain(mappedBrightness, 70, 255);

      fill_solid(leds, NUM_LEDS, kickColor);
      FastLED.setBrightness(currentBrightness);
      FastLED.show();
    }
  }

  // 3. Stingere non-blocking până la 0 absolut (stins complet în standby)
  if (!isSamplingPeak && currentBrightness > 0 && (now - lastFadeTime >= FADE_INTERVAL)) {
    lastFadeTime = now;

    if (currentBrightness > FADE_SPEED) {
      currentBrightness -= FADE_SPEED;
      FastLED.setBrightness(currentBrightness);
    } else {
      currentBrightness = 0;
      FastLED.clear();
      FastLED.setBrightness(0);
    }
    FastLED.show();
  }
}
