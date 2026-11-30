#include <WebServer.h>
#include <HTTPClient.h>
#include <SPI.h>
#include <WiFi.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <time.h>
#include <math.h>

// =====================================================
// #OS INFINITE FRONTIER - ESP32 CYBERDECK
// ESP32-WROOM-32 + ST7735 160x128
// =====================================================

#define TFT_CS 15
#define TFT_RST 4
#define TFT_DC 2
#define TFT_MOSI 23
#define TFT_SCLK 18

#define POT_PIN       34
#define BACK_PIN      26
#define SELECT_PIN    27
#define ACTION_PIN    32
#define GEAR_DOWN_PIN 33

#define SCREEN_W 160
#define SCREEN_H 128

Adafruit_ST7735 tft(TFT_CS, TFT_DC, TFT_RST);

// Colours
#define C_BLACK 0x0000
#define C_WHITE 0xFFFF
#define C_CYAN 0x7DFF
#define C_ICE C_CYAN
#define C_ORANGE 0xFD20
#define C_DARK_GREY 0x4208
#define C_PANEL 0x1082
#define C_BLUE 0x001F
#define C_PURPLE 0x781F
#define C_GREEN 0x07E0
#define C_RED 0xF800
#define C_YELLOW 0xFFE0
#define C_GREY 0x8410
#define C_NAVY 0x000F

// Wi-Fi: enter your own details
const char* WIFI_NAME = "YOUR_WIFI_NAME";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

String recipientIP = "192.168.1.100";
WebServer messageServer(80);

// Screens
enum ScreenState {
  BOOT_SCREEN,
  LOCK_SCREEN,
  HOME_SCREEN,
  MENU_SCREEN,
  GAMES_SCREEN,
  FLAPPY_GAME,
  DOOM_GAME,
  RACING_GAME,
  PONG_GAME,
  MESSENGER_SCREEN,
  WIFI_SCREEN,
  CALENDAR_SCREEN,
  SYSTEM_SCREEN,
  SETTINGS_SCREEN,
  ABOUT_SCREEN
};

ScreenState currentScreen = BOOT_SCREEN;

// Passcode
const char PASSCODE[] = "0000";
String enteredCode = "";
bool lockMessage = false;

// Menu
const int MENU_COUNT = 8;

const char* menuNames[MENU_COUNT] = {
  "HOME",
  "GAMES",
  "MESSENGER",
  "WI-FI SCANNER",
  "CALENDAR",
  "SYSTEM INFO",
  "SETTINGS",
  "ABOUT"
};

int menuSelection = 0;
int potPosition = 0;

// Input
bool oldSelect = false;
bool oldBack = false;
bool oldAction = false;

unsigned long lastInput = 0;

// Settings
int brightness = 100;
bool soundEnabled = false;

// Messenger
String inbox[5];
int inboxCount = 0;

String outgoingMessage = "";

const char messageCharacters[] =
  " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,!?";

int characterIndex = 0;
bool composing = false;
bool messageSent = false;

// Flappy
int birdY = 60;
int birdVelocity = 0;
int pipeX = 160;
int pipeGapY = 60;
int flappyScore = 0;

bool flappyOver = false;
unsigned long flappyTimer = 0;

// =====================================================
// RACING GAME
// =====================================================
float raceSpeed = 0.0f;
float raceSteering = 0.0f;
int raceGear = 1;
bool raceClutch = false;
unsigned long raceTimer = 0;
bool oldGearUp = false;
bool oldGearDown = false;

// =====================================================
// PONG GAME
// =====================================================
float pongBallX = 80.0f;
float pongBallY = 62.0f;
float pongVX = 2.2f;
float pongVY = 1.4f;
int pongPlayerY = 54;
int pongAIPaddleY = 54;
int pongPlayerScore = 0;
int pongAIScore = 0;
bool pongRunning = false;
unsigned long pongTimer = 0;

// =====================================================
// DOOM GAME VARIABLES
// =====================================================

#define MAP_W 16
#define MAP_H 16
#define MAX_ENEMIES 3

const char doomMap[MAP_H][MAP_W + 1] = {
  "1111111111111111",
  "1000000000000001",
  "1011100111011101",
  "1000100000010001",
  "1010101111010101",
  "1010001000010001",
  "1011101011110101",
  "1000001000000101",
  "1110101110110101",
  "1000100000100001",
  "1011110110101101",
  "1000000100000001",
  "1011100110111101",
  "1000100000000001",
  "1000000000000001",
  "1111111111111111"
};

float doomX = 1.5f;
float doomY = 1.5f;
float doomAngle = 0.0f;

const float DOOM_FOV = 1.0472f;

float depthBuffer[SCREEN_W];

float enemyX[MAX_ENEMIES];
float enemyY[MAX_ENEMIES];

bool enemyAlive[MAX_ENEMIES] = {
  false, false, false
};

int doomScore = 0;

int previousPot = -1;

unsigned long doomTimer = 0;
unsigned long flashTimer = 0;

bool muzzleFlash = false;

// Enemy spawn locations
const float spawnX[] = {
  6.5f, 12.5f, 2.5f, 8.5f,
  12.5f, 3.5f, 10.5f, 14.5f
};

const float spawnY[] = {
  1.5f, 1.5f, 7.5f, 7.5f,
  9.5f, 13.5f, 13.5f, 13.5f
};

// =====================================================
// FUNCTION DECLARATIONS
// =====================================================

void drawHeader(const String& title);
void drawFooter(const String& msg);
void centerText(const String& msg, int y, uint16_t color, int size = 1);

void drawBoot();
void drawLockScreen();
void drawHome();
void drawMenu();
void drawGames();

void drawMessenger();
void drawComposer();
void drawWiFi();
void drawCalendar();
void drawSystem();
void drawSettings();
void drawAbout();

void handleInput();
void navigateBack();
void launchSelection();
void appSelect();
void appAction();

