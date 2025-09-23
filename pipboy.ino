#include <TFT_eSPI.h>
#include <SPI.h>
#include <Wire.h>
#include <RTClib.h>
#include <WiFi.h>
#include "time.h"

// ============================
// Hardware Pins
// ============================
#define VRX_PIN 1
#define VRY_PIN 2
#define SW_PIN  3
#define DEADZONE 100

// ============================
// TFT Setup
// ============================
TFT_eSPI tft = TFT_eSPI();
TFT_eSprite sprite = TFT_eSprite(&tft);

enum ScreenState { CLOCK, STATUS_SCREEN, INVENTORY };
ScreenState currentScreen = CLOCK;

// ============================
// RTC Setup
// ============================
RTC_DS1307 rtc;
bool rtcAvailable = false;

// WiFi + NTP (adjust for your WiFi SSID/PASS)
const char* ssid     = "YOUR_WIFI";
const char* password = "YOUR_PASS";
const char* ntpServer = "pool.ntp.org";
const long  gmtOffset_sec = 0;      // adjust to your timezone
const int   daylightOffset_sec = 3600;

// ============================
// Inventory Data
// ============================
const char* inventoryItems[] = { "STIMPACK", "RAD-X", "NUKA-COLA", "BOTTLECAPS" };
int inventoryCount = sizeof(inventoryItems) / sizeof(inventoryItems[0]);
int selectedItem = 0;

// ============================
// Player Status
// ============================
int playerHP = 80;
int playerRAD = 20;

// ============================
// Vault Boy 32x32 Animation Frames
// ============================

// Frame 1: Standing, eyes open
const unsigned char vaultBoy1[] PROGMEM = {
  0b00000000,0b00011111,0b11100000,0b00000000,
  0b00000000,0b00100000,0b00010000,0b00000000,
  0b00000000,0b01000000,0b00001000,0b00000000,
  0b00000000,0b10001111,0b11100100,0b00000000,
  0b00000001,0b00010000,0b00010010,0b00000000,
  0b00000001,0b00010000,0b00010010,0b00000000,
  0b00000010,0b00101111,0b11101001,0b00000000,
  0b00000010,0b00100000,0b00001001,0b00000000,
  0b00000100,0b01000000,0b00000100,0b10000000,
  0b00000100,0b01001111,0b11110011,0b10000000,
  0b00001000,0b10010000,0b00001000,0b01000000,
  0b00001000,0b10010000,0b00001000,0b01000000,
  0b00010001,0b00100000,0b00000100,0b00100000,
  0b00010001,0b00100000,0b00000100,0b00100000,
  0b00100010,0b01000000,0b00000010,0b00010000,
  0b00100010,0b01000000,0b00000010,0b00010000,
  0b01000100,0b10000000,0b00000001,0b00001000,
  0b01000100,0b10000000,0b00000001,0b00001000,
  0b10001001,0b00000000,0b00000000,0b10000100,
  0b10001001,0b00000000,0b00000000,0b10000100,
  0b10001001,0b00000000,0b00000000,0b10000100,
  0b10001001,0b00000000,0b00000000,0b10000100,
  0b01000100,0b10000000,0b00000001,0b00001000,
  0b00100010,0b01000000,0b00000010,0b00010000,
  0b00011111,0b11111111,0b11111111,0b11100000,
  0b00000000,0b00000000,0b00000000,0b00000000,
  0b00000000,0b00000000,0b00000000,0b00000000,
  0b00000000,0b00000000,0b00000000,0b00000000,
  0b00000000,0b00000000,0b00000000,0b00000000,
  0b00000000,0b00000000,0b00000000,0b00000000,
  0b00000000,0b00000000,0b00000000,0b00000000,
  0b00000000,0b00000000,0b00000000,0b00000000
};

