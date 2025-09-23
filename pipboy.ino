#include <TFT_eSPI.h>
#include <SPI.h>
#include <Wire.h>
#include <RTClib.h>
#include <WiFi.h>
#include "time.h"
#include "wifi_config.h"

// ============================
// Hardware Pins & Configuration
// ============================
constexpr uint8_t VRX_PIN = 1;
constexpr uint8_t VRY_PIN = 2;
constexpr uint8_t SW_PIN  = 3;

constexpr int ANALOG_MIN = 0;
constexpr int ANALOG_MAX = 4095;
constexpr int ANALOG_RANGE_MIN = -512;
constexpr int ANALOG_RANGE_MAX = 511;

constexpr unsigned long JOYSTICK_NAVIGATION_COOLDOWN_MS = 200;
constexpr unsigned long ANIMATION_INTERVAL_MS = 500;

// Allow per-axis deadzone calibration.
struct JoystickConfig {
  int16_t deadzoneX;
  int16_t deadzoneY;
};

JoystickConfig joystickConfig{100, 100};

// ============================
// TFT Setup
// ============================
TFT_eSPI tft = TFT_eSPI();
TFT_eSprite sprite = TFT_eSprite(&tft);
bool spriteReady = false;

enum class ScreenState : uint8_t { Clock, Status, Inventory, Count };
ScreenState currentScreen = ScreenState::Clock;

// ============================
// RTC Setup
// ============================
RTC_DS1307 rtc;
bool rtcInitialized = false;
bool rtcAvailable = false;
bool timeSyncWarning = false;

// WiFi + NTP (adjust for your WiFi SSID/PASS)
constexpr const char* ssid     = WIFI_SSID;
constexpr const char* password = WIFI_PASSWORD;
constexpr const char* ntpServer = "pool.ntp.org";
constexpr long  gmtOffset_sec = 0;      // adjust to your timezone
constexpr int   daylightOffset_sec = 3600;
constexpr unsigned long WIFI_CONNECT_TIMEOUT_MS = 15000;
constexpr unsigned long WIFI_RETRY_DELAY_MS = 500;
constexpr uint32_t NTP_SYNC_TIMEOUT_MS = 5000;

// ============================
// Inventory Data
// ============================
struct InventoryItem {
  const char* name;
  int hpDelta;
  int radDelta;
};

constexpr InventoryItem inventoryItems[] = {
  { "STIMPACK", 20, 0 },
  { "RAD-X", 0, -10 },
  { "NUKA-COLA", 5, 0 },
  { "BOTTLECAPS", 0, 0 }
};

constexpr int INVENTORY_COUNT = sizeof(inventoryItems) / sizeof(inventoryItems[0]);
int selectedItem = 0;

// ============================
// Player Status
// ============================
struct PlayerStats {
  int hp;
  int rad;
};

constexpr int MIN_STAT = 0;
constexpr int MAX_STAT = 100;

PlayerStats playerStats{80, 20};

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
constexpr int vaultBoyFrameCount = 3;
int currentFrame = 0;

// ============================
// Forward Declarations
// ============================
void updateAnimation(unsigned long now);
void handleJoystickInput(unsigned long now);
void updateDisplay();
void drawClockScreen(bool forceFullRedraw);
void drawStatusScreen(bool forceFullRedraw);
void drawInventoryScreen(bool forceFullRedraw);
void drawDiagnosticScreen();
void drawInventoryRow(int index, bool isSelected);
void useSelectedItem();

// ============================
// Setup
// ============================
void setup() {
  Serial.begin(115200);

  // TFT init
  tft.init();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);

  if (sprite.createSprite(32, 32) != nullptr) {
    spriteReady = true;
  } else {
    Serial.println("Failed to allocate sprite for Vault Boy animation.");
  }

  pinMode(SW_PIN, INPUT_PULLUP);

  // RTC init
  if (rtc.begin()) {
    rtcInitialized = true;
    rtcAvailable = rtc.isrunning();
    if (!rtcAvailable) {
      rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
      rtcAvailable = true;
    }
  } else {
    Serial.println("RTC initialization failed; falling back to unsynced time.");
    timeSyncWarning = true;
  }

  // WiFi + NTP sync
  connectWiFiAndSyncTime();
}

// ============================
// Main Loop
// ============================
void loop() {
  const unsigned long now = millis();
  updateAnimation(now);
  handleJoystickInput(now);
  updateDisplay();
}

void updateAnimation(unsigned long now) {
  static unsigned long lastAnim = 0;
  if (now - lastAnim >= ANIMATION_INTERVAL_MS) {
    currentFrame = (currentFrame + 1) % vaultBoyFrameCount;
    lastAnim = now;
  }
}