void startFlappy();
void updateFlappy();
void drawFlappy();

void startRacing();
void updateRacing();
void drawRacing();
void startPong();
void updatePong();
void drawPong();

void startMessengerServer();
void receiveMessage();
void sendMessage();
void updateMessengerDial();
String urlEncode(const String& input);

void animateHome();

// DOOM functions
bool isWall(float x, float y);
float angleDifference(float a, float b);
void spawnRandomEnemy();
void startDoom();
void shootDoom();
void drawDoom();
void updateDoom();

// =====================================================
// SHARED DRAWING FUNCTIONS
// =====================================================

void centerText(
  const String& msg,
  int y,
  uint16_t color,
  int size
) {
  tft.setTextSize(size);
  tft.setTextColor(color);

  int x = (SCREEN_W - msg.length() * 6 * size) / 2;

  tft.setCursor(max(0, x), y);
  tft.print(msg);
}

void drawHeader(const String& title) {
  tft.fillRect(0, 0, SCREEN_W, 19, C_BLACK);
  tft.drawFastHLine(0, 18, SCREEN_W, C_ORANGE);
  tft.drawFastHLine(0, 19, 38, C_ICE);
  tft.fillTriangle(0, 0, 12, 0, 0, 12, C_ORANGE);
  tft.setTextSize(1);
  tft.setTextColor(C_ICE);
  tft.setCursor(7, 6);
  tft.print(title);
}

void drawFooter(const String& msg) {
  tft.drawFastHLine(0, 115, SCREEN_W, C_ORANGE);
  tft.setTextSize(1);
  tft.setTextColor(C_ICE);
  tft.setCursor(4, 119);
  tft.print(msg);
  tft.drawPixel(154, 122, C_ORANGE);
  tft.drawPixel(157, 122, C_ORANGE);
}

// =====================================================
// BOOT AND LOCK SCREEN
// =====================================================

void drawBoot() {
  tft.fillScreen(C_BLACK);
  for (int i = 0; i < 48; i++) {
    tft.drawPixel(random(SCREEN_W), random(SCREEN_H), C_WHITE);
  }
  centerText("#OS", 28, C_ICE, 3);
  centerText("INFINITE FRONTIER", 61, C_ORANGE, 1);
  centerText("CYBERDECK SYSTEM", 75, C_WHITE, 1);
  tft.drawRect(15, 94, 130, 9, C_ICE);
  for (int i = 0; i < 124; i += 4) {
    tft.fillRect(18, 97, i, 3, C_ORANGE);
    delay(16);
  }
  centerText("SYSTEM READY", 112, C_GREEN, 1);
  delay(350);
}

void drawLockScreen() {
  tft.fillScreen(C_BLACK);

  int digit = map(analogRead(POT_PIN), 0, 4095, 0, 9);
  digit = constrain(digit, 0, 9);

  centerText("#OS SECURITY", 10, C_CYAN, 2);
  centerText("ENTER PASSCODE", 35, C_WHITE, 1);

  tft.drawRoundRect(12, 53, 136, 35, 5, C_CYAN);

  String shown = "";

  for (int i = 0; i < 4; i++) {
    shown += (i < enteredCode.length()) ? "* " : "_ ";
  }

  centerText(shown, 60, C_GREEN, 2);
  centerText("POT DIGIT", 96, C_GREY, 1);
  centerText(String(digit), 108, C_YELLOW, 2);

  if (lockMessage) {
    centerText("WRONG CODE", 88, C_RED, 1);
  }
}

// =====================================================
// HOME AND MENUS
// =====================================================

void drawHome() {
  tft.fillScreen(C_BLACK);

  for (int i = 0; i < 45; i++) {
    tft.drawPixel(
      random(SCREEN_W),
      random(20, 108),
      C_WHITE
    );
  }

  tft.fillCircle(119, 56, 24, C_PURPLE);
  tft.drawCircle(119, 56, 29, C_CYAN);
  tft.fillCircle(109, 48, 5, C_BLUE);

  drawHeader("#OS DESKTOP");

  centerText("WELCOME BACK", 30, C_WHITE, 1);

  tft.setTextColor(C_GREEN);
  tft.setCursor(5, 70);
  tft.print("SYSTEM ONLINE");

  tft.setTextColor(C_WHITE);
  tft.setCursor(5, 84);
  tft.print("WiFi: ");
  tft.print(
    WiFi.status() == WL_CONNECTED
      ? "CONNECTED"
      : "OFFLINE"
  );

  tft.drawFastHLine(0, 108, SCREEN_W, C_CYAN);
  centerText("SELECT: OPEN MENU", 115, C_CYAN, 1);
}

void drawMenu() {
  tft.fillScreen(C_BLACK);
  drawHeader("#OS APPLICATIONS");

  for (int i = 0; i < MENU_COUNT; i++) {
    int y = 23 + i * 12;

    if (i == menuSelection) {
      tft.fillRoundRect(3, y - 1, 154, 11, 2, C_CYAN);
      tft.setTextColor(C_BLACK);
    } else {
      tft.setTextColor(C_WHITE);
    }

    tft.setTextSize(1);
    tft.setCursor(8, y);
    tft.print(menuNames[i]);
  }

  centerText("TURN POT TO MOVE", 117, C_GREY, 1);
}

#define GAME_COUNT 4

void drawGames() {
  tft.fillScreen(C_BLACK);
  drawHeader("INFINITE ARCADE");
  const char* names[GAME_COUNT] = {"DOOM FPS", "FLAPPY", "RACING", "PONG"};
  for (int i = 0; i < GAME_COUNT; i++) {
    int y = 27 + i * 21;
    if (i == potPosition) {
      tft.fillRoundRect(7, y, 146, 18, 3, C_ORANGE);
      tft.setTextColor(C_BLACK);
    } else {
      tft.drawRoundRect(7, y, 146, 18, 3, C_ICE);
      tft.setTextColor(C_WHITE);
    }
    tft.setTextSize(1);
    tft.setCursor(17, y + 6);
    tft.print(names[i]);
  }
  drawFooter("RIGHT: LAUNCH");
}

