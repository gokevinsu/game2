#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Preferences.h>
#include "USB.h"
#include "USBHIDMouse.h"

USBHIDMouse Mouse;
Adafruit_SSD1306 display(128, 64, &Wire, -1);
Preferences preferences;
#define ARRAY_LENGTH(x) (sizeof(x) / sizeof(x[0]))
void drawLoadingScreen(unsigned long durationMs);
void printCenteredText(String text, uint8_t size);
uint8_t mouseSensitivity = 5;
uint8_t scrollSensitivity = 1;
bool mouseAccelerationEnabled = false;
uint8_t mouseAccelerationRate = 5;
bool orientationFlipped = false;
bool settingsDirty = false;
uint16_t flappyHighScore = 0;

void loadSettingsFromNVS() {
  preferences.begin("game_cfg", true);
  mouseSensitivity = preferences.getUChar("mouseSens", 5);
  scrollSensitivity = preferences.getUChar("scrollSens", 1);
  mouseAccelerationEnabled = preferences.getBool("mouseAccel", false);
  mouseAccelerationRate = preferences.getUChar("mouseAccelRate", 5);
  orientationFlipped = preferences.getBool("flipOrient", false);
  if (mouseAccelerationRate < 1 || mouseAccelerationRate > 10) {
    mouseAccelerationRate = 5;
  }
  flappyHighScore = preferences.getUShort("flappyHigh", 0);
  preferences.end();
}

void saveSettingsToNVS() {
  preferences.begin("game_cfg", false);
  preferences.putUChar("mouseSens", mouseSensitivity);
  preferences.putUChar("scrollSens", scrollSensitivity);
  preferences.putBool("mouseAccel", mouseAccelerationEnabled);
  preferences.putUChar("mouseAccelRate", mouseAccelerationRate);
  preferences.putBool("flipOrient", orientationFlipped);
  preferences.putUShort("flappyHigh", flappyHighScore);
  preferences.end();
  settingsDirty = false;
}

const uint8_t ru = 12;
const uint8_t rd = 10;
const uint8_t rl = 11;
const uint8_t rr = 13;
const uint8_t rs = 9;

const uint8_t lu = 5;
const uint8_t ld = 7;
const uint8_t ll = 4;
const uint8_t lr = 6;
const uint8_t ls = 15;

uint8_t mappedButtonPin(uint8_t pin) {
  if (!orientationFlipped) {
    return pin;
  }
  if (pin == ru) return ld;
  if (pin == rd) return lu;
  if (pin == rl) return lr;
  if (pin == rr) return ll;
  if (pin == rs) return ls;
  if (pin == lu) return rd;
  if (pin == ld) return ru;
  if (pin == ll) return rr;
  if (pin == lr) return rl;
  if (pin == ls) return rs;
  return pin;
}

int readButton(uint8_t pin) {
  return digitalRead(mappedButtonPin(pin));
}

unsigned long cnt = 0;
struct FlappyPipe {
  int x;
  int gapY;
  int gapHeight;
};

bool flappyStarted = false;
bool flappyGameOver = false;
bool flappyPaused = false;
int flappyBirdY = 0;
int flappyBirdVy = 0;
int flappyScore = 0;
unsigned long flappyLastFrame = 0;
unsigned long flappyPauseUntil = 0;
FlappyPipe flappyPipes[3];

void startFlappyGame() {
  flappyStarted = true;
  flappyGameOver = false;
  flappyBirdY = 0;
  flappyBirdVy = 0;
  flappyScore = 0;
  flappyLastFrame = millis();
  flappyPaused = true;
  flappyPauseUntil = millis() + 1400;
  for (int i = 0; i < 3; i++) {
    flappyPipes[i].x = 90 + i * 58;
    flappyPipes[i].gapY = random(4, 19);
    flappyPipes[i].gapHeight = 36;
  }
}

bool flappyCollides(int pipeX, int pipeGapY, int pipeGapHeight) {
  int birdLeft = 20;
  int birdRight = 28;
  int birdTop = flappyBirdY;
  int birdBottom = flappyBirdY + 8;
  if (birdRight >= pipeX && birdLeft <= pipeX + 6) {
    if (birdTop < pipeGapY || birdBottom > pipeGapY + pipeGapHeight) {
      return true;
    }
  }
  return birdBottom >= 54;
}