// ============================
// Input Handling
// ============================
void handleJoystickInput(unsigned long now) {
  const int xValue = analogRead(VRX_PIN);
  const int yValue = analogRead(VRY_PIN);
  const bool buttonPressed = (digitalRead(SW_PIN) == LOW);

  const int xMap = map(xValue, ANALOG_MIN, ANALOG_MAX, ANALOG_RANGE_MIN, ANALOG_RANGE_MAX);
  const int yMap = map(yValue, ANALOG_MIN, ANALOG_MAX, ANALOG_RANGE_MIN, ANALOG_RANGE_MAX);

  static unsigned long lastMove = 0;
  static bool lastButtonState = false;

  if (now - lastMove > JOYSTICK_NAVIGATION_COOLDOWN_MS) {
    if (xMap < -joystickConfig.deadzoneX) {
      switch (currentScreen) {
        case ScreenState::Status:
          currentScreen = ScreenState::Clock;
          lastMove = now;
          break;
        case ScreenState::Inventory:
          currentScreen = ScreenState::Status;
          lastMove = now;
          break;
        default:
          break;
      }
    } else if (xMap > joystickConfig.deadzoneX) {
      switch (currentScreen) {
        case ScreenState::Clock:
          currentScreen = ScreenState::Status;
          lastMove = now;
          break;
        case ScreenState::Status:
          currentScreen = ScreenState::Inventory;
          lastMove = now;
          break;
        default:
          break;
      }
    }

    if (currentScreen == ScreenState::Inventory) {
      if (yMap < -joystickConfig.deadzoneY) {
        selectedItem = (selectedItem - 1 + INVENTORY_COUNT) % INVENTORY_COUNT;
        lastMove = now;
      } else if (yMap > joystickConfig.deadzoneY) {
        selectedItem = (selectedItem + 1) % INVENTORY_COUNT;
        lastMove = now;
      }
    }
  }

  const bool justPressed = buttonPressed && !lastButtonState;
  lastButtonState = buttonPressed;

  if (justPressed && currentScreen == ScreenState::Inventory) {
    useSelectedItem();
  }
}

// ============================
// Display Updates
// ============================
void updateDisplay() {
  static ScreenState lastScreen = ScreenState::Count;
  const bool screenChanged = currentScreen != lastScreen;
  if (screenChanged) {
    tft.fillScreen(TFT_BLACK);
    lastScreen = currentScreen;
  }

  switch (currentScreen) {
    case ScreenState::Clock:
      drawClockScreen(screenChanged);
      break;
    case ScreenState::Status:
      drawStatusScreen(screenChanged);
      break;
    case ScreenState::Inventory:
      drawInventoryScreen(screenChanged);
      break;
    default:
      drawDiagnosticScreen();
      break;
  }
}

void drawClockScreen(bool forceFullRedraw) {
  static int lastSecond = -1;
  static bool warningDisplayed = false;

  if (forceFullRedraw) {
    lastSecond = -1;
    warningDisplayed = false;
    tft.setTextSize(2);
    tft.setTextColor(TFT_GREEN, TFT_BLACK);
    tft.setCursor(5, 5);
    tft.print("TIME");
  }

  int hour = 0;
  int minute = 0;
  int second = 0;

  if (rtcAvailable) {
    const DateTime now = rtc.now();
    hour = now.hour();
    minute = now.minute();
    second = now.second();
  } else {
    const unsigned long elapsed = millis();
    hour = (elapsed / 3600000UL) % 24;
    minute = (elapsed / 60000UL) % 60;
    second = (elapsed / 1000UL) % 60;
  }

  if (forceFullRedraw || second != lastSecond) {
    char buf[20];
    sprintf(buf, "%02d:%02d:%02d", hour, minute, second);
    tft.setTextColor(TFT_GREEN, TFT_BLACK);
    tft.setTextSize(4);
    tft.setCursor(40, 100);
    tft.print(buf);
    lastSecond = second;
  }

  const bool showWarning = timeSyncWarning || !rtcAvailable;
  if (forceFullRedraw || warningDisplayed != showWarning) {
    tft.setTextSize(1);
    tft.setTextColor(TFT_GREEN, TFT_BLACK);
    tft.setCursor(5, 220);
    if (showWarning) {
      tft.print("TIME NOT SYNCED");
    } else {
      tft.print("                ");
    }
    warningDisplayed = showWarning;
  }
}