// =====================================================
// NAVIGATION
// =====================================================

void navigateBack() {
  if (currentScreen == MENU_SCREEN) {
    currentScreen = HOME_SCREEN;
    drawHome();
  }

  else if (
    currentScreen == GAMES_SCREEN ||
    currentScreen == MESSENGER_SCREEN ||
    currentScreen == WIFI_SCREEN ||
    currentScreen == CALENDAR_SCREEN ||
    currentScreen == SYSTEM_SCREEN ||
    currentScreen == SETTINGS_SCREEN ||
    currentScreen == ABOUT_SCREEN
  ) {
    currentScreen = MENU_SCREEN;
    composing = false;
    drawMenu();
  }

  else if (
    currentScreen == FLAPPY_GAME ||
    currentScreen == DOOM_GAME ||
    currentScreen == RACING_GAME ||
    currentScreen == PONG_GAME
  ) {
    currentScreen = GAMES_SCREEN;
    drawGames();
  }

  else if (currentScreen != LOCK_SCREEN) {
    currentScreen = HOME_SCREEN;
    drawHome();
  }
}

void launchSelection() {
  switch (menuSelection) {
    case 0:
      currentScreen = HOME_SCREEN;
      drawHome();
      break;

    case 1:
      currentScreen = GAMES_SCREEN;
      potPosition = 0;
      drawGames();
      break;

    case 2:
      currentScreen = MESSENGER_SCREEN;
      composing = false;
      drawMessenger();
      break;

    case 3:
      currentScreen = WIFI_SCREEN;
      drawWiFi();
      break;

    case 4:
      currentScreen = CALENDAR_SCREEN;
      drawCalendar();
      break;

    case 5:
      currentScreen = SYSTEM_SCREEN;
      drawSystem();
      break;

    case 6:
      currentScreen = SETTINGS_SCREEN;
      drawSettings();
      break;

    case 7:
      currentScreen = ABOUT_SCREEN;
      drawAbout();
      break;
  }
}
// =====================================================
// INPUT HANDLING
// =====================================================

void handleInput() {
  int reading = analogRead(POT_PIN);

  bool selectNow = digitalRead(SELECT_PIN) == LOW;
  bool backNow = digitalRead(BACK_PIN) == LOW;
  bool actionNow = digitalRead(ACTION_PIN) == LOW;

  // Pot navigation
  if (
    currentScreen == MENU_SCREEN ||
    currentScreen == GAMES_SCREEN
  ) {
    if (millis() - lastInput > 120) {
      int count =
        currentScreen == MENU_SCREEN
          ? MENU_COUNT
          : GAME_COUNT;

      int pos = map(reading, 0, 4095, 0, count - 1);
      pos = constrain(pos, 0, count - 1);

      if (pos != potPosition) {
        potPosition = pos;

        if (currentScreen == MENU_SCREEN) {
          menuSelection = pos;
          drawMenu();
        } else {
          drawGames();
        }

        lastInput = millis();
      }
    }
  }

  // Lock screen
  if (currentScreen == LOCK_SCREEN) {
    static int previousDigit = -1;

    int digit = constrain(
      map(reading, 0, 4095, 0, 9),
      0, 9
    );

    if (digit != previousDigit) {
      previousDigit = digit;
      drawLockScreen();
    }
  }

  // SELECT
  if (selectNow && !oldSelect) {
    if (currentScreen == LOCK_SCREEN) {
      int digit = constrain(
        map(reading, 0, 4095, 0, 9),
        0, 9
      );

      enteredCode += String(digit);
      lockMessage = false;

      if (enteredCode.length() >= 4) {
        if (enteredCode == PASSCODE) {
          currentScreen = HOME_SCREEN;
          drawHome();
        } else {
          enteredCode = "";
          lockMessage = true;
          drawLockScreen();
        }
      } else {
        drawLockScreen();
      }
    }

    else if (currentScreen == HOME_SCREEN) {
      currentScreen = MENU_SCREEN;
      menuSelection = 0;
      potPosition = 0;
      drawMenu();
    }

    else if (currentScreen == MENU_SCREEN) {
      launchSelection();
    }

    else if (currentScreen == GAMES_SCREEN) {
      if (potPosition == 0) startDoom();
      else if (potPosition == 1) startFlappy();
      else if (potPosition == 2) startRacing();
      else if (potPosition == 3) startPong();
    }

    else {
      appSelect();
    }
  }

  // BACK
  if (
    backNow &&
    !oldBack &&
    currentScreen != LOCK_SCREEN
  ) {
    navigateBack();
  }

  // ACTION
  if (actionNow && !oldAction) {
    appAction();
  }

  oldSelect = selectNow;
  oldBack = backNow;
  oldAction = actionNow;
}

// =====================================================
// FLAPPY BIRD
// =====================================================

void drawFlappy() {
  tft.fillScreen(0x5D9F);

  tft.fillCircle(20, 25, 7, C_WHITE);
  tft.fillCircle(29, 25, 9, C_WHITE);
  tft.fillCircle(39, 25, 7, C_WHITE);

  tft.fillRect(
    pipeX, 0, 18,
    max(0, pipeGapY - 22),
    C_GREEN
  );

  tft.fillRect(
    pipeX - 3,
    pipeGapY - 22,
    24, 6,
    C_GREEN
  );

  tft.fillRect(
    pipeX,
    pipeGapY + 22,
    18,
    max(0, 128 - (pipeGapY + 22)),
    C_GREEN
  );

  tft.fillRect(
    pipeX - 3,
    pipeGapY + 22,
    24, 6,
    C_GREEN
  );

  tft.fillCircle(42, birdY, 7, C_YELLOW);
  tft.drawPixel(45, birdY - 2, C_BLACK);

  tft.fillTriangle(
    47, birdY,
    55, birdY + 3,
    47, birdY + 5,
    C_RED
  );

  tft.setTextColor(C_WHITE);
  tft.setCursor(5, 5);
  tft.print("SCORE:");
  tft.print(flappyScore);

  if (flappyOver) {
    tft.fillRect(15, 43, 130, 40, C_BLACK);
    centerText("GAME OVER", 48, C_RED, 2);
    centerText("ACTION: RESTART", 72, C_WHITE, 1);
  }
}