// Frame 2: Blinking
const unsigned char vaultBoy2[] PROGMEM = {
  0b00000000,0b00011111,0b11100000,0b00000000,
  0b00000000,0b00100000,0b00010000,0b00000000,
  0b00000000,0b01000000,0b00001000,0b00000000,
  0b00000000,0b10001111,0b11100100,0b00000000,
  0b00000001,0b00010000,0b00000000,0b00000000, // eyes shut
  0b00000001,0b00010000,0b00000000,0b00000000, // eyes shut
  0b00000010,0b00101111,0b11101001,0b00000000,
  0b00000010,0b00100000,0b00001001,0b00000000,
  0b00000100,0b01000000,0b00000100,0b10000000,
  0b00000100,0b01001111,0b11110011,0b10000000,
  0b00001000,0b10010000,0b00001000,0b01000000,
  0b00001000,0b10010000,0b00001000,0b01000000,
  0b00010001,0b00100000,0b00000100,0b00100000,
  0b00010001,0b00100000,0b00000100,0b00100000,
  0b00100010,0b01000000,0b00000010,0b00010000,
  0b00100010,0b01000000,0b00000010,0b00010000,
  0b01000100,0b10000000,0b00000001,0b00001000,
  0b01000100,0b10000000,0b00000001,0b00001000,
  0b10001001,0b00000000,0b00000000,0b10000100,
  0b10001001,0b00000000,0b00000000,0b10000100,
  0b10001001,0b00000000,0b00000000,0b10000100,
  0b10001001,0b00000000,0b00000000,0b10000100,
  0b01000100,0b10000000,0b00000001,0b00001000,
  0b00100010,0b01000000,0b00000010,0b00010000,
  0b00011111,0b11111111,0b11111111,0b11100000,
  0b00000000,0b00000000,0b00000000,0b00000000,
  0b00000000,0b00000000,0b00000000,0b00000000,
  0b00000000,0b00000000,0b00000000,0b00000000,
  0b00000000,0b00000000,0b00000000,0b00000000,
  0b00000000,0b00000000,0b00000000,0b00000000,
  0b00000000,0b00000000,0b00000000,0b00000000,
  0b00000000,0b00000000,0b00000000,0b00000000
};

// Frame 3: Waving (arm raised)
const unsigned char vaultBoy3[] PROGMEM = {
  0b00000000,0b10000000,0b00000000,0b00000000, // raised arm pixel
  0b00000001,0b00011111,0b11100000,0b00000000,
  0b00000010,0b00100000,0b00010000,0b00000000,
  0b00000100,0b01000000,0b00001000,0b00000000,
  0b00001000,0b10001111,0b11100100,0b00000000,
  0b00010001,0b00010000,0b00010010,0b00000000,
  0b00100010,0b00101111,0b11101001,0b00000000,
  0b00100010,0b00100000,0b00001001,0b00000000,
  0b01000100,0b01000000,0b00000100,0b10000000,
  0b01000100,0b01001111,0b11110011,0b10000000,
  0b10001000,0b10010000,0b00001000,0b01000000,
  0b10001000,0b10010000,0b00001000,0b01000000,
  0b01000101,0b00100000,0b00000100,0b00100000,
  0b00100010,0b01000000,0b00000010,0b00010000,
  0b00011111,0b11111111,0b11111111,0b11100000,
  0b00000000,0b00000000,0b00000000,0b00000000,
  0b00000000,0b00000000,0b00000000,0b00000000,
  0b00000000,0b00000000,0b00000000,0b00000000,
  0b00000000,0b00000000,0b00000000,0b00000000,
  0b00000000,0b00000000,0b00000000,0b00000000,
  0b00000000,0b00000000,0b00000000,0b00000000,
  0b00000000,0b00000000,0b00000000,0b00000000,
  0b00000000,0b00000000,0b00000000,0b00000000,
  0b00000000,0b00000000,0b00000000,0b00000000,
  0b00000000,0b00000000,0b00000000,0b00000000,
  0b00000000,0b00000000,0b00000000,0b00000000,
  0b00000000,0b00000000,0b00000000,0b00000000,
  0b00000000,0b00000000,0b00000000,0b00000000,
  0b00000000,0b00000000,0b00000000,0b00000000,
  0b00000000,0b00000000,0b00000000,0b00000000,
  0b00000000,0b00000000,0b00000000,0b00000000,
  0b00000000,0b00000000,0b00000000,0b00000000
};

const unsigned char* vaultBoyFrames[] = { vaultBoy1, vaultBoy2, vaultBoy3 };
int vaultBoyFrameCount = 3;
int currentFrame = 0;

// ============================
// Setup
// ============================
void setup() {
  Serial.begin(115200);

  // TFT init
  tft.init();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);

  pinMode(SW_PIN, INPUT_PULLUP);

  // RTC init
  if (rtc.begin()) {
    rtcAvailable = rtc.isrunning();
    if (!rtcAvailable) {
      rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
      rtcAvailable = true;
    }
  }

  // WiFi + NTP sync
  connectWiFiAndSyncTime();
}

// ============================
// Main Loop
// ============================
void loop() {
  handleJoystickInput();
  updateDisplay();

  // Animate Vault Boy every 500ms
  static unsigned long lastAnim = 0;
  if (millis() - lastAnim > 500) {
    currentFrame = (currentFrame + 1) % vaultBoyFrameCount;
    lastAnim = millis();
  }

  delay(50);
}