void drawStatusScreen(bool forceFullRedraw) {
  static int lastHP = -1;
  static int lastRAD = -1;
  static int lastFrame = -1;

  if (forceFullRedraw) {
    lastHP = -1;
    lastRAD = -1;
    lastFrame = -1;
    tft.setTextSize(2);
    tft.setTextColor(TFT_GREEN, TFT_BLACK);
    tft.setCursor(5, 5);
    tft.print("STATUS");

    tft.setCursor(10, 120);
    tft.print("HP:");
    tft.drawRect(60, 120, 100, 10, TFT_GREEN);

    tft.setCursor(10, 150);
    tft.print("RAD:");
    tft.drawRect(60, 150, 100, 10, TFT_GREEN);
  }

  if (spriteReady && (forceFullRedraw || currentFrame != lastFrame)) {
    sprite.fillSprite(TFT_BLACK);
    sprite.drawBitmap(0, 0, vaultBoyFrames[currentFrame], 32, 32, TFT_GREEN);
    sprite.pushSprite(80, 40);
    lastFrame = currentFrame;
  } else if (!spriteReady && forceFullRedraw) {
    tft.setTextSize(1);
    tft.setTextColor(TFT_GREEN, TFT_BLACK);
    tft.setCursor(60, 40);
    tft.print("Sprite unavailable");
  }

  if (forceFullRedraw || playerStats.hp != lastHP) {
    tft.fillRect(61, 121, 98, 8, TFT_BLACK);
    const int hpWidth = map(playerStats.hp, MIN_STAT, MAX_STAT, 0, 98);
    tft.fillRect(61, 121, hpWidth, 8, TFT_GREEN);
    lastHP = playerStats.hp;
  }

  if (forceFullRedraw || playerStats.rad != lastRAD) {
    tft.fillRect(61, 151, 98, 8, TFT_BLACK);
    const int radWidth = map(playerStats.rad, MIN_STAT, MAX_STAT, 0, 98);
    tft.fillRect(61, 151, radWidth, 8, TFT_GREEN);
    lastRAD = playerStats.rad;
  }
}

void drawInventoryScreen(bool forceFullRedraw) {
  static int lastSelected = -1;

  if (forceFullRedraw) {
    lastSelected = -1;
    tft.setTextSize(2);
    tft.setTextColor(TFT_GREEN, TFT_BLACK);
    tft.setCursor(5, 5);
    tft.print("INVENTORY");

    for (int i = 0; i < INVENTORY_COUNT; ++i) {
      drawInventoryRow(i, i == selectedItem);
    }
  } else if (selectedItem != lastSelected) {
    if (lastSelected >= 0 && lastSelected < INVENTORY_COUNT) {
      drawInventoryRow(lastSelected, false);
    }
    drawInventoryRow(selectedItem, true);
  }

  lastSelected = selectedItem;
}

void drawInventoryRow(int index, bool isSelected) {
  const int y = 50 + index * 30;
  tft.setTextSize(2);
  tft.setTextColor(TFT_GREEN, TFT_BLACK);
  tft.setCursor(10, y);
  tft.print(isSelected ? "> " : "  ");
  tft.print(inventoryItems[index].name);
}

void drawDiagnosticScreen() {
  tft.setTextSize(2);
  tft.setTextColor(TFT_RED, TFT_BLACK);
  tft.setCursor(5, 5);
  tft.print("UNKNOWN SCREEN");
}

void useSelectedItem() {
  const InventoryItem& item = inventoryItems[selectedItem];
  Serial.print("Used item: ");
  Serial.println(item.name);

  playerStats.hp = constrain(playerStats.hp + item.hpDelta, MIN_STAT, MAX_STAT);
  playerStats.rad = constrain(playerStats.rad + item.radDelta, MIN_STAT, MAX_STAT);
}

// ============================
// WiFi + NTP
// ============================
void connectWiFiAndSyncTime() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  const unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - start) < WIFI_CONNECT_TIMEOUT_MS) {
    delay(WIFI_RETRY_DELAY_MS);
    Serial.print(".");
  }

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println(" failed.");
    timeSyncWarning = !rtcAvailable;
    return;
  }

  Serial.println(" connected.");

  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);

  struct tm timeinfo;
  if (getLocalTime(&timeinfo, NTP_SYNC_TIMEOUT_MS)) {
    if (rtcInitialized) {
      rtc.adjust(DateTime(
        timeinfo.tm_year + 1900,
        timeinfo.tm_mon + 1,
        timeinfo.tm_mday,
        timeinfo.tm_hour,
        timeinfo.tm_min,
        timeinfo.tm_sec
      ));
      rtcAvailable = true;
      timeSyncWarning = false;
      Serial.println("RTC updated via NTP");
    } else {
      Serial.println("RTC not initialized; unable to persist NTP time.");
      timeSyncWarning = true;
    }
  } else {
    Serial.println("NTP sync failed");
    timeSyncWarning = !rtcAvailable;
  }
}

// ============================
// Joystick Calibration Helper
// ============================
void setJoystickDeadzone(int16_t x, int16_t y) {
  joystickConfig.deadzoneX = (x < 0) ? 0 : x;
  joystickConfig.deadzoneY = (y < 0) ? 0 : y;
}