void drawFlappyBird() {
  int y = flappyBirdY;
  bool wingsUp = (millis() / 120) % 2 == 0;
  if (wingsUp) {
    display.fillTriangle(20, y + 4, 23, y, 26, y + 4, SSD1306_WHITE);
    display.drawLine(22, y + 4, 23, y + 2, SSD1306_BLACK);
  } else {
    display.fillTriangle(20, y + 4, 23, y + 8, 26, y + 4, SSD1306_WHITE);
    display.drawLine(22, y + 4, 23, y + 6, SSD1306_BLACK);
  }
  display.fillTriangle(20, y + 4, 17, y + 2, 18, y + 6, SSD1306_WHITE);
  display.fillRoundRect(19, y + 3, 9, 5, 2, SSD1306_WHITE);
  display.fillCircle(26, y + 3, 3, SSD1306_WHITE);
  display.drawPixel(27, y + 2, SSD1306_BLACK);
  display.fillTriangle(28, y + 3, 31, y + 4, 28, y + 5, SSD1306_WHITE);
}

void drawFlappyGame(bool showPausePrompt = false) {
  display.clearDisplay();
  display.drawLine(0, 54, 127, 54, SSD1306_WHITE);
  for (int i = 0; i < 3; i++) {
    int x = flappyPipes[i].x;
    int gapY = flappyPipes[i].gapY;
    int gapH = flappyPipes[i].gapHeight;
    display.fillRect(x, 0, 6, gapY, SSD1306_WHITE);
    int lowerPipeY = gapY + gapH;
    if (lowerPipeY < 54) {
      display.fillRect(x, lowerPipeY, 6, 54 - lowerPipeY, SSD1306_WHITE);
    }
  }
  drawFlappyBird();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(2, 56);
  display.print("Score:");
  display.print(flappyScore);
  display.setCursor(72, 56);
  display.print("Hi:");
  display.print(flappyHighScore);
  if (showPausePrompt) {
    display.setCursor(24, 18);
    display.print("Ready?");
  }
  display.display();
}

void drawFlappyGameOver() {
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(20, 10);
  display.print("OVER");
  display.setTextSize(1);
  display.setCursor(10, 34);
  display.print("Score:");
  display.print(flappyScore);
  display.setCursor(10, 46);
  display.print("RS=Retry  LS=Menu");
  display.display();
}


const String modes[6]{ "menu", "DinoGame", "Tetris", "FlappyBird", "Mouse", "Settings" };
int mode = 0;
bool waitForMenuRelease = false;
const String viewingModes[5]{ "DinoGame", "Tetris", "FlappyBird", "Mouse", "Settings" };
int viewingMode = 0;
const String SettingsOptions[6]{ "Mouse Sensitivity", "Scroll Sensitivity", "Mouse Accel", "Accel Rate", "Flip Screen & Buttons", "Back" };
int settingsOption = 0;
bool waitForSettingsRelease = false;
const String viewingSettingsOptions[6]{ "Mouse Sensitivity", "Scroll Sensitivity", "Mouse Accel", "Accel Rate", "Flip Screen & Buttons", "Back" };
int viewingSettingsOption = 0;

//function pointer array for settings--------------------------------
typedef void (*settingsFunctions)();

void returnToSettings() {
  settingsOption = 0;
  waitForSettingsRelease = true;
}