void startFlappy() {
  currentScreen = FLAPPY_GAME;

  birdY = 60;
  birdVelocity = 0;

  pipeX = 160;
  pipeGapY = random(45, 85);

  flappyScore = 0;
  flappyOver = false;

  flappyTimer = millis();

  drawFlappy();
}

void updateFlappy() {
  if (
    flappyOver ||
    millis() - flappyTimer < 55
  ) return;

  flappyTimer = millis();

  birdVelocity += 1;
  birdY += birdVelocity;

  pipeX -= 3;

  if (pipeX < -25) {
    pipeX = 160;
    pipeGapY = random(45, 85);
    flappyScore++;
  }

  bool inPipe =
    pipeX < 49 &&
    pipeX + 18 > 35;

  bool outsideGap =
    birdY < pipeGapY - 22 ||
    birdY > pipeGapY + 22;

  if (
    birdY < 7 ||
    birdY > 121 ||
    (inPipe && outsideGap)
  ) {
    flappyOver = true;
  }

  drawFlappy();
}

// =====================================================
// #OS RACING - AUTOMATIC ACCELERATION / MANUAL GEARS
// GPIO26 BACK, GPIO27 CLUTCH, GPIO32 GEAR UP,
// GPIO33 GEAR DOWN, GPIO34 STEERING POT
// =====================================================
void startRacing() {
  currentScreen = RACING_GAME;
  raceSpeed = 0.0f;
  raceSteering = 0.0f;
  raceGear = 1;
  raceClutch = false;
  oldGearUp = false;
  oldGearDown = false;
  raceTimer = millis();
  drawRacing();
}