// ============================
// Input Handling
// ============================
void handleJoystickInput() {
  int xValue = analogRead(VRX_PIN);
  int yValue = analogRead(VRY_PIN);
  bool buttonPressed = (digitalRead(SW_PIN) == LOW);

  int xMap = map(xValue, 0, 4095, -512, 511);
  int yMap = map(yValue, 0, 4095, -512, 511);

  static unsigned long lastMove = 0;
  unsigned long now = millis();

  if (now - lastMove > 200) {
    if (xMap < -DEADZONE) {        // Left
      if (currentScreen > 0) {
        currentScreen = static_cast<ScreenState>(currentScreen - 1);
        tft.fillScreen(TFT_BLACK);
      }
      lastMove = now;
    }
    else if (xMap > DEADZONE) {    // Right
      if (currentScreen < INVENTORY) {
        currentScreen = static_cast<ScreenState>(currentScreen + 1);
        tft.fillScreen(TFT_BLACK);
      }
      lastMove = now;
    }

    // Inventory navigation
    if (currentScreen == INVENTORY) {
      if (yMap < -DEADZONE) {      // Up
        selectedItem = (selectedItem - 1 + inventoryCount) % inventoryCount;
        lastMove = now;
      }
      else if (yMap > DEADZONE) {  // Down
        selectedItem = (selectedItem + 1) % inventoryCount;
        lastMove = now;
      }
    }
  }

  // Button action
  if (buttonPressed) {
    if (currentScreen == INVENTORY) {
      Serial.print("Used item: ");
      Serial.println(inventoryItems[selectedItem]);

      if (selectedItem == 0) playerHP = min(playerHP + 20, 100);
      if (selectedItem == 1) playerRAD = max(playerRAD - 10, 0);
      if (selectedItem == 2) playerHP = min(playerHP + 5, 100);
    }
  }
}

// ============================
// Display Updates
// ============================
void updateDisplay() {
  switch (currentScreen) {
    case CLOCK:        drawClockScreen(); break;
    case STATUS_SCREEN:drawStatusScreen(); break;
    case INVENTORY:    drawInventoryScreen(); break;
  }
}

void drawClockScreen() {
  tft.setTextSize(2);
  tft.setTextColor(TFT_GREEN, TFT_BLACK);
  tft.setCursor(5, 5);
  tft.print("TIME");

  char buf[20];
  if (rtcAvailable) {
    DateTime now = rtc.now();
    sprintf(buf, "%02d:%02d:%02d", now.hour(), now.minute(), now.second());
  } else {
    int hour = (millis() / 3600000) % 24;
    int minute = (millis() / 60000) % 60;
    int second = (millis() / 1000) % 60;
    sprintf(buf, "%02d:%02d:%02d", hour, minute, second);
  }

  tft.setCursor(40, 100);
  tft.setTextSize(4);
  tft.print(buf);
}

void drawStatusScreen() {
  tft.setTextSize(2);
  tft.setTextColor(TFT_GREEN, TFT_BLACK);
  tft.setCursor(5, 5);
  tft.print("STATUS");

  // Animated Vault Boy
  sprite.createSprite(32, 32);
  sprite.fillSprite(TFT_BLACK);
  sprite.drawBitmap(0, 0, vaultBoyFrames[currentFrame], 32, 32, TFT_GREEN);
  sprite.pushSprite(80, 40);
  sprite.deleteSprite();

  // HP bar
  tft.setCursor(10, 120);
  tft.print("HP:");
  tft.drawRect(60, 120, 100, 10, TFT_GREEN);
  tft.fillRect(60, 120, map(playerHP, 0, 100, 0, 100), 10, TFT_GREEN);

  // RAD bar
  tft.setCursor(10, 150);
  tft.print("RAD:");
  tft.drawRect(60, 150, 100, 10, TFT_GREEN);
  tft.fillRect(60, 150, map(playerRAD, 0, 100, 0, 100), 10, TFT_GREEN);
}

void drawInventoryScreen() {
  tft.setTextSize(2);
  tft.setTextColor(TFT_GREEN, TFT_BLACK);
  tft.setCursor(5, 5);
  tft.print("INVENTORY");

  for (int i = 0; i < inventoryCount; i++) {
    tft.setCursor(10, 50 + i * 30);
    if (i == selectedItem) tft.print("> ");
    else tft.print("  ");
    tft.print(inventoryItems[i]);
  }
}

// ============================
// WiFi + NTP
// ============================
void connectWiFiAndSyncTime() {
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println(" connected.");

  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);

  struct tm timeinfo;
  if (getLocalTime(&timeinfo)) {
    rtc.adjust(DateTime(
      timeinfo.tm_year + 1900,
      timeinfo.tm_mon + 1,
      timeinfo.tm_mday,
      timeinfo.tm_hour,
      timeinfo.tm_min,
      timeinfo.tm_sec
    ));
    Serial.println("RTC updated via NTP");
    rtcAvailable = true;
  } else {
    Serial.println("NTP sync failed");
  }
}