void changeMouseSensitivity() {
  if (cnt % 20 == 0) {
    if(readButton(ru) == LOW){
      mouseSensitivity++;
      if(mouseSensitivity > 10){
        mouseSensitivity = 10;
      }
      settingsDirty = true;
    }
    if(readButton(rd) == LOW){
      mouseSensitivity--;
      if(mouseSensitivity < 1){
        mouseSensitivity = 1;
      }
      settingsDirty = true;
    }
    if(readButton(rs) == LOW){
      returnToSettings();
    }
    printCenteredText("Mouse Sensitivity: " + String(mouseSensitivity), 1);
  }
}
void changeScrollSensitivity() {
  if (cnt % 20 == 0) {
    if(readButton(ru) == LOW){
      scrollSensitivity++;
      if(scrollSensitivity > 10){
        scrollSensitivity = 10;
      }
      settingsDirty = true;
    }
    if(readButton(rd) == LOW){
      scrollSensitivity--;
      if(scrollSensitivity < 1){
        scrollSensitivity = 1;
      }
      settingsDirty = true;
    }
    if(readButton(rs) == LOW){
      returnToSettings();
    }
    printCenteredText("Scroll Sensitivity: " + String(scrollSensitivity), 1);
  }
}
void changeMouseAcceleration() {
  if (cnt % 20 == 0) {
    if (readButton(ru) == LOW) {
      mouseAccelerationEnabled = true;
      settingsDirty = true;
    }
    if (readButton(rd) == LOW) {
      mouseAccelerationEnabled = false;
      settingsDirty = true;
    }
    if (readButton(rs) == LOW) {
      returnToSettings();
    }
    printCenteredText(String("Acceleration: ") + (mouseAccelerationEnabled ? "On" : "Off"), 1);
  }
}
void changeMouseAccelerationRate() {
  if (cnt % 20 == 0) {
    if (readButton(ru) == LOW) {
      if (mouseAccelerationRate < 10) {
        mouseAccelerationRate++;
        settingsDirty = true;
      }
    }
    if (readButton(rd) == LOW) {
      if (mouseAccelerationRate > 1) {
        mouseAccelerationRate--;
        settingsDirty = true;
      }
    }
    if (readButton(rs) == LOW) {
      returnToSettings();
    }
    printCenteredText("Accel Rate: " + String(mouseAccelerationRate), 1);
  }
}
void changeOrientation() {
  if (cnt % 20 == 0) {
    bool upPressed = readButton(ru) == LOW;
    bool downPressed = readButton(rd) == LOW;
    bool confirmPressed = readButton(rs) == LOW;
    if (upPressed) {
      orientationFlipped = true;
      settingsDirty = true;
    }
    if (downPressed) {
      orientationFlipped = false;
      settingsDirty = true;
    }
    display.setRotation(orientationFlipped ? 0 : 2);
    if (confirmPressed) {
      returnToSettings();
    }
    printCenteredText(String("Flip: ") + (orientationFlipped ? "On" : "Off"), 1);
  }
}
void back() {
  if (settingsDirty) {
    saveSettingsToNVS();
  }
  mode = 0;                 // return to main menu
  settingsOption = 0;
  waitForMenuRelease = true;
}

const settingsFunctions settingsFunctionList[] = {
  changeMouseSensitivity,
  changeScrollSensitivity,
  changeMouseAcceleration,
  changeMouseAccelerationRate,
  changeOrientation,
  back
};

//function pointer array for games--------------------------------
typedef void (*games)();

//dino game--------------------------------
void DinoGame() {
  
}
//tetris--------------------------------
void Tetris() {
  
}
//flappy bird--------------------------------


void FlappyBird() {
  if (!flappyStarted) {
    startFlappyGame();
  }

  if (flappyPaused) {
    drawFlappyGame(true);
    if (millis() >= flappyPauseUntil) {
      flappyPaused = false;
    }
    return;
  }

  if (flappyGameOver) {
    drawFlappyGameOver();
    if (!readButton(rs)) {
      startFlappyGame();
      delay(200);
    }
    if (!readButton(ls)) {
      mode = 0;
      viewingMode = 0;
      flappyStarted = false;
      flappyGameOver = false;
      delay(200);
    }
    return;
  }

  unsigned long now = millis();
  if (now - flappyLastFrame > 70) {
    flappyLastFrame = now;
    if (!readButton(ru) && flappyBirdY > 0) {
      flappyBirdVy = -4;
    }
    flappyBirdVy += 1;
    flappyBirdY += flappyBirdVy;
    if (flappyBirdY < 0) {
      flappyBirdY = 0;
      flappyBirdVy = 0;
    }
    int pipeSpeed = 2;
    if (flappyScore > 20) {
      pipeSpeed += (flappyScore - 20 + 4) / 5;
    }
    if (pipeSpeed > 6) {
      pipeSpeed = 6;
    }
    for (int i = 0; i < 3; i++) {
      flappyPipes[i].x -= pipeSpeed;
      if (flappyPipes[i].x < -6) {
        flappyPipes[i].x = 128;
        flappyPipes[i].gapY = random(4, 19);
        flappyScore++;
        if (flappyScore > flappyHighScore) {
          flappyHighScore = flappyScore;
          saveSettingsToNVS();
        }
      }
      if (flappyCollides(flappyPipes[i].x, flappyPipes[i].gapY, flappyPipes[i].gapHeight)) {
        flappyGameOver = true;
      }
    }
  }
  drawFlappyGame();
}