void drawRacing() {
  tft.fillScreen(C_BLACK);
  tft.fillRect(0, 0, SCREEN_W, 46, C_NAVY);
  tft.fillRect(0, 46, SCREEN_W, 82, C_DARK_GREY);
  int center = 80 + (int)(raceSteering * 22.0f);
  tft.fillTriangle(center - 12, 46, center + 12, 46, center + 76, 128, C_GREY);
  tft.fillTriangle(center - 12, 46, center + 76, 128, center - 76, 128, C_GREY);
  tft.drawLine(center - 12, 46, center - 76, 128, C_WHITE);
  tft.drawLine(center + 12, 46, center + 76, 128, C_WHITE);
  for (int i = 0; i < 4; i++) {
    int y = 57 + i * 19;
    int w = 2 + i;
    tft.fillRect(center - w / 2, y, w, 8, C_YELLOW);
  }
  tft.fillRect(0, 0, 160, 19, C_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(C_ICE); tft.setCursor(4, 5); tft.print("SPD");
  tft.setTextColor(C_WHITE); tft.setCursor(27, 5); tft.print((int)raceSpeed);
  tft.setTextColor(C_ORANGE); tft.setCursor(82, 5); tft.print("GEAR");
  tft.setTextColor(C_WHITE); tft.setCursor(117, 5);
  if (raceGear == 0) tft.print("N"); else tft.print(raceGear);
  tft.drawRect(4, 24, 92, 7, C_ICE);
  int bar = constrain((int)(raceSpeed * 0.48f), 0, 88);
  tft.fillRect(6, 26, bar, 3, C_ORANGE);
  tft.setTextColor(raceClutch ? C_GREEN : C_GREY);
  tft.setCursor(105, 24); tft.print(raceClutch ? "CLUTCH" : "DRIVE");
  tft.drawFastHLine(0, 113, 160, C_ORANGE);
  tft.setTextColor(C_ICE); tft.setCursor(3, 118); tft.print("UP/DN: SHIFT");
  tft.setCursor(105, 118); tft.print("R: CLUTCH");
}

void updateRacing() {
  if (millis() - raceTimer < 55) return;
  raceTimer = millis();
  raceClutch = (digitalRead(SELECT_PIN) == LOW);
  bool up = (digitalRead(ACTION_PIN) == LOW);
  bool down = (digitalRead(GEAR_DOWN_PIN) == LOW);
  if (raceClutch && up && !oldGearUp) raceGear = min(6, raceGear + 1);
  if (raceClutch && down && !oldGearDown) raceGear = max(0, raceGear - 1);
  oldGearUp = up;
  oldGearDown = down;
  int pot = analogRead(POT_PIN);
  raceSteering = ((float)pot - 2048.0f) / 2048.0f;
  raceSteering = constrain(raceSteering, -1.0f, 1.0f);
  // Automatic throttle. Clutch disengages drive; neutral coasts.
  if (raceGear == 0 || raceClutch) raceSpeed -= 0.65f;
  else {
    float gearLimit = raceGear * 27.0f;
    if (raceSpeed < gearLimit) raceSpeed += 0.42f;
    else raceSpeed -= 0.10f;
  }
  raceSpeed = constrain(raceSpeed, 0.0f, 162.0f);
  drawRacing();
}

// =====================================================
// PONG
// =====================================================
void startPong() {
  currentScreen = PONG_GAME;
  pongBallX = 80; pongBallY = 62;
  pongVX = random(0, 2) ? 2.2f : -2.2f;
  pongVY = 1.4f;
  pongPlayerScore = 0; pongAIScore = 0;
  pongRunning = false;
  pongTimer = millis();
  drawPong();
}

void drawPong() {
  tft.fillScreen(C_BLACK);
  drawHeader("#OS PONG");
  for (int y = 23; y < 111; y += 8) tft.drawFastVLine(79, y, 4, C_DARK_GREY);
  tft.fillRect(5, pongPlayerY, 4, 22, C_ICE);
  tft.fillRect(151, pongAIPaddleY, 4, 22, C_ORANGE);
  tft.fillCircle((int)pongBallX, (int)pongBallY, 3, C_WHITE);
  tft.setTextColor(C_WHITE); tft.setCursor(54, 25); tft.print(pongPlayerScore);
  tft.setCursor(101, 25); tft.print(pongAIScore);
  drawFooter(pongRunning ? "RIGHT: PAUSE" : "RIGHT: SERVE");
}

void updatePong() {
  if (millis() - pongTimer < 28) return;
  pongTimer = millis();
  int pot = analogRead(POT_PIN);
  pongPlayerY = map(pot, 0, 4095, 25, 99);
  pongPlayerY = constrain(pongPlayerY, 22, 101);
  int target = (int)pongBallY - 11;
  if (pongAIPaddleY < target) pongAIPaddleY += 2;
  if (pongAIPaddleY > target) pongAIPaddleY -= 2;
  pongAIPaddleY = constrain(pongAIPaddleY, 22, 101);
  if (pongRunning) {
    pongBallX += pongVX; pongBallY += pongVY;
    if (pongBallY < 22 || pongBallY > 109) pongVY = -pongVY;
    if (pongBallX < 12 && pongBallY >= pongPlayerY - 2 && pongBallY <= pongPlayerY + 24) pongVX = fabsf(pongVX) + 0.08f;
    if (pongBallX > 148 && pongBallY >= pongAIPaddleY - 2 && pongBallY <= pongAIPaddleY + 24) pongVX = -fabsf(pongVX) - 0.08f;
    if (pongBallX < 0) { pongAIScore++; pongRunning = false; pongBallX = 80; pongBallY = 62; }
    if (pongBallX > 160) { pongPlayerScore++; pongRunning = false; pongBallX = 80; pongBallY = 62; }
  }
  drawPong();
}

// =====================================================
// MESSENGER
// =====================================================

void receiveMessage() {
  if (messageServer.hasArg("text")) {
    String msg = messageServer.arg("text");

    msg.replace("<", "");
    msg.replace(">", "");

    if (inboxCount < 5) {
      inbox[inboxCount++] = msg;
    } else {
      for (int i = 0; i < 4; i++) {
        inbox[i] = inbox[i + 1];
      }

      inbox[4] = msg;
    }

    messageServer.send(
      200,
      "text/plain",
      "Message received"
    );
  } else {
    messageServer.send(
      400,
      "text/plain",
      "Missing message"
    );
  }
}

void startMessengerServer() {
  messageServer.on("/", HTTP_GET, []() {
    messageServer.send(
      200,
      "text/plain",
      "#OS MESSENGER ONLINE"
    );
  });

  messageServer.on(
    "/msg",
    HTTP_GET,
    receiveMessage
  );

  messageServer.begin();
}

String urlEncode(const String& input) {
  const char hex[] = "0123456789ABCDEF";

  String encoded;

  for (size_t i = 0; i < input.length(); i++) {
    uint8_t c = (uint8_t)input[i];

    if (
      (c >= 'A' && c <= 'Z') ||
      (c >= 'a' && c <= 'z') ||
      (c >= '0' && c <= '9') ||
      c == '-' || c == '_' ||
      c == '.' || c == '~'
    ) {
      encoded += (char)c;
    } else {
      encoded += '%';
      encoded += hex[(c >> 4) & 0x0F];
      encoded += hex[c & 0x0F];
    }
  }

  return encoded;
}

void sendMessage() {
  if (
    WiFi.status() != WL_CONNECTED ||
    recipientIP.length() == 0
  ) {
    messageSent = false;
    return;
  }

  HTTPClient http;

  String url =
    "http://" + recipientIP +
    "/msg?text=" + urlEncode(outgoingMessage);

  http.begin(url);

  int response = http.GET();

  messageSent = (response == 200);

  http.end();
}

void drawMessenger() {
  tft.fillScreen(C_BLACK);
  drawHeader("#OS MESSENGER");

  tft.setTextColor(C_GREEN);
  tft.setCursor(5, 27);
  tft.print("THIS DEVICE IP:");

  tft.setTextColor(C_WHITE);
  tft.setCursor(5, 40);

  if (WiFi.status() == WL_CONNECTED) {
    tft.print(WiFi.localIP());
  } else {
    tft.print("OFFLINE");
  }

  tft.setTextColor(C_CYAN);
  tft.setCursor(5, 57);
  tft.print("INBOX:");

  for (int i = 0; i < inboxCount; i++) {
    tft.setTextColor(C_WHITE);
    tft.setCursor(5, 70 + i * 8);
    tft.print(inbox[i].substring(0, 24));
  }

  drawFooter("ACTION: COMPOSE");
}

void drawComposer() {
  tft.fillScreen(C_BLACK);
  drawHeader("NEW MESSAGE");

  tft.setTextColor(C_WHITE);
  tft.setCursor(5, 32);
  tft.print(outgoingMessage.substring(0, 24));

  tft.drawRect(5, 54, 150, 23, C_CYAN);

  char selected =
    messageCharacters[characterIndex];

  centerText(String(selected), 61, C_YELLOW, 2);

  centerText("KNOB: CHARACTER", 88, C_GREY, 1);
  centerText("SELECT: ADD", 100, C_GREY, 1);
  centerText("ACTION: SEND", 112, C_GREEN, 1);
}

void updateMessengerDial() {
  if (
    currentScreen != MESSENGER_SCREEN ||
    !composing
  ) return;

  int maxIndex = strlen(messageCharacters) - 1;

  int index = map(
    analogRead(POT_PIN),
    0, 4095,
    0, maxIndex
  );

  index = constrain(index, 0, maxIndex);

  if (index != characterIndex) {
    characterIndex = index;
    drawComposer();
  }
}

// =====================================================
// WI-FI SCANNER
// =====================================================

void drawWiFi() {
  tft.fillScreen(C_BLACK);
  drawHeader("WI-FI SCANNER");

  centerText("SCANNING...", 25, C_YELLOW, 1);

  tft.setTextColor(C_GREY);
  tft.setCursor(4, 40);
  tft.print("Nearby networks:");

  int count = WiFi.scanNetworks();

  if (count <= 0) {
    centerText("NO NETWORKS FOUND", 68, C_RED, 1);
  } else {
    for (int i = 0; i < min(count, 4); i++) {
      int y = 53 + i * 14;

      tft.setTextColor(C_WHITE);
      tft.setCursor(4, y);
      tft.print(WiFi.SSID(i).substring(0, 17));

      tft.setTextColor(C_GREEN);
      tft.setCursor(116, y);
      tft.print(WiFi.RSSI(i));
    }
  }

  drawFooter("BACK: RETURN");
  WiFi.scanDelete();
}

// =====================================================
// CALENDAR
// =====================================================

void drawCalendar() {
  tft.fillScreen(C_BLACK);
  drawHeader("CALENDAR");

  tft.setTextColor(C_CYAN);
  tft.setCursor(5, 34);
  tft.print("DATE / TIME");

  struct tm timeInfo;

  if (getLocalTime(&timeInfo, 100)) {
    char dateBuffer[24];
    char timeBuffer[16];

    strftime(
      dateBuffer,
      sizeof(dateBuffer),
      "%d-%m-%Y",
      &timeInfo
    );

    strftime(
      timeBuffer,
      sizeof(timeBuffer),
      "%H:%M:%S",
      &timeInfo
    );

    tft.setTextColor(C_WHITE);
    tft.setCursor(5, 55);
    tft.print(dateBuffer);

    tft.setTextColor(C_GREEN);
    tft.setCursor(5, 75);
    tft.print(timeBuffer);
  } else {
    tft.setTextColor(C_YELLOW);
    tft.setCursor(5, 58);
    tft.print("Clock not synced");
  }

  drawFooter("BACK: RETURN");
}

// =====================================================
// SYSTEM INFO
// =====================================================

void drawSystem() {
  tft.fillScreen(C_BLACK);
  drawHeader("SYSTEM STATUS");

  tft.setTextColor(C_WHITE);

  tft.setCursor(5, 29);
  tft.print("CHIP: ESP32");

  tft.setCursor(5, 44);
  tft.print("CPU: ");
  tft.print(ESP.getCpuFreqMHz());
  tft.print(" MHz");

  tft.setCursor(5, 59);
  tft.print("RAM FREE: ");
  tft.print(ESP.getFreeHeap() / 1024);
  tft.print(" KB");

  tft.setCursor(5, 74);
  tft.print("FLASH: ");
  tft.print(
    ESP.getFlashChipSize() / 1024 / 1024
  );
  tft.print(" MB");

  tft.setCursor(5, 89);
  tft.print("WIFI: ");
  tft.print(
    WiFi.status() == WL_CONNECTED
      ? "ONLINE"
      : "OFFLINE"
  );

  drawFooter("BACK: RETURN");
}

// =====================================================
// SETTINGS
// =====================================================

void drawSettings() {
  tft.fillScreen(C_BLACK);
  drawHeader("SETTINGS");

  tft.setTextColor(C_CYAN);
  tft.setCursor(5, 34);
  tft.print("BRIGHTNESS");

  tft.setTextColor(C_WHITE);
  tft.setCursor(5, 53);
  tft.print(brightness);
  tft.print("%");

  tft.drawRect(5, 70, 150, 10, C_WHITE);

  tft.fillRect(
    7, 72,
    brightness * 146 / 100,
    6,
    C_GREEN
  );

  tft.setCursor(5, 91);
  tft.print("SOUND: ");
  tft.print(soundEnabled ? "ON" : "OFF");

  drawFooter("ACTION: SOUND");
}

// =====================================================
// ABOUT
// =====================================================

void drawAbout() {
  tft.fillScreen(C_BLACK);
  drawHeader("ABOUT #OS");

  centerText("#OS V3.1", 34, C_CYAN, 2);
  centerText("ESP32 CYBERDECK", 60, C_WHITE, 1);
  centerText("SPACE EDITION", 77, C_PURPLE, 1);
  centerText("CREATED BY HJH", 96, C_GREEN, 1);

  drawFooter("BACK: RETURN");
}

// =====================================================
// APP CONTROLS
// =====================================================

void appSelect() {
  if (currentScreen == FLAPPY_GAME) {
    birdVelocity = -5;
  }

  else if (currentScreen == PONG_GAME) {
    pongRunning = !pongRunning;
  }

  else if (
    currentScreen == MESSENGER_SCREEN &&
    composing
  ) {
    if (outgoingMessage.length() < 24) {
      outgoingMessage +=
        messageCharacters[characterIndex];
    }

    drawComposer();
  }
}

void appAction() {
  if (currentScreen == RACING_GAME) {
    // Gear buttons are handled continuously in updateRacing().
  }

  else if (currentScreen == PONG_GAME) {
    pongRunning = !pongRunning;
  }

  else if (currentScreen == FLAPPY_GAME) {
    if (flappyOver) {
      startFlappy();
    } else {
      birdVelocity = -5;
    }
  }

  else if (currentScreen == DOOM_GAME) {
    shootDoom();
  }

  else if (currentScreen == MESSENGER_SCREEN) {
    if (!composing) {
      composing = true;
      outgoingMessage = "";
      characterIndex = 0;
      drawComposer();
    } else {
      sendMessage();

      composing = false;
      drawMessenger();

      centerText(
        messageSent ? "SENT" : "SEND FAILED",
        101,
        messageSent ? C_GREEN : C_RED,
        1
      );
    }
  }

  else if (currentScreen == SETTINGS_SCREEN) {
    soundEnabled = !soundEnabled;
    drawSettings();
  }
}
// =====================================================
// DOOM MAP HELPERS
// =====================================================

bool isWall(float x, float y) {
  int mapX = (int)x;
  int mapY = (int)y;

  if (
    mapX < 0 ||
    mapY < 0 ||
    mapX >= MAP_W ||
    mapY >= MAP_H
  ) {
    return true;
  }

  return doomMap[mapY][mapX] != '0';
}

float angleDifference(float a, float b) {
  float difference = a - b;

  while (difference > PI) {
    difference -= TWO_PI;
  }

  while (difference < -PI) {
    difference += TWO_PI;
  }

  return difference;
}

// =====================================================
// RANDOM ENEMY SPAWNING
// =====================================================

void spawnRandomEnemy() {
  for (int i = 0; i < MAX_ENEMIES; i++) {
    if (enemyAlive[i]) continue;

    for (int attempt = 0; attempt < 30; attempt++) {
      int index = random(0, 8);

      float x = spawnX[index];
      float y = spawnY[index];

      float dx = x - doomX;
      float dy = y - doomY;

      if (sqrtf(dx * dx + dy * dy) < 3.0f) {
        continue;
      }

      bool occupied = false;

      for (int j = 0; j < MAX_ENEMIES; j++) {
        if (!enemyAlive[j]) continue;

        float ex = enemyX[j] - x;
        float ey = enemyY[j] - y;

        if (sqrtf(ex * ex + ey * ey) < 1.5f) {
          occupied = true;
          break;
        }
      }

      if (occupied) continue;

      enemyX[i] = x;
      enemyY[i] = y;
      enemyAlive[i] = true;

      break;
    }

    return;
  }
}

// =====================================================
// START DOOM
// =====================================================

void startDoom() {
  currentScreen = DOOM_GAME;

  doomX = 1.5f;
  doomY = 1.5f;
  doomAngle = 0.0f;

  doomScore = 0;

  for (int i = 0; i < MAX_ENEMIES; i++) {
    enemyAlive[i] = false;
  }

  spawnRandomEnemy();
  spawnRandomEnemy();
  spawnRandomEnemy();

  previousPot = analogRead(POT_PIN);

  doomTimer = millis();
  flashTimer = 0;
  muzzleFlash = false;

  drawDoom();
}

// =====================================================
// SHOOTING
// =====================================================

void shootDoom() {
  muzzleFlash = true;
  flashTimer = millis();

  int target = -1;
  float closestDistance = 1000.0f;

  for (int i = 0; i < MAX_ENEMIES; i++) {
    if (!enemyAlive[i]) continue;

    float dx = enemyX[i] - doomX;
    float dy = enemyY[i] - doomY;

    float distance = sqrtf(dx * dx + dy * dy);

    float enemyAngle = atan2f(dy, dx);

    float difference =
      angleDifference(enemyAngle, doomAngle);

    if (fabsf(difference) < DOOM_FOV / 10.0f &&
        distance < 8.0f) {

      bool blocked = false;

      for (float d = 0.2f; d < distance; d += 0.15f) {
        float checkX =
          doomX + cosf(doomAngle) * d;

        float checkY =
          doomY + sinf(doomAngle) * d;

        if (isWall(checkX, checkY)) {
          blocked = true;
          break;
        }
      }

      if (!blocked && distance < closestDistance) {
        closestDistance = distance;
        target = i;
      }
    }
  }

  if (target >= 0) {
    enemyAlive[target] = false;
    doomScore++;
  }

  drawDoom();
}

// =====================================================
// DOOM RAYCASTING DISPLAY
// =====================================================

void drawDoom() {
  // Sky and floor
  tft.fillRect(0, 0, SCREEN_W, 64, C_NAVY);
  tft.fillRect(0, 64, SCREEN_W, 64, 0x4208);

  // Wall rays
  for (int x = 0; x < SCREEN_W; x++) {
    float rayAngle =
      doomAngle - DOOM_FOV / 2.0f +
      ((float)x / SCREEN_W) * DOOM_FOV;

    float rayX = cosf(rayAngle);
    float rayY = sinf(rayAngle);

    float distance = 0.05f;

    while (distance < 12.0f) {
      float checkX = doomX + rayX * distance;
      float checkY = doomY + rayY * distance;

      if (isWall(checkX, checkY)) {
        break;
      }

      distance += 0.04f;
    }

    float correctedDistance =
      distance * cosf(rayAngle - doomAngle);

    correctedDistance = max(
      0.1f,
      correctedDistance
    );

    depthBuffer[x] = correctedDistance;

    int wallHeight =
      (int)(100.0f / correctedDistance);

    wallHeight = constrain(wallHeight, 2, 128);

    int wallTop =
      (SCREEN_H - wallHeight) / 2;

    uint16_t wallColor =
      correctedDistance < 2.0f
        ? C_GREY
        : C_BLUE;

    tft.drawFastVLine(
      x,
      wallTop,
      wallHeight,
      wallColor
    );
  }

  // Enemies
  for (int i = 0; i < MAX_ENEMIES; i++) {
    if (!enemyAlive[i]) continue;

    float dx = enemyX[i] - doomX;
    float dy = enemyY[i] - doomY;

    float distance = sqrtf(dx * dx + dy * dy);

    float enemyAngle = atan2f(dy, dx);

    float difference =
      angleDifference(enemyAngle, doomAngle);

    if (fabsf(difference) > DOOM_FOV / 2.0f) {
      continue;
    }

    int screenX =
      SCREEN_W / 2 +
      (int)(difference / DOOM_FOV * SCREEN_W);

    if (
      screenX < 0 ||
      screenX >= SCREEN_W
    ) {
      continue;
    }

    if (distance > depthBuffer[screenX]) {
      continue;
    }

    int size = constrain(
      (int)(38.0f / distance),
      5, 35
    );

    int enemyYPos =
      SCREEN_H / 2 - size / 2;

    tft.fillCircle(
      screenX,
      enemyYPos + size / 3,
      max(2, size / 3),
      C_RED
    );

    tft.fillRect(
      screenX - size / 4,
      enemyYPos + size / 2,
      size / 2,
      size / 2,
      C_PURPLE
    );

    tft.drawPixel(
      screenX - 2,
      enemyYPos + size / 3,
      C_YELLOW
    );

    tft.drawPixel(
      screenX + 2,
      enemyYPos + size / 3,
      C_YELLOW
    );
  }

  // Crosshair
  tft.drawFastHLine(
    76, 63, 9, C_WHITE
  );

  tft.drawFastVLine(
    80, 59, 9, C_WHITE
  );

  // Weapon
  tft.fillRoundRect(
    65, 103, 30, 25, 4, C_GREY
  );

  tft.fillRect(
    73, 96, 14, 15, C_WHITE
  );

  if (muzzleFlash) {
    tft.fillTriangle(
      72, 96,
      88, 96,
      80, 78,
      C_YELLOW
    );
  }

  // HUD
  tft.fillRect(0, 0, SCREEN_W, 12, C_BLACK);

  tft.setTextSize(1);
  tft.setTextColor(C_CYAN);
  tft.setCursor(3, 2);
  tft.print("#OS DOOM");

  tft.setTextColor(C_WHITE);
  tft.setCursor(105, 2);
  tft.print("K:");
  tft.print(doomScore);

  tft.drawFastHLine(
    0, 114, SCREEN_W, C_CYAN
  );

  tft.setTextColor(C_WHITE);
  tft.setCursor(3, 117);
  tft.print("SELECT: MOVE");

  tft.setCursor(105, 117);
  tft.print("BACK: EXIT");
}

// =====================================================
// DOOM UPDATE
// =====================================================

void updateDoom() {
  if (millis() - doomTimer < 55) {
    return;
  }

  doomTimer = millis();

  // Potentiometer turning
  int currentPot = analogRead(POT_PIN);

  if (previousPot >= 0) {
    int difference = currentPot - previousPot;

    // Reduced sensitivity
    if (abs(difference) > 4) {
      doomAngle += difference * 0.0007f;
    }
  }

  previousPot = currentPot;

  // Keep angle within range
  while (doomAngle > PI) {
    doomAngle -= TWO_PI;
  }

  while (doomAngle < -PI) {
    doomAngle += TWO_PI;
  }

  // SELECT held = move forward
  if (digitalRead(SELECT_PIN) == LOW) {
    float nextX =
      doomX + cosf(doomAngle) * 0.08f;

    float nextY =
      doomY + sinf(doomAngle) * 0.08f;

    if (!isWall(nextX, doomY)) {
      doomX = nextX;
    }

    if (!isWall(doomX, nextY)) {
      doomY = nextY;
    }
  }

  // Respawn enemies when slots are available
  static unsigned long spawnTimer = 0;

  if (millis() - spawnTimer > 4000) {
    spawnTimer = millis();
    spawnRandomEnemy();
  }

  // Muzzle flash timer
  if (
    muzzleFlash &&
    millis() - flashTimer > 100
  ) {
    muzzleFlash = false;
  }

  drawDoom();
}

// =====================================================
// HOME STAR ANIMATION
// =====================================================

void animateHome() {
  static unsigned long previousStar = 0;

  if (millis() - previousStar < 350) {
    return;
  }

  previousStar = millis();

  if (currentScreen == HOME_SCREEN) {
    tft.drawPixel(
      random(SCREEN_W),
      random(20, 108),
      C_CYAN
    );
  }
}

// =====================================================
// SETUP
// =====================================================

void setup() {
  Serial.begin(115200);

  pinMode(POT_PIN, INPUT);
  pinMode(BACK_PIN, INPUT_PULLUP);
  pinMode(SELECT_PIN, INPUT_PULLUP);
  pinMode(ACTION_PIN, INPUT_PULLUP);
  pinMode(GEAR_DOWN_PIN, INPUT_PULLUP);

  analogReadResolution(12);

  randomSeed(analogRead(35));

  SPI.begin(
    TFT_SCLK,
    -1,
    TFT_MOSI,
    TFT_CS
  );

  tft.initR(INITR_BLACKTAB);
  tft.setRotation(1);
  tft.fillScreen(C_BLACK);

  currentScreen = BOOT_SCREEN;
  drawBoot();

  currentScreen = LOCK_SCREEN;
  drawLockScreen();

  WiFi.mode(WIFI_STA);

  if (
    String(WIFI_NAME) != "YOUR_WIFI_NAME" &&
    String(WIFI_PASSWORD) != "YOUR_WIFI_PASSWORD"
  ) {
    WiFi.begin(WIFI_NAME, WIFI_PASSWORD);

    unsigned long startTime = millis();

    while (
      WiFi.status() != WL_CONNECTED &&
      millis() - startTime < 10000
    ) {
      delay(250);
    }
  }

  if (WiFi.status() == WL_CONNECTED) {
    startMessengerServer();

    // India Standard Time
    configTzTime(
      "IST-5:30",
      "pool.ntp.org",
      "time.google.com"
    );
  }
}

// =====================================================
// MAIN LOOP
// =====================================================

void loop() {
  handleInput();

  if (WiFi.status() == WL_CONNECTED) {
    messageServer.handleClient();
  }

  updateMessengerDial();

  if (currentScreen == HOME_SCREEN) {
    animateHome();
  }

  if (currentScreen == FLAPPY_GAME) {
    updateFlappy();  
  }

  if (currentScreen == DOOM_GAME) {
    updateDoom();
  }

  if (currentScreen == RACING_GAME) {
    updateRacing();
  }

  if (currentScreen == PONG_GAME) {
    updatePong();
  }

  delay(10);
}