//mouse emulator--------------------------------
int mouseMovementSpeed() {
  static uint8_t speed = 1;
  static unsigned long lastAcceleration = 0;
  static bool wasEnabled = false;
  static uint8_t previousRate = 5;
  unsigned long now = millis();
  uint8_t startingSpeed = 1;
  unsigned long accelerationInterval = 200;

  if (mouseAccelerationRate < 5) {
    accelerationInterval += (5 - mouseAccelerationRate) * 75;
  } else if (mouseAccelerationRate > 5) {
    accelerationInterval -= (mouseAccelerationRate - 5) * 25;
    startingSpeed += (mouseAccelerationRate - 5 + 2) / 3;
  }

  if (!mouseAccelerationEnabled) {
    speed = startingSpeed;
    lastAcceleration = now;
    wasEnabled = false;
    return mouseSensitivity;
  }
  if (!wasEnabled || previousRate != mouseAccelerationRate) {
    speed = startingSpeed;
    lastAcceleration = now;
    wasEnabled = true;
    previousRate = mouseAccelerationRate;
  }

  bool moving = readButton(ru) == LOW || readButton(rd) == LOW ||
                readButton(rl) == LOW || readButton(rr) == LOW;
  if (!moving) {
    speed = startingSpeed;
    lastAcceleration = now;
  } else if (speed < mouseSensitivity && now - lastAcceleration >= accelerationInterval) {
    speed++;
    lastAcceleration = now;
  }
  if (speed > mouseSensitivity) {
    speed = mouseSensitivity;
  }
  return speed;
}

void MouseEmulator() {
  static unsigned long exitHoldStart = 0;
  if(readButton(rs) == LOW && readButton(ls) == LOW){
    if (exitHoldStart == 0) {
      exitHoldStart = millis();
    }
    if (millis() - exitHoldStart > 200) {
      mode = 0;
      waitForMenuRelease = true;
    }
  } else {
    exitHoldStart = 0;
  }

  int movementSpeed = mouseMovementSpeed();
  if(!readButton(ru)){
    Mouse.move(0, -movementSpeed);
  }
  if(!readButton(rd)){
    Mouse.move(0, movementSpeed);
  }
  if(!readButton(rl)){
    Mouse.move(-movementSpeed, 0);
  }
  if(!readButton(rr)){
    Mouse.move(movementSpeed, 0);
  }
  if(!readButton(lu)){
    Mouse.move(0, 0, scrollSensitivity);
  }
  if(!readButton(ld)){
    Mouse.move(0, 0, -scrollSensitivity);
  }
  //left click--------------------------------
  if(!readButton(ll)){
    Mouse.press(MOUSE_LEFT);
  }
  else{
    Mouse.release(MOUSE_LEFT);
  }
  //right click--------------------------------
  if(!readButton(lr)){
    Mouse.press(MOUSE_RIGHT);
    delay(20);
    Mouse.release(MOUSE_RIGHT);
    delay(50);
  }
  printCenteredText("mouse active", 1);
}
//settings-----------------------------------------
void Settings() {
  if (mode == 5 && cnt % 20 == 0) {
    if (waitForSettingsRelease) {
      if (readButton(rs) == HIGH) {
        waitForSettingsRelease = false;
      }
      return;
    }

    if (settingsOption == 0) {
      if (readButton(rs) == LOW) {
        settingsOption = viewingSettingsOption + 1;
        waitForSettingsRelease = true;
        return;
      }
      if (readButton(rr) == LOW) {
        viewingSettingsOption++;
        if (viewingSettingsOption >= ARRAY_LENGTH(viewingSettingsOptions)) {
          viewingSettingsOption = 0;
        }
      }
      if (readButton(rl) == LOW) {
        viewingSettingsOption--;
        if (viewingSettingsOption < 0) {
          viewingSettingsOption = ARRAY_LENGTH(viewingSettingsOptions) - 1;
        }
      }
      printCenteredText(viewingSettingsOptions[viewingSettingsOption], 1);
    } else {
      settingsFunctionList[settingsOption - 1]();
    }
  }
}

const games gameList[] = {
  DinoGame,
  Tetris,
  FlappyBird,
  MouseEmulator,
  Settings
};

void setup() {
  const uint8_t buttonPins[] = { ru, rd, rl, rr, rs, lu, ld, ll, lr, ls };
  for (uint8_t i = 0; i < ARRAY_LENGTH(buttonPins); i++) {
    pinMode(buttonPins[i], INPUT_PULLUP);
  }

  bool i2c_init = Wire.begin(16, 17);
  if (!i2c_init) {
    Serial.println("I2C initialization failed");
    while (1)
      ;
  }
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;)
      ;
  }
  display.clearDisplay();
  Serial.begin(115200);
  while (!Serial && millis() < 2000) {
    ;
  }
  Mouse.begin();
  USB.begin();
  loadSettingsFromNVS();
  delay(500);
  display.setRotation(orientationFlipped ? 0 : 2);
  randomSeed(analogRead(1));
  drawLoadingScreen(random(1500, 2500));
}

void loop() {
  cnt++;
  delay(5);
  //-------------------------logic for changing states-----------------------------
  if (mode == 0) {
    if (waitForMenuRelease) {
      if (readButton(rs) == HIGH && readButton(ls) == HIGH) {
        waitForMenuRelease = false;
      }
    } else if (cnt % 15 == 0) {
      if (readButton(rs) == LOW) {
        mode = viewingMode + 1;
        if (mode == 5) {
          waitForSettingsRelease = true;
        }
      }
      if (readButton(rr) == LOW) {
        viewingMode++;
        if (viewingMode >= ARRAY_LENGTH(viewingModes)) {
          viewingMode = 0;
        }
      }
      if (readButton(rl) == LOW) {
        viewingMode--;
        if (viewingMode < 0) {
          viewingMode = ARRAY_LENGTH(viewingModes) - 1;
        }
      }
    }
  }
  //-------------------------------logic for games---------------------------------
  if (mode > 0) {
    gameList[mode - 1]();
  }
  //---------------------------------logic for printing screen----------------------------
  if (cnt % 4 == 0) {
    if(mode == 0){
      printCenteredText(viewingModes[viewingMode], 2);
    }
  }
}

void drawLoadingScreen(unsigned long durationMs) {
  unsigned long startTime = millis();
  unsigned long progressTime = 0;
  int barX = 14;
  int barY = 35;
  int barWidth = 100;
  int barHeight = 12;
  while (progressTime < durationMs) {
    progressTime = millis() - startTime;
    if (progressTime > durationMs) progressTime = durationMs;
    float t = (float)progressTime / durationMs;
    float eased = t * t * t;
    int percentage = eased * 100;
    int fillWidth = eased * barWidth;
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(40, 20);
    display.print("LOADING...");
    display.drawRect(barX, barY, barWidth, barHeight, SSD1306_WHITE);
    display.fillRect(barX + 2, barY + 2, fillWidth - 4 > 0 ? fillWidth - 4 : 0, barHeight - 4, SSD1306_WHITE);
    display.setCursor(53, 53);
    display.print(percentage);
    display.print("%");
    display.display();
    delay(15);
  }
  delay(500);
  display.clearDisplay();
  display.display();
}
void printCenteredText(String text, uint8_t size) {
  display.clearDisplay();
  display.setTextSize(size);
  display.setTextColor(SSD1306_WHITE);

  int16_t x1, y1;
  uint16_t w, h;

  display.getTextBounds(text, 0, 0, &x1, &y1, &w, &h);

  display.setCursor((128 - w) / 2, (64 - h) / 2);
  display.print(text);
  display.display();
}