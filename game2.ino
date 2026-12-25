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
bool leftHandedMode = false;
bool settingsDirty = false;
bool highScoresDirty = false;
const unsigned long screenSleepTimeoutMs = 60000UL;
unsigned long lastUserActivityMs = 0;
bool screenSleeping = false;
bool waitForWakeRelease = false;
uint32_t flappyHighScore = 0;
uint32_t dinoHighScore = 0;
uint32_t snakeHighScore = 0;
uint32_t invadersHighScore = 0;
uint32_t asteroidsHighScore = 0;
uint32_t simonHighScore = 0;
uint32_t pacmanHighScore = 0;
uint32_t dropMergeHighScore = 0;
uint32_t sokobanHighLevel = 0;
uint32_t game2048BestScore = 0;
const uint8_t max2048Saves = 4;
const uint8_t maxDropMergeSaves = 4;
const uint8_t max2248Saves = 4;
const uint8_t totalGameSaveSlots = max2048Saves + maxDropMergeSaves + max2248Saves;
const uint8_t no2048SaveSlot = 255;
const char *const gameSaveKeys[totalGameSaveSlots] = {
  "2048S0", "2048S1", "2048S2", "2048S3",
  "2048S4", "2048S5", "2048S6", "2048S7",
  "2248S0", "2248S1", "2248S2", "2248S3"
};
const char *const last2048GameKey = "2048Last";
const char *const last2048SlotKey = "2048LastSlot";
const char *const last2248GameKey = "2248Last";
const char *const last2248SlotKey = "2248LastSlot";
struct Saved2048Game {
  uint8_t tiles[16];
  uint32_t highestTile;
  uint8_t gameOver;
};
struct SavedDropMergeGame {
  uint8_t tiles[16];
  uint32_t highestTile;
  uint8_t nextTile;
  uint8_t gameOver;
};
struct Saved2248Game {
  uint8_t tiles[16];
  uint32_t highestTile;
  uint8_t gameOver;
};
struct SnakeSegment {
  uint8_t x;
  uint8_t y;
};
uint8_t saved2048Count = 0;
uint8_t saved2248Count = 0;
const uint8_t maxPowerOf2Exponent = 31;

uint32_t tileValueFromExponent(uint8_t exponent) {
  if (exponent == 0) {
    return 0;
  }
  return exponent > maxPowerOf2Exponent
    ? (1UL << maxPowerOf2Exponent)
    : (1UL << exponent);
}

void loadSettingsFromNVS() {
  preferences.begin("game_cfg", true);
  mouseSensitivity = preferences.getUChar("mouseSens", 5);
  scrollSensitivity = preferences.getUChar("scrollSens", 1);
  mouseAccelerationEnabled = preferences.getBool("mouseAccel", false);
  mouseAccelerationRate = preferences.getUChar("mouseAccelRate", 5);
  orientationFlipped = preferences.getBool("flipOrient", false);
  leftHandedMode = preferences.getBool("leftHanded", false);
  if (mouseAccelerationRate < 1 || mouseAccelerationRate > 10) {
    mouseAccelerationRate = 5;
  }
  flappyHighScore = preferences.getUInt("flappyHigh", 0);
  if (flappyHighScore == 0) {
    flappyHighScore = preferences.getUShort("flappyHigh", 0);
  }
  dinoHighScore = preferences.getUInt("dinoHigh", 0);
  if (dinoHighScore == 0) {
    dinoHighScore = preferences.getUShort("dinoHigh", 0);
  }
  snakeHighScore = preferences.getUInt("snakeHigh", 0);
  invadersHighScore = preferences.getUInt("invadersHigh", 0);
  asteroidsHighScore = preferences.getUInt("asteroidsHigh", 0);
  simonHighScore = preferences.getUInt("simonHigh", 0);
  pacmanHighScore = preferences.getUInt("pacmanHigh", 0);
  dropMergeHighScore = preferences.getUInt("dropMergeHigh", 0);
  sokobanHighLevel = preferences.getUInt("sokobanHighLevel", 0);
  game2048BestScore = preferences.getUInt("2048BestTile", 0);
  saved2048Count = preferences.getUChar("2048Slots", 0);
  if (saved2048Count > max2048Saves) {
    saved2048Count = max2048Saves;
  }
  saved2248Count = preferences.getUChar("2248Slots", 0);
  if (saved2248Count > max2248Saves) {
    saved2248Count = max2248Saves;
  }
  preferences.end();
}

void saveSettingsToNVS() {
  preferences.begin("game_cfg", false);
  preferences.putUChar("mouseSens", mouseSensitivity);
  preferences.putUChar("scrollSens", scrollSensitivity);
  preferences.putBool("mouseAccel", mouseAccelerationEnabled);
  preferences.putUChar("mouseAccelRate", mouseAccelerationRate);
  preferences.putBool("flipOrient", orientationFlipped);
  preferences.putBool("leftHanded", leftHandedMode);
  preferences.putUInt("flappyHigh", flappyHighScore);
  preferences.putUInt("dinoHigh", dinoHighScore);
  preferences.putUInt("snakeHigh", snakeHighScore);
  preferences.putUInt("invadersHigh", invadersHighScore);
  preferences.putUInt("asteroidsHigh", asteroidsHighScore);
  preferences.putUInt("simonHigh", simonHighScore);
  preferences.putUInt("pacmanHigh", pacmanHighScore);
  preferences.putUInt("dropMergeHigh", dropMergeHighScore);
  preferences.putUInt("sokobanHighLevel", sokobanHighLevel);
  preferences.putUInt("2048BestTile", game2048BestScore);
  preferences.end();
  settingsDirty = false;
  highScoresDirty = false;
}

bool resetSpecificHighScore(uint8_t scoreIndex) {
  const char *key = nullptr;
  uint32_t *score = nullptr;
  switch (scoreIndex) {
    case 0: key = "dinoHigh"; score = &dinoHighScore; break;
    case 1: key = "2048BestTile"; score = &game2048BestScore; break;
    case 2: key = "dropMergeHigh"; score = &dropMergeHighScore; break;
    case 3: key = "sokobanHighLevel"; score = &sokobanHighLevel; break;
    case 4: key = "pacmanHigh"; score = &pacmanHighScore; break;
    case 5: key = "flappyHigh"; score = &flappyHighScore; break;
    case 6: key = "snakeHigh"; score = &snakeHighScore; break;
    case 7: key = "invadersHigh"; score = &invadersHighScore; break;
    case 8: key = "asteroidsHigh"; score = &asteroidsHighScore; break;
    case 9: key = "simonHigh"; score = &simonHighScore; break;
    default: return false;
  }
  if (!preferences.begin("game_cfg", false)) {
    return false;
  }
  bool success = preferences.putUInt(key, 0) == sizeof(uint32_t);
  preferences.end();
  if (success) {
    *score = 0;
  }
  return success;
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

bool anyButtonPressed() {
  const uint8_t buttonPins[] = { ru, rd, rl, rr, rs, lu, ld, ll, lr, ls };
  for (uint8_t i = 0; i < ARRAY_LENGTH(buttonPins); i++) {
    if (digitalRead(buttonPins[i]) == LOW) {
      return true;
    }
  }
  return false;
}

bool readSinglePlayerButton(uint8_t rightSidePin, uint8_t leftSidePin) {
  return readButton(leftHandedMode ? leftSidePin : rightSidePin) == LOW;
}

uint8_t singlePlayerSelectPin() {
  return leftHandedMode ? ls : rs;
}

uint8_t singlePlayerBackPin() {
  return leftHandedMode ? rs : ls;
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
uint32_t flappyScore = 0;
uint32_t flappyPipesPassed = 0;
unsigned long flappyLastFrame = 0;
unsigned long flappyPauseUntil = 0;
FlappyPipe flappyPipes[3];

void startFlappyGame() {
  flappyStarted = true;
  flappyGameOver = false;
  flappyBirdY = 0;
  flappyBirdVy = 0;
  flappyScore = 0;
  flappyPipesPassed = 0;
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
  display.print(leftHandedMode ? "LS=Retry  RS=Menu" : "RS=Retry  LS=Menu");
  display.display();
}


enum MainMenuIndex : uint8_t {
  menuDinoGame,
  menu2048,
  menu2248,
  menuDropMerge,
  menuSokoban,
  menuPacman,
  menuFlappyBird,
  menuPong,
  menuDuel,
  menuMouse,
  menuSnake,
  menuInvaders,
  menuAsteroids,
  menuSimon,
  menuSettings
};
const uint8_t settingsMode = menuSettings + 1;
int mode = 0;
bool waitForMenuRelease = false;
const String viewingModes[15]{ "DinoGame", "2048", "2248", "DropMerge", "Sokoban", "Pac-Man", "FlappyBird", "Pong", "Duel", "Mouse", "Snake", "Invaders", "Asteroids", "Simon", "Settings" };
int viewingMode = 0;
const String SettingsOptions[8]{ "Mouse Sensitivity", "Scroll Sensitivity", "Mouse Accel", "Accel Rate", "Flip Screen & Buttons", "Left-Handed Mode", "Reset Data", "Back" };
int settingsOption = 0;
bool waitForSettingsRelease = false;
const String viewingSettingsOptions[8]{ "Mouse Sensitivity", "Scroll Sensitivity", "Mouse Accel", "Accel Rate", "Flip Screen & Buttons", "Left-Handed Mode", "Reset Data", "Back" };
int viewingSettingsOption = 0;
enum ResetSettingsPage : uint8_t {
  resetSettingsMain,
  resetSettingsHighScores,
  resetSettingsConfirm
};
uint8_t resetSettingsPage = resetSettingsMain;
uint8_t resetSettingsSelection = 0;
uint8_t resetSettingsFirstVisible = 0;
uint8_t resetConfirmTarget = 0;
uint8_t resetConfirmScoreIndex = 0;
uint8_t resetConfirmSelection = 0;
bool resetSettingsError = false;
bool resetSettingsUpWasPressed = false;
bool resetSettingsDownWasPressed = false;
bool resetSettingsSelectWasPressed = false;
bool resetSettingsBackWasPressed = false;
bool resetSettingsWaitRelease = false;

bool reset2048SavedGames();
bool reset2248SavedGames();
bool resetDropMergeSavedGames();
bool resetSpecificHighScore(uint8_t scoreIndex);

void returnToMainMenu(uint8_t menuIndex) {
  mode = 0;
  viewingMode = menuIndex;
  waitForMenuRelease = true;
}

//function pointer array for settings--------------------------------
typedef void (*settingsFunctions)();

void returnToSettings() {
  settingsOption = 0;
  resetSettingsPage = resetSettingsMain;
  resetSettingsSelection = 0;
  resetSettingsFirstVisible = 0;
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
void changeLeftHandedMode() {
  if (cnt % 20 == 0) {
    bool upPressed = readButton(ru) == LOW;
    bool downPressed = readButton(rd) == LOW;
    bool confirmPressed = readButton(rs) == LOW;
    if (upPressed) {
      leftHandedMode = true;
      settingsDirty = true;
    }
    if (downPressed) {
      leftHandedMode = false;
      settingsDirty = true;
    }
    if (confirmPressed) {
      returnToSettings();
    }
    printCenteredText(String("Left-Handed: ") + (leftHandedMode ? "On" : "Off"), 1);
  }
}
void back() {
  if (settingsDirty) {
    saveSettingsToNVS();
  }
  returnToMainMenu(menuSettings);
  settingsOption = 0;
}

void drawResetSettingsMenu() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  if (resetSettingsPage == resetSettingsMain) {
    const char *options[] = {
      "2048 SAVES", "2248 SAVES", "DROP MERGE SAVES",
      "HIGH SCORES", "BACK"
    };
    display.setCursor(2, 0);
    display.print("RESET DATA");
    for (uint8_t row = 0; row < ARRAY_LENGTH(options); row++) {
      display.setCursor(3, 10 + row * 9);
      display.print(row == resetSettingsSelection ? ">" : " ");
      display.print(options[row]);
    }
    display.setCursor(2, 56);
    display.print(resetSettingsError ? "RESET FAILED" : "UD=Move RS=Choose");
  } else if (resetSettingsPage == resetSettingsHighScores) {
    const char *scores[] = {
      "DINO", "2048", "DROP MERGE", "SOKOBAN", "PAC-MAN",
      "FLAPPY BIRD", "SNAKE", "INVADERS", "ASTEROIDS", "SIMON", "BACK"
    };
    display.setCursor(2, 0);
    display.print("RESET HIGH SCORE");
    for (uint8_t row = 0; row < 4; row++) {
      uint8_t option = resetSettingsFirstVisible + row;
      if (option >= ARRAY_LENGTH(scores)) {
        break;
      }
      display.setCursor(3, 10 + row * 10);
      display.print(option == resetSettingsSelection ? ">" : " ");
      display.print(scores[option]);
    }
    display.setCursor(2, 56);
    display.print(resetSettingsError ? "RESET FAILED" : "UD=Move RS=Choose");
  } else {
    display.setCursor(2, 3);
    display.print("CLEAR ");
    if (resetConfirmTarget == 0) {
      display.print("2048 SAVES?");
    } else if (resetConfirmTarget == 1) {
      display.print("2248 SAVES?");
    } else if (resetConfirmTarget == 2) {
      display.print("DROP MERGE SAVES?");
    } else {
      display.print("HIGH SCORE?");
    }
    if (resetConfirmTarget == 3) {
      const char *scores[] = {
        "DINO", "2048", "DROP MERGE", "SOKOBAN", "PAC-MAN",
        "FLAPPY BIRD", "SNAKE", "INVADERS", "ASTEROIDS", "SIMON"
      };
      display.setCursor(2, 17);
      display.print(scores[resetConfirmScoreIndex]);
    }
    display.setCursor(22, 38);
    display.print(resetConfirmSelection == 0 ? ">NO" : " NO");
    display.setCursor(74, 38);
    display.print(resetConfirmSelection == 1 ? ">YES" : " YES");
    display.setCursor(2, 56);
    display.print(resetSettingsError ? "RESET FAILED" : "UD=Pick RS=OK LS=Back");
  }
  display.display();
}

void resetDataSettings() {
  bool upPressed = readButton(ru) == LOW;
  bool downPressed = readButton(rd) == LOW;
  bool selectPressed = readButton(rs) == LOW;
  bool backPressed = readButton(ls) == LOW;
  bool upTapped = upPressed && !resetSettingsUpWasPressed;
  bool downTapped = downPressed && !resetSettingsDownWasPressed;
  bool selectTapped = selectPressed && !resetSettingsSelectWasPressed;
  bool backTapped = backPressed && !resetSettingsBackWasPressed;
  resetSettingsUpWasPressed = upPressed;
  resetSettingsDownWasPressed = downPressed;
  resetSettingsSelectWasPressed = selectPressed;
  resetSettingsBackWasPressed = backPressed;

  if (resetSettingsWaitRelease) {
    if (!upPressed && !downPressed && !selectPressed && !backPressed) {
      resetSettingsWaitRelease = false;
    }
    drawResetSettingsMenu();
    return;
  }

  if (resetSettingsPage == resetSettingsMain) {
    if (upTapped) {
      resetSettingsSelection = (resetSettingsSelection + 4) % 5;
    } else if (downTapped) {
      resetSettingsSelection = (resetSettingsSelection + 1) % 5;
    }
    if (backTapped || (selectTapped && resetSettingsSelection == 4)) {
      returnToSettings();
      return;
    }
    if (selectTapped) {
      resetSettingsError = false;
      if (resetSettingsSelection < 3) {
        resetConfirmTarget = resetSettingsSelection;
        resetConfirmSelection = 0;
        resetSettingsPage = resetSettingsConfirm;
      } else {
        resetSettingsPage = resetSettingsHighScores;
        resetSettingsSelection = 0;
        resetSettingsFirstVisible = 0;
      }
    }
  } else if (resetSettingsPage == resetSettingsHighScores) {
    if (upTapped) {
      resetSettingsSelection = (resetSettingsSelection + 10) % 11;
    } else if (downTapped) {
      resetSettingsSelection = (resetSettingsSelection + 1) % 11;
    }
    if (resetSettingsSelection < resetSettingsFirstVisible) {
      resetSettingsFirstVisible = resetSettingsSelection;
    } else if (resetSettingsSelection >= resetSettingsFirstVisible + 4) {
      resetSettingsFirstVisible = resetSettingsSelection - 3;
    }
    if (backTapped || (selectTapped && resetSettingsSelection == 10)) {
      resetSettingsPage = resetSettingsMain;
      resetSettingsSelection = 3;
      resetSettingsFirstVisible = 0;
    } else if (selectTapped) {
      resetConfirmTarget = 3;
      resetConfirmScoreIndex = resetSettingsSelection;
      resetConfirmSelection = 0;
      resetSettingsPage = resetSettingsConfirm;
      resetSettingsError = false;
    }
  } else {
    if (upTapped || downTapped) {
      resetConfirmSelection = 1 - resetConfirmSelection;
    }
    if (backTapped || (selectTapped && resetConfirmSelection == 0)) {
      resetSettingsPage = resetConfirmTarget == 3
        ? resetSettingsHighScores
        : resetSettingsMain;
      resetSettingsError = false;
    } else if (selectTapped && resetConfirmSelection == 1) {
      bool success = resetConfirmTarget == 0
        ? reset2048SavedGames()
        : resetConfirmTarget == 1
          ? reset2248SavedGames()
          : resetConfirmTarget == 2
            ? resetDropMergeSavedGames()
            : resetSpecificHighScore(resetConfirmScoreIndex);
      resetSettingsError = !success;
      if (success) {
        resetSettingsPage = resetSettingsMain;
        resetSettingsSelection = 0;
        resetSettingsFirstVisible = 0;
        resetSettingsWaitRelease = true;
      }
    }
  }
  drawResetSettingsMenu();
}

const settingsFunctions settingsFunctionList[] = {
  changeMouseSensitivity,
  changeScrollSensitivity,
  changeMouseAcceleration,
  changeMouseAccelerationRate,
  changeOrientation,
  changeLeftHandedMode,
  resetDataSettings,
  back
};

//function pointer array for games--------------------------------
typedef void (*games)();

//dino game--------------------------------
const unsigned char dinoBitmap[] PROGMEM = {
  0x00, 0xFC, 0x01, 0xFE, 0x01, 0xBE, 0x01, 0xFE,
  0x01, 0xF0, 0x01, 0xFC, 0x83, 0xE0, 0x87, 0xF8,
  0xCF, 0xE8, 0xFF, 0xE0, 0x7F, 0xC0, 0x3F, 0x80,
  0x1D, 0x80, 0x18, 0x80, 0x10, 0x80, 0x18, 0xC0
};
const unsigned char pteroUpBitmap[] PROGMEM = {
  0x0c, 0x00, 0x0e, 0x00, 0x0f, 0x00, 0x0f, 0x80,
  0x1f, 0x80, 0x3f, 0x80, 0x7f, 0xc0, 0xff, 0xf0,
  0x3f, 0xf8, 0x0f, 0xfc, 0x03, 0xfc, 0x00, 0x7e,
  0x00, 0x1c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};
const unsigned char pteroDownBitmap[] PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x18, 0x00, 0x3c, 0x00, 0x7e, 0x00, 0xff, 0xf0,
  0x3f, 0xf8, 0x0f, 0xfc, 0x03, 0xfc, 0x03, 0xee,
  0x03, 0xc0, 0x03, 0x80, 0x03, 0x00, 0x02, 0x00
};
const int dinoGroundY = 54;
const int dinoX = 10;
const int dinoWidth = 16;
const int dinoHeight = 16;
const int dinoDuckHeight = 9;
const int dinoFlyerWidth = 16;
const int dinoFlyerHeight = 16;
struct DinoCactus {
  int offset;
  int width;
  int height;
};
struct DinoObstacle {
  int x;
  bool hasFlyingDino;
  int flyingDinoY;
  uint8_t cactusCount;
  DinoCactus cacti[3];
};
const uint8_t dinoObstacleSlots = 3;
DinoObstacle dinoObstacles[dinoObstacleSlots];
bool dinoStarted = false;
bool dinoGameOver = false;
float dinoY = dinoGroundY - dinoHeight;
float dinoVy = 0;
float dinoJumpScale = 1.0f;
uint32_t dinoScore = 0;
uint32_t dinoWavesPassed = 0;
bool dinoJumpWasPressed = false;
bool dinoDucking = false;
unsigned long dinoLastFrame = 0;

void spawnDinoObstacle(uint8_t obstacleIndex, int x) {
  DinoObstacle &obstacle = dinoObstacles[obstacleIndex];
  obstacle.x = x;
  obstacle.hasFlyingDino = random(0, 10) == 0;
  if (obstacle.hasFlyingDino) {
    obstacle.cactusCount = 0;
    obstacle.flyingDinoY = dinoGroundY - random(25, 30);
    return;
  }

  obstacle.cactusCount = random(1, 4);
  int offset = 0;
  for (uint8_t i = 0; i < obstacle.cactusCount; i++) {
    obstacle.cacti[i].offset = offset;
    obstacle.cacti[i].width = random(7, 10);
    obstacle.cacti[i].height = random(12, 21);
    offset += obstacle.cacti[i].width + random(2, 5);
  }
}

int dinoObstacleWidth(uint8_t obstacleIndex) {
  const DinoObstacle &obstacle = dinoObstacles[obstacleIndex];
  if (obstacle.hasFlyingDino) {
    return dinoFlyerWidth;
  }
  const DinoCactus &lastCactus = obstacle.cacti[obstacle.cactusCount - 1];
  return lastCactus.offset + lastCactus.width;
}

int dinoObstacleSpeed() {
  uint32_t speed = 4 + dinoWavesPassed / 8;
  return speed > 7 ? 7 : (int)speed;
}

void spawnInitialDinoObstacles() {
  int nextX = 128;
  for (uint8_t i = 0; i < dinoObstacleSlots; i++) {
    spawnDinoObstacle(i, nextX);
    nextX += dinoObstacleWidth(i) + dinoObstacleSpeed() * random(15, 36);
  }
}

void startDinoGame() {
  dinoStarted = true;
  dinoGameOver = false;
  dinoY = dinoGroundY - dinoHeight;
  dinoVy = 0;
  dinoJumpScale = 1.0f;
  dinoDucking = false;
  dinoScore = 0;
  dinoWavesPassed = 0;
  spawnInitialDinoObstacles();
  dinoJumpWasPressed = readSinglePlayerButton(ru, lu);
  dinoLastFrame = millis();
}

void drawDinoScene() {
  display.clearDisplay();
  display.drawLine(0, dinoGroundY, 127, dinoGroundY, SSD1306_WHITE);

  for (uint8_t obstacleIndex = 0; obstacleIndex < dinoObstacleSlots; obstacleIndex++) {
    const DinoObstacle &obstacle = dinoObstacles[obstacleIndex];
    if (obstacle.hasFlyingDino) {
      const unsigned char *pteroBitmap = (millis() / 120) % 2 == 0 ? pteroUpBitmap : pteroDownBitmap;
      display.drawBitmap(obstacle.x, obstacle.flyingDinoY, pteroBitmap,
                         dinoFlyerWidth, dinoFlyerHeight, SSD1306_WHITE);
      continue;
    }

    for (uint8_t i = 0; i < obstacle.cactusCount; i++) {
      int cactusX = obstacle.x + obstacle.cacti[i].offset;
      int cactusTop = dinoGroundY - obstacle.cacti[i].height;
      int trunkWidth = obstacle.cacti[i].width / 3;
      int trunkX = cactusX + (obstacle.cacti[i].width - trunkWidth) / 2;
      display.fillRect(trunkX, cactusTop, trunkWidth, obstacle.cacti[i].height, SSD1306_WHITE);
      int branchY = cactusTop + obstacle.cacti[i].height / 2;
      display.fillRect(cactusX, branchY, trunkX - cactusX + trunkWidth, 2, SSD1306_WHITE);
      display.fillRect(cactusX, branchY - 3, 2, 5, SSD1306_WHITE);
      int rightBranchX = trunkX + trunkWidth - 1;
      display.fillRect(rightBranchX, cactusTop + obstacle.cacti[i].height / 3,
                       cactusX + obstacle.cacti[i].width - rightBranchX, 2, SSD1306_WHITE);
      display.fillRect(cactusX + obstacle.cacti[i].width - 2,
                       cactusTop + obstacle.cacti[i].height / 3 - 3, 2, 5, SSD1306_WHITE);
    }
  }

  if (dinoDucking) {
    int duckY = dinoGroundY - dinoDuckHeight;
    display.fillTriangle(dinoX + 5, duckY + 5, dinoX, duckY + 3,
                         dinoX + 2, duckY + 8, SSD1306_WHITE);
    display.fillRoundRect(dinoX + 3, duckY + 3, 11, 6, 2, SSD1306_WHITE);
    display.fillRoundRect(dinoX + 9, duckY, 6, 6, 2, SSD1306_WHITE);
    display.fillRect(dinoX + 13, duckY + 2, 3, 3, SSD1306_WHITE);
    display.drawPixel(dinoX + 13, duckY + 1, SSD1306_BLACK);
  } else {
    display.drawBitmap(dinoX, (int)dinoY, dinoBitmap, dinoWidth, dinoHeight, SSD1306_WHITE);
  }

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(2, 56);
  display.print("Score:");
  display.print(dinoScore);
  display.setCursor(72, 56);
  display.print("Hi:");
  display.print(dinoHighScore);
  display.display();
}

void drawDinoGameOver() {
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(8, 8);
  display.print("GAME OVER");
  display.setTextSize(1);
  display.setCursor(10, 32);
  display.print("Score:");
  display.print(dinoScore);
  display.setCursor(10, 40);
  display.print("Hi:");
  display.print(dinoHighScore);
  display.setCursor(10, 52);
  display.print(leftHandedMode ? "LS=Retry RS=Menu" : "RS=Retry LS=Menu");
  display.display();
}

bool dinoCollides() {
  float playerTop = dinoDucking ? dinoGroundY - dinoDuckHeight : dinoY;
  float playerBottom = dinoDucking ? dinoGroundY : dinoY + dinoHeight;
  int playerRight = dinoX + dinoWidth;

  for (uint8_t obstacleIndex = 0; obstacleIndex < dinoObstacleSlots; obstacleIndex++) {
    const DinoObstacle &obstacle = dinoObstacles[obstacleIndex];
    if (obstacle.hasFlyingDino) {
      bool overlapsHorizontally =
        playerRight > obstacle.x && dinoX < obstacle.x + dinoFlyerWidth;
      bool overlapsVertically =
        playerBottom > obstacle.flyingDinoY &&
        playerTop < obstacle.flyingDinoY + dinoFlyerHeight;
      if (overlapsHorizontally && overlapsVertically) {
        return true;
      }
      continue;
    }

    for (uint8_t i = 0; i < obstacle.cactusCount; i++) {
      int cactusX = obstacle.x + obstacle.cacti[i].offset;
      int cactusTop = dinoGroundY - obstacle.cacti[i].height;
      bool overlapsHorizontally =
        playerRight > cactusX && dinoX < cactusX + obstacle.cacti[i].width;
      if (overlapsHorizontally && playerBottom > cactusTop) {
        return true;
      }
    }
  }
  return false;
}

void DinoGame() {
  if (!dinoStarted) {
    startDinoGame();
  }

  if (dinoGameOver) {
    if (highScoresDirty) {
      saveSettingsToNVS();
    }
    drawDinoGameOver();
    if (readButton(singlePlayerSelectPin()) == LOW) {
      startDinoGame();
      delay(200);
    }
    if (readButton(singlePlayerBackPin()) == LOW) {
      dinoStarted = false;
      returnToMainMenu(menuDinoGame);
      delay(200);
    }
    return;
  }

  static unsigned long exitHoldStart = 0;
  if (readButton(rs) == LOW && readButton(ls) == LOW) {
    if (exitHoldStart == 0) {
      exitHoldStart = millis();
    }
    if (millis() - exitHoldStart > 300) {
      if (highScoresDirty) {
        saveSettingsToNVS();
      }
      dinoStarted = false;
      returnToMainMenu(menuDinoGame);
      exitHoldStart = 0;
      return;
    }
  } else {
    exitHoldStart = 0;
  }

  unsigned long now = millis();
  if (now - dinoLastFrame > 50) {
    dinoLastFrame = now;
    bool jumpPressed = readSinglePlayerButton(ru, lu);
    bool onGround = dinoY == dinoGroundY - dinoHeight;
    dinoDucking = readSinglePlayerButton(rd, ld) && onGround;
    if (jumpPressed && !dinoJumpWasPressed && onGround && !dinoDucking) {
      dinoJumpScale = dinoObstacleSpeed() / 4.0f;
      dinoVy = -7.3f * dinoJumpScale;
    }
    dinoJumpWasPressed = jumpPressed;

    float gravityScale = dinoJumpScale * dinoJumpScale;
    dinoVy += dinoVy < 0 ? 0.65f * gravityScale : 0.75f * gravityScale;
    dinoY += dinoVy;
    if (dinoY >= dinoGroundY - dinoHeight) {
      dinoY = dinoGroundY - dinoHeight;
      dinoVy = 0;
      dinoJumpScale = 1.0f;
    }

    int obstacleSpeed = dinoObstacleSpeed();
    dinoScore += obstacleSpeed;
    if (dinoScore > dinoHighScore) {
      dinoHighScore = dinoScore;
      highScoresDirty = true;
    }
    for (uint8_t i = 0; i < dinoObstacleSlots; i++) {
      DinoObstacle &obstacle = dinoObstacles[i];
      obstacle.x -= obstacleSpeed;
      if (obstacle.x + dinoObstacleWidth(i) < 0) {
        dinoWavesPassed++;
        int farthestRight = 128;
        for (uint8_t j = 0; j < dinoObstacleSlots; j++) {
          if (j != i) {
            int rightEdge = dinoObstacles[j].x + dinoObstacleWidth(j);
            if (rightEdge > farthestRight) {
              farthestRight = rightEdge;
            }
          }
        }
        int nextX = farthestRight + dinoObstacleSpeed() * random(15, 36);
        spawnDinoObstacle(i, nextX);
      }
    }
    if (dinoCollides()) {
      dinoGameOver = true;
    }
  }
  drawDinoScene();
}

//2048--------------------------------
const uint8_t board2048Size = 4;
const int board2048X = 5;
const int board2048Y = 10;
const int board2048CellWidth = 28;
const int board2048CellHeight = 12;
const int board2048Gap = 2;
uint8_t board2048[board2048Size][board2048Size];
uint32_t score2048 = 0;
bool game2048Started = false;
bool game2048Over = false;
bool game2048OverSaveDeleted = false;
bool game2048UpWasPressed = false;
bool game2048DownWasPressed = false;
bool game2048LeftWasPressed = false;
bool game2048RightWasPressed = false;
bool game2048MenuOpen = false;
bool game2048MenuWaitRelease = false;
bool game2048ChordWasPressed = false;
bool game2048MenuUpWasPressed = false;
bool game2048MenuDownWasPressed = false;
bool game2048MenuLeftWasPressed = false;
bool game2048MenuRightWasPressed = false;
bool game2048MenuSelectWasPressed = false;
bool game2048MenuBackWasPressed = false;
bool game2048StorageError = false;
uint8_t game2048MovesSinceAutoSave = 0;
uint32_t game2048LastAutoSaveScore = 0;
uint8_t game2048ActiveSaveSlot = no2048SaveSlot;
uint8_t game2048MenuPage = 0;
uint8_t game2048MenuSelection = 0;
uint8_t game2048MenuFirstVisible = 0;
uint8_t game2048SavedSlotNumber = 0;
unsigned long game2048SaveNoticeStarted = 0;
bool game2048NeedsTile8 = false;

void spawn2048Tile() {
  uint8_t emptyRows[board2048Size * board2048Size];
  uint8_t emptyColumns[board2048Size * board2048Size];
  uint8_t emptyCount = 0;
  for (uint8_t row = 0; row < board2048Size; row++) {
    for (uint8_t column = 0; column < board2048Size; column++) {
      if (board2048[row][column] == 0) {
        emptyRows[emptyCount] = row;
        emptyColumns[emptyCount] = column;
        emptyCount++;
      }
    }
  }
  if (emptyCount == 0) {
    return;
  }

  uint8_t index = random(0, emptyCount);
  board2048[emptyRows[index]][emptyColumns[index]] = random(0, 10) == 0 ? 2 : 1;
}

uint32_t highestTile2048() {
  uint8_t highestExponent = 0;
  for (uint8_t row = 0; row < board2048Size; row++) {
    for (uint8_t column = 0; column < board2048Size; column++) {
      if (board2048[row][column] > highestExponent) {
        highestExponent = board2048[row][column];
      }
    }
  }
  return tileValueFromExponent(highestExponent);
}

void update2048Score() {
  score2048 = highestTile2048();
  if (score2048 > game2048BestScore) {
    game2048BestScore = score2048;
    highScoresDirty = true;
    saveSettingsToNVS();
  }
}

void start2048Game() {
  for (uint8_t row = 0; row < board2048Size; row++) {
    for (uint8_t column = 0; column < board2048Size; column++) {
      board2048[row][column] = 0;
    }
  }
  score2048 = 0;
  game2048Over = false;
  game2048OverSaveDeleted = false;
  game2048Started = true;
  game2048ActiveSaveSlot = no2048SaveSlot;
  spawn2048Tile();
  spawn2048Tile();
  update2048Score();
  game2048MovesSinceAutoSave = 0;
  game2048LastAutoSaveScore = score2048;
  game2048UpWasPressed = readSinglePlayerButton(ru, lu);
  game2048DownWasPressed = readSinglePlayerButton(rd, ld);
  game2048LeftWasPressed = readSinglePlayerButton(rl, ll);
  game2048RightWasPressed = readSinglePlayerButton(rr, lr);
}

bool collapse2048Line(const uint8_t input[4], uint8_t output[4]) {
  uint8_t compact[4];
  uint8_t count = 0;
  for (uint8_t i = 0; i < board2048Size; i++) {
    if (input[i] != 0) {
      compact[count++] = input[i];
    }
  }

  uint8_t outputIndex = 0;
  for (uint8_t i = 0; i < count; i++) {
    uint8_t value = compact[i];
    if (i + 1 < count && compact[i] == compact[i + 1] &&
        compact[i] < maxPowerOf2Exponent) {
      value = compact[i] + 1;
      i++;
    }
    output[outputIndex++] = value;
  }
  while (outputIndex < board2048Size) {
    output[outputIndex++] = 0;
  }

  for (uint8_t i = 0; i < board2048Size; i++) {
    if (input[i] != output[i]) {
      return true;
    }
  }
  return false;
}

bool board2048HasMoves() {
  for (uint8_t row = 0; row < board2048Size; row++) {
    for (uint8_t column = 0; column < board2048Size; column++) {
      if (board2048[row][column] == 0) {
        return true;
      }
      if (row + 1 < board2048Size &&
          board2048[row][column] == board2048[row + 1][column]) {
        return true;
      }
      if (column + 1 < board2048Size &&
          board2048[row][column] == board2048[row][column + 1]) {
        return true;
      }
    }
  }
  return false;
}

bool move2048(uint8_t direction) {
  bool moved = false;
  for (uint8_t line = 0; line < board2048Size; line++) {
    uint8_t input[4];
    uint8_t output[4];
    for (uint8_t position = 0; position < board2048Size; position++) {
      uint8_t row;
      uint8_t column;
      if (direction == 0) {
        row = position;
        column = line;
      } else if (direction == 1) {
        row = board2048Size - 1 - position;
        column = line;
      } else if (direction == 2) {
        row = line;
        column = position;
      } else {
        row = line;
        column = board2048Size - 1 - position;
      }
      input[position] = board2048[row][column];
    }

    if (collapse2048Line(input, output)) {
      moved = true;
    }
    for (uint8_t position = 0; position < board2048Size; position++) {
      uint8_t row;
      uint8_t column;
      if (direction == 0) {
        row = position;
        column = line;
      } else if (direction == 1) {
        row = board2048Size - 1 - position;
        column = line;
      } else if (direction == 2) {
        row = line;
        column = position;
      } else {
        row = line;
        column = board2048Size - 1 - position;
      }
      board2048[row][column] = output[position];
    }
  }

  if (!moved) {
    return false;
  }
  spawn2048Tile();
  update2048Score();
  game2048Over = !board2048HasMoves();
  return true;
}

void draw2048Board() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(2, 0);
  display.print("S:");
  display.print(score2048);
  display.setCursor(68, 0);
  display.print("B:");
  display.print(game2048BestScore);

  for (uint8_t row = 0; row < board2048Size; row++) {
    for (uint8_t column = 0; column < board2048Size; column++) {
      int x = board2048X + column * (board2048CellWidth + board2048Gap);
      int y = board2048Y + row * (board2048CellHeight + board2048Gap);
      uint32_t value = tileValueFromExponent(board2048[row][column]);
      if (value == 0) {
        display.drawRoundRect(x, y, board2048CellWidth, board2048CellHeight, 2, SSD1306_WHITE);
        continue;
      }

      display.fillRoundRect(x, y, board2048CellWidth, board2048CellHeight, 2, SSD1306_WHITE);
      display.setTextColor(SSD1306_BLACK);
      int textWidth = value < 10 ? 6 : value < 100 ? 12 : value < 1000 ? 18 : 24;
      if (value < 10000) {
        display.setCursor(x + (board2048CellWidth - textWidth) / 2, y + 2);
        display.print(value);
      } else {
        display.setCursor(x + 5, y + 2);
        display.print(value / 1000);
        display.print("k");
      }
      display.setTextColor(SSD1306_WHITE);
    }
  }
  display.display();
}

void draw2048GameOver() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(2);
  display.setCursor(20, 8);
  display.print("NO MOVES");
  display.setTextSize(1);
  display.setCursor(10, 32);
  display.print("Score:");
  display.print(score2048);
  display.setCursor(10, 40);
  display.print("Best:");
  display.print(game2048BestScore);
  display.setCursor(10, 52);
  display.print(leftHandedMode ? "LS=Retry RS+LS=Menu" : "RS=Retry RS+LS=Menu");
  display.display();
}

bool save2048Game(bool overwriteOldest) {
  if (score2048 < 8) {
    return false;
  }

  Saved2048Game currentSave = {};
  for (uint8_t row = 0; row < board2048Size; row++) {
    for (uint8_t column = 0; column < board2048Size; column++) {
      currentSave.tiles[row * board2048Size + column] = board2048[row][column];
    }
  }
  currentSave.highestTile = score2048;
  currentSave.gameOver = game2048Over ? 1 : 0;

  if (!preferences.begin("game_cfg", false)) {
    return false;
  }

  bool success = true;
  uint8_t targetSlot = game2048ActiveSaveSlot;
  bool updatingExisting = targetSlot < saved2048Count;
  if (updatingExisting) {
    success =     preferences.getBytesLength(gameSaveKeys[targetSlot]) == sizeof(Saved2048Game) &&
    preferences.putBytes(gameSaveKeys[targetSlot], &currentSave,
                           sizeof(currentSave)) == sizeof(currentSave);
    if (success) {
      success = preferences.putBytes(last2048GameKey, &currentSave,
                                     sizeof(currentSave)) == sizeof(currentSave);
    }
    if (success) {
      success = preferences.putUChar(last2048SlotKey, targetSlot) == 1;
    }
  } else if (saved2048Count < max2048Saves) {
    targetSlot = saved2048Count;
    success = preferences.putBytes(gameSaveKeys[targetSlot],
                                   &currentSave, sizeof(currentSave)) == sizeof(currentSave);
    if (success) {
      success = preferences.putBytes(last2048GameKey, &currentSave,
                                     sizeof(currentSave)) == sizeof(currentSave);
    }
    if (success) {
      success = preferences.putUChar(last2048SlotKey, targetSlot) == 1;
    }
    if (success) {
      success = preferences.putUChar("2048Slots", saved2048Count + 1) == 1;
    }
    if (success) {
      saved2048Count++;
    }
  } else if (overwriteOldest) {
    Saved2048Game existing[max2048Saves];
    for (uint8_t i = 0; i < max2048Saves; i++) {
      if (preferences.getBytesLength(gameSaveKeys[i]) != sizeof(Saved2048Game) ||
          preferences.getBytes(gameSaveKeys[i], &existing[i], sizeof(Saved2048Game)) != sizeof(Saved2048Game)) {
        success = false;
        break;
      }
    }
    if (success) {
      for (uint8_t i = 0; i + 1 < max2048Saves; i++) {
        if (preferences.putBytes(gameSaveKeys[i], &existing[i + 1],
                                 sizeof(Saved2048Game)) != sizeof(Saved2048Game)) {
          success = false;
          break;
        }
      }
    }
    if (success) {
      success = preferences.putBytes(gameSaveKeys[max2048Saves - 1],
                                     &currentSave, sizeof(currentSave)) == sizeof(currentSave);
    }
    if (success) {
      success = preferences.putBytes(last2048GameKey, &currentSave,
                                     sizeof(currentSave)) == sizeof(currentSave);
    }
    if (success) {
      targetSlot = max2048Saves - 1;
      success = preferences.putUChar(last2048SlotKey, targetSlot) == 1;
    }
  } else {
    success = false;
  }

  preferences.end();
  if (success) {
    game2048ActiveSaveSlot = targetSlot;
  }
  return success;
}

bool save2048AutoCheckpoint() {
  if (score2048 < 8) {
    return false;
  }

  Saved2048Game currentSave = {};
  for (uint8_t row = 0; row < board2048Size; row++) {
    for (uint8_t column = 0; column < board2048Size; column++) {
      currentSave.tiles[row * board2048Size + column] = board2048[row][column];
    }
  }
  currentSave.highestTile = score2048;
  currentSave.gameOver = game2048Over ? 1 : 0;

  if (!preferences.begin("game_cfg", false)) {
    game2048StorageError = true;
    return false;
  }
  bool success = preferences.putBytes(last2048GameKey, &currentSave,
                                       sizeof(currentSave)) == sizeof(currentSave);
  if (success) {
    success = preferences.putUChar(last2048SlotKey, game2048ActiveSaveSlot) == 1;
  }
  preferences.end();
  if (success) {
    game2048MovesSinceAutoSave = 0;
    game2048LastAutoSaveScore = score2048;
    game2048StorageError = false;
  } else {
    game2048StorageError = true;
  }
  return success;
}

void record2048Move() {
  if (game2048MovesSinceAutoSave < 20) {
    game2048MovesSinceAutoSave++;
  }
  if (score2048 >= 8 &&
      (game2048MovesSinceAutoSave >= 20 || score2048 > game2048LastAutoSaveScore)) {
    save2048AutoCheckpoint();
  }
}

int loadLast2048Game() {
  if (!preferences.begin("game_cfg", true)) {
    return -1;
  }
  if (!preferences.isKey(last2048GameKey)) {
    preferences.end();
    return 0;
  }

  Saved2048Game savedGame;
  uint8_t savedSlot = preferences.getUChar(last2048SlotKey, no2048SaveSlot);
  bool success = preferences.getBytesLength(last2048GameKey) == sizeof(Saved2048Game) &&
    preferences.getBytes(last2048GameKey, &savedGame, sizeof(Saved2048Game)) == sizeof(Saved2048Game) &&
    savedGame.gameOver <= 1;
  preferences.end();
  if (success) {
    for (uint8_t i = 0; i < 16; i++) {
      if (savedGame.tiles[i] > maxPowerOf2Exponent) {
        success = false;
        break;
      }
    }
  }
  if (!success) {
    return -1;
  }

  for (uint8_t row = 0; row < board2048Size; row++) {
    for (uint8_t column = 0; column < board2048Size; column++) {
      board2048[row][column] = savedGame.tiles[row * board2048Size + column];
    }
  }
  game2048Over = savedGame.gameOver != 0;
  game2048OverSaveDeleted = false;
  game2048Started = true;
  game2048ActiveSaveSlot = savedSlot < saved2048Count
    ? savedSlot
    : no2048SaveSlot;
  update2048Score();
  game2048MovesSinceAutoSave = 0;
  game2048LastAutoSaveScore = score2048;
  game2048UpWasPressed = readSinglePlayerButton(ru, lu);
  game2048DownWasPressed = readSinglePlayerButton(rd, ld);
  game2048LeftWasPressed = readSinglePlayerButton(rl, ll);
  game2048RightWasPressed = readSinglePlayerButton(rr, lr);
  return 1;
}

bool clearLast2048Game() {
  if (!preferences.begin("game_cfg", false)) {
    return false;
  }
  bool success = !preferences.isKey(last2048GameKey) ||
    preferences.remove(last2048GameKey);
  if (success && preferences.isKey(last2048SlotKey)) {
    success = preferences.remove(last2048SlotKey);
  }
  preferences.end();
  if (success) {
    game2048ActiveSaveSlot = no2048SaveSlot;
  }
  return success;
}

bool deleteCurrent2048Game() {
  if (!preferences.begin("game_cfg", false)) {
    return false;
  }

  bool success = true;
  uint8_t slot = game2048ActiveSaveSlot;
  if (slot < saved2048Count) {
    for (uint8_t current = slot; current + 1 < saved2048Count; current++) {
      Saved2048Game nextSave;
      if (preferences.getBytesLength(gameSaveKeys[current + 1]) != sizeof(Saved2048Game) ||
          preferences.getBytes(gameSaveKeys[current + 1], &nextSave,
                               sizeof(Saved2048Game)) != sizeof(Saved2048Game) ||
          preferences.putBytes(gameSaveKeys[current], &nextSave,
                               sizeof(Saved2048Game)) != sizeof(Saved2048Game)) {
        success = false;
        break;
      }
    }

    if (success) {
      const char *lastSlotKey = gameSaveKeys[saved2048Count - 1];
      success = !preferences.isKey(lastSlotKey) || preferences.remove(lastSlotKey);
    }
    if (success) {
      success = preferences.putUChar("2048Slots", saved2048Count - 1) == 1;
    }
  }

  if (success && preferences.isKey(last2048GameKey)) {
    success = preferences.remove(last2048GameKey);
  }
  if (success && preferences.isKey(last2048SlotKey)) {
    success = preferences.remove(last2048SlotKey);
  }
  preferences.end();

  if (success) {
    if (slot < saved2048Count) {
      saved2048Count--;
    }
    game2048ActiveSaveSlot = no2048SaveSlot;
  }
  return success;
}

bool load2048Game(uint8_t slot) {
  if (slot >= saved2048Count || !preferences.begin("game_cfg", true)) {
    return false;
  }

  Saved2048Game savedGame;
  bool success = preferences.getBytesLength(gameSaveKeys[slot]) == sizeof(Saved2048Game) &&
    preferences.getBytes(gameSaveKeys[slot], &savedGame, sizeof(Saved2048Game)) == sizeof(Saved2048Game);
  preferences.end();
  if (success) {
    for (uint8_t i = 0; i < 16; i++) {
      if (savedGame.tiles[i] > maxPowerOf2Exponent) {
        success = false;
        break;
      }
    }
  }
  if (!success) {
    return false;
  }

  for (uint8_t row = 0; row < board2048Size; row++) {
    for (uint8_t column = 0; column < board2048Size; column++) {
      board2048[row][column] = savedGame.tiles[row * board2048Size + column];
    }
  }
  game2048Over = savedGame.gameOver != 0;
  game2048OverSaveDeleted = false;
  game2048Started = true;
  game2048ActiveSaveSlot = slot;
  update2048Score();
  game2048MovesSinceAutoSave = 0;
  game2048LastAutoSaveScore = score2048;
  game2048UpWasPressed = readSinglePlayerButton(ru, lu);
  game2048DownWasPressed = readSinglePlayerButton(rd, ld);
  game2048LeftWasPressed = readSinglePlayerButton(rl, ll);
  game2048RightWasPressed = readSinglePlayerButton(rr, lr);
  game2048MenuOpen = false;
  return true;
}

bool refresh2048SaveCount() {
  if (!preferences.begin("game_cfg", true)) {
    return false;
  }

  uint8_t count = 0;
  while (count < max2048Saves &&
         preferences.getBytesLength(gameSaveKeys[count]) == sizeof(Saved2048Game)) {
    count++;
  }
  preferences.end();
  saved2048Count = count;
  return true;
}

bool cleanup2048Saves() {
  Saved2048Game validSaves[max2048Saves];
  uint8_t validCount = 0;
  bool removeLastGame = false;
  bool removeLastSlot = false;
  bool updateLastSlot = false;
  bool hasLastGame = false;
  bool hasLastSlot = false;
  uint8_t storedLastSlot = no2048SaveSlot;
  uint8_t compactedLastSlot = no2048SaveSlot;
  bool changed = false;

  if (!preferences.begin("game_cfg", true)) {
    return false;
  }

  bool success = true;
  hasLastGame = preferences.isKey(last2048GameKey);
  hasLastSlot = preferences.isKey(last2048SlotKey);
  storedLastSlot = preferences.getUChar(last2048SlotKey, no2048SaveSlot);
  for (uint8_t slot = 0; slot < max2048Saves; slot++) {
    if (!preferences.isKey(gameSaveKeys[slot])) {
      if (slot < saved2048Count) {
        changed = true;
      }
      continue;
    }

    Saved2048Game savedGame;
    if (preferences.getBytesLength(gameSaveKeys[slot]) != sizeof(Saved2048Game)) {
      changed = true;
      continue;
    }
    if (preferences.getBytes(gameSaveKeys[slot], &savedGame,
                             sizeof(Saved2048Game)) != sizeof(Saved2048Game)) {
      success = false;
      break;
    }

    uint8_t highestExponent = 0;
    bool validTiles = true;
    for (uint8_t i = 0; i < 16; i++) {
      if (savedGame.tiles[i] > maxPowerOf2Exponent) {
        validTiles = false;
        break;
      }
      if (savedGame.tiles[i] > highestExponent) {
        highestExponent = savedGame.tiles[i];
      }
    }
    if (!validTiles || tileValueFromExponent(highestExponent) < 8 ||
        savedGame.gameOver > 1) {
      changed = true;
      continue;
    }

    if (slot != validCount) {
      changed = true;
    }
    if (slot == storedLastSlot) {
      compactedLastSlot = validCount;
    }
    validSaves[validCount++] = savedGame;
  }

  if (success && hasLastGame) {
    Saved2048Game lastGame;
    if (preferences.getBytesLength(last2048GameKey) != sizeof(Saved2048Game)) {
      removeLastGame = true;
      removeLastSlot = true;
      changed = true;
    } else if (preferences.getBytes(last2048GameKey, &lastGame,
                                    sizeof(Saved2048Game)) != sizeof(Saved2048Game)) {
      success = false;
    } else {
      uint8_t highestExponent = 0;
      bool validTiles = true;
      for (uint8_t i = 0; i < 16; i++) {
        if (lastGame.tiles[i] > maxPowerOf2Exponent) {
          validTiles = false;
          break;
        }
        if (lastGame.tiles[i] > highestExponent) {
          highestExponent = lastGame.tiles[i];
        }
      }
      if (!validTiles || tileValueFromExponent(highestExponent) < 8 ||
          lastGame.gameOver > 1) {
        removeLastGame = true;
        removeLastSlot = true;
        changed = true;
      }
    }
  } else if (success && hasLastSlot) {
    removeLastSlot = true;
    changed = true;
  }

  if (success && hasLastGame && !removeLastGame && hasLastSlot &&
      storedLastSlot != compactedLastSlot) {
    updateLastSlot = true;
    changed = true;
  }

  if (saved2048Count != validCount) {
    changed = true;
  }
  preferences.end();
  if (!success) {
    return false;
  }

  if (changed) {
    if (!preferences.begin("game_cfg", false)) {
      return false;
    }
    for (uint8_t slot = 0; slot < max2048Saves && success; slot++) {
      if (slot < validCount) {
        success = preferences.putBytes(gameSaveKeys[slot], &validSaves[slot],
                                       sizeof(Saved2048Game)) == sizeof(Saved2048Game);
      } else if (preferences.isKey(gameSaveKeys[slot])) {
        success = preferences.remove(gameSaveKeys[slot]);
      }
    }
    if (success && removeLastGame && preferences.isKey(last2048GameKey)) {
      success = preferences.remove(last2048GameKey);
    }
    if (success && removeLastSlot && preferences.isKey(last2048SlotKey)) {
      success = preferences.remove(last2048SlotKey);
    }
    if (success && updateLastSlot) {
      success = preferences.putUChar(last2048SlotKey, compactedLastSlot) == 1;
    }
    if (success) {
      success = preferences.putUChar("2048Slots", validCount) == 1;
    }
    preferences.end();
  }

  if (success) {
    saved2048Count = validCount;
  }
  return success;
}

void open2048Menu() {
  if (highScoresDirty) {
    saveSettingsToNVS();
  }
  game2048MenuOpen = true;
  game2048MenuPage = 0;
  game2048MenuSelection = 0;
  game2048MenuWaitRelease = true;
  game2048StorageError = !refresh2048SaveCount() || game2048StorageError;
}

void exit2048ToMenu() {
  if (highScoresDirty) {
    saveSettingsToNVS();
  }
  game2048Started = false;
  game2048MenuOpen = false;
  returnToMainMenu(menu2048);
}

void save2048AndExit(bool overwriteOldest) {
  game2048NeedsTile8 = false;
  if (score2048 < 8) {
    game2048NeedsTile8 = true;
    return;
  }
  if (!refresh2048SaveCount()) {
    game2048StorageError = true;
    return;
  }
  if (game2048ActiveSaveSlot >= saved2048Count) {
    game2048ActiveSaveSlot = no2048SaveSlot;
  }

  uint8_t slotNumber = game2048ActiveSaveSlot < saved2048Count
    ? game2048ActiveSaveSlot + 1
    : saved2048Count < max2048Saves ? saved2048Count + 1 : max2048Saves;
  if (!save2048Game(overwriteOldest)) {
    game2048StorageError = true;
    return;
  }

  game2048MovesSinceAutoSave = 0;
  game2048LastAutoSaveScore = score2048;
  game2048SavedSlotNumber = slotNumber;
  game2048SaveNoticeStarted = 0;
  game2048MenuPage = 3;
  game2048MenuWaitRelease = true;
  game2048StorageError = false;
}

void draw2048Menu() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  if (game2048MenuPage == 0) {
    display.setCursor(2, 1);
    display.print("2048 MENU");
    const char *options[] = {
      "Save and Exit", "Don't Save and Exit", "Open Game", "New Game",
      "Delete Current Game"
    };
    for (uint8_t i = 0; i < 5; i++) {
      display.setCursor(4, 8 + i * 9);
      display.print(i == game2048MenuSelection ? ">" : " ");
      display.print(options[i]);
    }
    display.setCursor(2, 56);
    if (game2048NeedsTile8) {
      display.print("REACH TILE 8 TO SAVE");
    } else {
      display.print(game2048StorageError ? "SAVE ERROR" :
                   (leftHandedMode ? "LS=Select RS=Resume" : "RS=Select LS=Resume"));
    }
  } else if (game2048MenuPage == 1) {
    display.setCursor(2, 1);
    display.print("OPEN GAME");
    display.setCursor(94, 1);
    display.print(saved2048Count == 0 ? 0 : game2048MenuSelection + 1);
    display.print("/");
    display.print(saved2048Count);
    if (saved2048Count == 0) {
      display.setCursor(12, 27);
      display.print("NO SAVED GAMES");
    } else {
      uint8_t firstSlot = game2048MenuFirstVisible;
      for (uint8_t row = 0; row < 4; row++) {
        uint8_t slot = firstSlot + row;
        if (slot >= saved2048Count) {
          break;
        }
        display.setCursor(8, 12 + row * 10);
        display.print(slot == game2048MenuSelection ? ">" : " ");
        display.print("#");
        display.print(slot + 1);
      }
    }
    display.setCursor(2, 54);
    display.print(game2048StorageError ? "LOAD ERROR" :
                 (leftHandedMode ? "LS=Open RS=Back" : "RS=Open LS=Back"));
  } else if (game2048MenuPage == 2) {
    display.setCursor(2, 5);
    display.print("ALL 4 SAVES FULL");
    display.setCursor(2, 23);
    display.print("Overwrite oldest #1?");
    display.setCursor(2, 48);
    display.print(game2048StorageError ? "SAVE ERROR" :
                 (leftHandedMode ? "LS=Overwrite RS=Cancel" : "RS=Overwrite LS=Cancel"));
  } else if (game2048MenuPage == 3) {
    display.setCursor(4, 19);
    display.print("SAVED TO SLOT #");
    display.print(game2048SavedSlotNumber);
    display.setCursor(19, 40);
    display.print("EXITING...");
  } else {
    display.setCursor(4, 8);
    display.print("DELETE CURRENT GAME?");
    display.setCursor(4, 23);
    if (game2048ActiveSaveSlot < saved2048Count) {
      display.print("SAVED GAME #");
      display.print(game2048ActiveSaveSlot + 1);
    } else {
      display.print("UNSAVED GAME");
    }
    display.setCursor(2, 48);
    display.print(game2048StorageError ? "DELETE ERROR" :
                 (leftHandedMode ? "LS=Delete RS=Cancel" : "RS=Delete LS=Cancel"));
  }
  display.display();
}

void handle2048Menu() {
  bool upPressed = readSinglePlayerButton(ru, lu);
  bool downPressed = readSinglePlayerButton(rd, ld);
  bool leftPressed = readSinglePlayerButton(rl, ll);
  bool rightPressed = readSinglePlayerButton(rr, lr);
  bool selectPressed = readButton(singlePlayerSelectPin()) == LOW;
  bool backPressed = readButton(singlePlayerBackPin()) == LOW;
  bool upTapped = upPressed && !game2048MenuUpWasPressed;
  bool downTapped = downPressed && !game2048MenuDownWasPressed;
  bool leftTapped = leftPressed && !game2048MenuLeftWasPressed;
  bool rightTapped = rightPressed && !game2048MenuRightWasPressed;
  bool selectTapped = selectPressed && !game2048MenuSelectWasPressed;
  bool backTapped = backPressed && !game2048MenuBackWasPressed;

  game2048MenuUpWasPressed = upPressed;
  game2048MenuDownWasPressed = downPressed;
  game2048MenuLeftWasPressed = leftPressed;
  game2048MenuRightWasPressed = rightPressed;
  game2048MenuSelectWasPressed = selectPressed;
  game2048MenuBackWasPressed = backPressed;

  if (game2048MenuWaitRelease) {
    if (!upPressed && !downPressed && !leftPressed && !rightPressed &&
        !selectPressed && !backPressed) {
      game2048MenuWaitRelease = false;
      if (game2048MenuPage == 3) {
        game2048SaveNoticeStarted = millis();
      }
    }
    return;
  }

  if (game2048MenuPage == 0) {
    if (upTapped || leftTapped) {
      game2048MenuSelection = (game2048MenuSelection + 4) % 5;
      game2048NeedsTile8 = false;
    } else if (downTapped || rightTapped) {
      game2048MenuSelection = (game2048MenuSelection + 1) % 5;
      game2048NeedsTile8 = false;
    }
    if (backTapped) {
      game2048MenuOpen = false;
      game2048NeedsTile8 = false;
      return;
    }
    if (selectTapped) {
      game2048StorageError = false;
      if (game2048MenuSelection == 0) {
        if (game2048Over) {
          if (deleteCurrent2048Game()) {
            exit2048ToMenu();
          } else {
            game2048StorageError = true;
          }
        } else if (score2048 < 8) {
          game2048NeedsTile8 = true;
        } else if (saved2048Count == max2048Saves &&
                   game2048ActiveSaveSlot >= saved2048Count) {
          game2048MenuPage = 2;
          game2048MenuWaitRelease = true;
        } else {
          save2048AndExit(false);
        }
      } else if (game2048MenuSelection == 1) {
        if (deleteCurrent2048Game()) {
          exit2048ToMenu();
        } else {
          game2048StorageError = true;
        }
      } else if (game2048MenuSelection == 2) {
        game2048StorageError = !refresh2048SaveCount();
        game2048MenuPage = 1;
        game2048MenuSelection = 0;
        game2048MenuFirstVisible = 0;
        game2048MenuWaitRelease = true;
      } else if (game2048MenuSelection == 3 && clearLast2048Game()) {
        start2048Game();
        game2048MenuOpen = false;
        game2048NeedsTile8 = false;
      } else if (game2048MenuSelection == 3) {
        game2048StorageError = true;
      } else if (game2048MenuSelection == 4) {
        game2048MenuPage = 4;
        game2048StorageError = false;
        game2048MenuWaitRelease = true;
      }
    }
  } else if (game2048MenuPage == 1) {
    if (saved2048Count == 0) {
      if (backTapped) {
        game2048MenuPage = 0;
        game2048MenuSelection = 2;
        game2048MenuWaitRelease = true;
      }
    } else {
      if (upTapped || leftTapped) {
        game2048MenuSelection = (game2048MenuSelection + saved2048Count - 1) % saved2048Count;
      } else if (downTapped || rightTapped) {
        game2048MenuSelection = (game2048MenuSelection + 1) % saved2048Count;
      }
      if (game2048MenuSelection < game2048MenuFirstVisible) {
        game2048MenuFirstVisible = game2048MenuSelection;
      } else if (game2048MenuSelection >= game2048MenuFirstVisible + 4) {
        game2048MenuFirstVisible = game2048MenuSelection - 3;
      }
      if (backTapped) {
        game2048MenuPage = 0;
        game2048MenuSelection = 2;
        game2048MenuFirstVisible = 0;
        game2048MenuWaitRelease = true;
      } else if (selectTapped) {
        game2048StorageError = !load2048Game(game2048MenuSelection);
      }
    }
  } else if (game2048MenuPage == 2) {
    if (backTapped) {
      game2048MenuPage = 0;
      game2048MenuSelection = 0;
      game2048StorageError = false;
      game2048NeedsTile8 = false;
      game2048MenuWaitRelease = true;
    } else if (selectTapped) {
      save2048AndExit(true);
    }
  } else if (game2048MenuPage == 3) {
    if (millis() - game2048SaveNoticeStarted >= 1800) {
      exit2048ToMenu();
    }
  } else if (game2048MenuPage == 4) {
    if (backTapped) {
      game2048MenuPage = 0;
      game2048MenuSelection = 4;
      game2048StorageError = false;
      game2048MenuWaitRelease = true;
    } else if (selectTapped) {
      game2048StorageError = !deleteCurrent2048Game();
      if (!game2048StorageError) {
        exit2048ToMenu();
      }
    }
  }
}

void Game2048() {
  if (!game2048Started) {
    int restoreResult = loadLast2048Game();
    if (restoreResult == 0) {
      start2048Game();
    } else if (restoreResult < 0) {
      start2048Game();
      game2048MenuOpen = true;
      game2048MenuPage = 0;
      game2048MenuWaitRelease = true;
      game2048StorageError = true;
    }
  }

  if (game2048Over && !game2048OverSaveDeleted) {
    if (!deleteCurrent2048Game()) {
      open2048Menu();
      game2048StorageError = true;
    } else {
      game2048OverSaveDeleted = true;
    }
  }

  bool rsPressed = readButton(rs) == LOW;
  bool lsPressed = readButton(ls) == LOW;
  bool exitChordPressed = rsPressed && lsPressed;
  bool exitChordTapped = exitChordPressed && !game2048ChordWasPressed;
  game2048ChordWasPressed = exitChordPressed;

  if (exitChordTapped && !game2048MenuOpen) {
    open2048Menu();
  }

  if (game2048MenuOpen) {
    handle2048Menu();
    if (game2048MenuOpen) {
      draw2048Menu();
    } else if (game2048Started) {
      if (game2048Over) {
        draw2048GameOver();
      } else {
        draw2048Board();
      }
    }
    return;
  }

  if (game2048Over) {
    if (highScoresDirty) {
      saveSettingsToNVS();
    }
    draw2048GameOver();
    if (readButton(singlePlayerSelectPin()) == LOW &&
        readButton(singlePlayerBackPin()) == HIGH) {
      start2048Game();
      delay(200);
    }
    return;
  }

  bool upPressed = readSinglePlayerButton(ru, lu);
  bool downPressed = readSinglePlayerButton(rd, ld);
  bool leftPressed = readSinglePlayerButton(rl, ll);
  bool rightPressed = readSinglePlayerButton(rr, lr);
  bool moved = false;
  if (upPressed && !game2048UpWasPressed) {
    moved = move2048(0);
  } else if (downPressed && !game2048DownWasPressed) {
    moved = move2048(1);
  } else if (leftPressed && !game2048LeftWasPressed) {
    moved = move2048(2);
  } else if (rightPressed && !game2048RightWasPressed) {
    moved = move2048(3);
  }
  if (moved) {
    record2048Move();
  }
  game2048UpWasPressed = upPressed;
  game2048DownWasPressed = downPressed;
  game2048LeftWasPressed = leftPressed;
  game2048RightWasPressed = rightPressed;
  draw2048Board();
}

//2248--------------------------------
const uint8_t board2248Size = 4;
uint8_t board2248[board2248Size][board2248Size];
uint32_t score2248 = 0;
uint32_t bestScore2248 = 0;
uint8_t cursor2248Row = 0;
uint8_t cursor2248Column = 0;
uint8_t chain2248[board2248Size * board2248Size];
uint8_t chain2248Length = 0;
bool game2248Started = false;
bool game2248Over = false;
bool game2248OverSaveDeleted = false;
bool game2248Locked = false;
bool game2248UpWasPressed = false;
bool game2248DownWasPressed = false;
bool game2248LeftWasPressed = false;
bool game2248RightWasPressed = false;
bool game2248SelectWasPressed = false;
bool game2248PendingDirection = false;
uint8_t game2248PendingDirectionValue = 0;
unsigned long game2248PendingDirectionAt = 0;
const unsigned long game2248DiagonalTapWindow = 180;
bool game2248MenuOpen = false;
bool game2248MenuWaitRelease = false;
bool game2248ChordWasPressed = false;
bool game2248MenuUpWasPressed = false;
bool game2248MenuDownWasPressed = false;
bool game2248MenuLeftWasPressed = false;
bool game2248MenuRightWasPressed = false;
bool game2248MenuSelectWasPressed = false;
bool game2248MenuBackWasPressed = false;
bool game2248StorageError = false;
uint8_t game2248MovesSinceAutoSave = 0;
uint32_t game2248LastAutoSaveScore = 0;
uint8_t game2248ActiveSaveSlot = no2048SaveSlot;
uint8_t game2248MenuPage = 0;
uint8_t game2248MenuSelection = 0;
uint8_t game2248MenuFirstVisible = 0;
uint8_t game2248SavedSlotNumber = 0;
unsigned long game2248SaveNoticeStarted = 0;

String format2248Value(uint32_t value) {
  if (value >= 1000000000UL) {
    return String(value / 1000000000UL) + "G";
  }
  if (value >= 1000000UL) {
    return String(value / 1000000UL) + "M";
  }
  if (value >= 1000UL) {
    return String(value / 1000UL) + "K";
  }
  return String(value);
}

void fill2248EmptyCells() {
  while (true) {
    uint8_t emptyCells[board2248Size * board2248Size];
    uint8_t emptyCount = 0;
    for (uint8_t row = 0; row < board2248Size; row++) {
      for (uint8_t column = 0; column < board2248Size; column++) {
        if (board2248[row][column] == 0) {
          emptyCells[emptyCount++] = row * board2248Size + column;
        }
      }
    }
    if (emptyCount == 0) {
      return;
    }
    uint8_t cell = emptyCells[random(0, emptyCount)];
    uint8_t roll = random(0, 10);
    board2248[cell / board2248Size][cell % board2248Size] =
      roll < 6 ? 1 : roll < 9 ? 2 : 3;
  }
}

uint32_t highestTile2248() {
  uint8_t highestExponent = 0;
  for (uint8_t row = 0; row < board2248Size; row++) {
    for (uint8_t column = 0; column < board2248Size; column++) {
      if (board2248[row][column] > highestExponent) {
        highestExponent = board2248[row][column];
      }
    }
  }
  return tileValueFromExponent(highestExponent);
}

Saved2248Game capture2248Game() {
  Saved2248Game savedGame = {};
  for (uint8_t row = 0; row < board2248Size; row++) {
    for (uint8_t column = 0; column < board2248Size; column++) {
      savedGame.tiles[row * board2248Size + column] = board2248[row][column];
    }
  }
  savedGame.highestTile = highestTile2248();
  savedGame.gameOver = game2248Over ? 1 : 0;
  return savedGame;
}

bool valid2248Save(const Saved2248Game &savedGame) {
  if (savedGame.gameOver > 1) {
    return false;
  }
  uint8_t highestExponent = 0;
  for (uint8_t i = 0; i < board2248Size * board2248Size; i++) {
    if (savedGame.tiles[i] == 0 || savedGame.tiles[i] > maxPowerOf2Exponent) {
      return false;
    }
    if (savedGame.tiles[i] > highestExponent) {
      highestExponent = savedGame.tiles[i];
    }
  }
  uint32_t highestTile = tileValueFromExponent(highestExponent);
  return highestTile != 0 && savedGame.highestTile == highestTile;
}

void apply2248Save(const Saved2248Game &savedGame, uint8_t activeSlot) {
  for (uint8_t row = 0; row < board2248Size; row++) {
    for (uint8_t column = 0; column < board2248Size; column++) {
      board2248[row][column] = savedGame.tiles[row * board2248Size + column];
    }
  }
  score2248 = highestTile2248();
  if (score2248 > bestScore2248) {
    bestScore2248 = score2248;
  }
  game2248Over = savedGame.gameOver != 0;
  game2248OverSaveDeleted = false;
  game2248Started = true;
  game2248Locked = false;
  chain2248Length = 0;
  game2248PendingDirection = false;
  game2248ActiveSaveSlot = activeSlot;
  game2248MovesSinceAutoSave = 0;
  game2248LastAutoSaveScore = score2248;
  game2248UpWasPressed = readSinglePlayerButton(ru, lu);
  game2248DownWasPressed = readSinglePlayerButton(rd, ld);
  game2248LeftWasPressed = readSinglePlayerButton(rl, ll);
  game2248RightWasPressed = readSinglePlayerButton(rr, lr);
  game2248SelectWasPressed = readButton(singlePlayerSelectPin()) == LOW;
}

bool save2248Checkpoint() {
  Saved2248Game savedGame = capture2248Game();
  if (!preferences.begin("game_cfg", false)) {
    game2248StorageError = true;
    return false;
  }
  bool success = preferences.putBytes(last2248GameKey, &savedGame,
                                       sizeof(savedGame)) == sizeof(savedGame);
  if (success) {
    success = preferences.putUChar(last2248SlotKey, game2248ActiveSaveSlot) == 1;
  }
  preferences.end();
  if (success) {
    game2248MovesSinceAutoSave = 0;
    game2248LastAutoSaveScore = score2248;
    game2248StorageError = false;
  } else {
    game2248StorageError = true;
  }
  return success;
}

bool clearLast2248Game() {
  if (!preferences.begin("game_cfg", false)) {
    return false;
  }
  bool success = !preferences.isKey(last2248GameKey) ||
    preferences.remove(last2248GameKey);
  if (success && preferences.isKey(last2248SlotKey)) {
    success = preferences.remove(last2248SlotKey);
  }
  preferences.end();
  if (success) {
    game2248ActiveSaveSlot = no2048SaveSlot;
  }
  return success;
}

int loadLast2248Game() {
  if (!preferences.begin("game_cfg", true)) {
    return -1;
  }
  if (!preferences.isKey(last2248GameKey)) {
    preferences.end();
    return 0;
  }
  Saved2248Game savedGame;
  uint8_t savedSlot = preferences.getUChar(last2248SlotKey, no2048SaveSlot);
  bool success = preferences.getBytesLength(last2248GameKey) == sizeof(Saved2248Game) &&
    preferences.getBytes(last2248GameKey, &savedGame, sizeof(Saved2248Game)) ==
      sizeof(Saved2248Game) &&
    valid2248Save(savedGame);
  preferences.end();
  if (!success) {
    return -1;
  }
  apply2248Save(savedGame, savedSlot < saved2248Count
    ? savedSlot
    : no2048SaveSlot);
  return 1;
}

bool refresh2248SaveCount() {
  if (!preferences.begin("game_cfg", true)) {
    return false;
  }
  uint8_t count = 0;
  while (count < max2248Saves &&
         preferences.getBytesLength(gameSaveKeys[max2048Saves +
           maxDropMergeSaves + count]) == sizeof(Saved2248Game)) {
    count++;
  }
  preferences.end();
  saved2248Count = count;
  return true;
}

bool save2248Game(bool overwriteOldest) {
  if (!refresh2248SaveCount()) {
    return false;
  }
  if (game2248ActiveSaveSlot >= saved2248Count) {
    game2248ActiveSaveSlot = no2048SaveSlot;
  }

  Saved2248Game currentSave = capture2248Game();
  if (!preferences.begin("game_cfg", false)) {
    return false;
  }
  bool success = true;
  uint8_t targetSlot = game2248ActiveSaveSlot;
  if (targetSlot < saved2248Count) {
    const char *key = gameSaveKeys[max2048Saves + maxDropMergeSaves + targetSlot];
    success = preferences.getBytesLength(key) == sizeof(Saved2248Game) &&
      preferences.putBytes(key, &currentSave, sizeof(currentSave)) ==
        sizeof(currentSave);
  } else if (saved2248Count < max2248Saves) {
    targetSlot = saved2248Count;
    const char *key = gameSaveKeys[max2048Saves + maxDropMergeSaves + targetSlot];
    success = preferences.putBytes(key, &currentSave, sizeof(currentSave)) ==
      sizeof(currentSave);
    if (success) {
      success = preferences.putUChar("2248Slots", saved2248Count + 1) == 1;
    }
    if (success) {
      saved2248Count++;
    }
  } else if (overwriteOldest) {
    Saved2248Game existing[max2248Saves];
    for (uint8_t i = 0; i < max2248Saves; i++) {
      const char *key = gameSaveKeys[max2048Saves + maxDropMergeSaves + i];
      if (preferences.getBytesLength(key) != sizeof(Saved2248Game) ||
          preferences.getBytes(key, &existing[i], sizeof(Saved2248Game)) !=
            sizeof(Saved2248Game)) {
        success = false;
        break;
      }
    }
    for (uint8_t i = 0; i + 1 < max2248Saves && success; i++) {
      const char *key = gameSaveKeys[max2048Saves + maxDropMergeSaves + i];
      success = preferences.putBytes(key, &existing[i + 1],
                                     sizeof(Saved2248Game)) ==
        sizeof(Saved2248Game);
    }
    targetSlot = max2248Saves - 1;
    if (success) {
      const char *key = gameSaveKeys[max2048Saves + maxDropMergeSaves +
                                     targetSlot];
      success = preferences.putBytes(key, &currentSave,
                                     sizeof(currentSave)) == sizeof(currentSave);
    }
  } else {
    success = false;
  }
  if (success) {
    success = preferences.putBytes(last2248GameKey, &currentSave,
                                   sizeof(currentSave)) == sizeof(currentSave);
  }
  if (success) {
    success = preferences.putUChar(last2248SlotKey, targetSlot) == 1;
  }
  preferences.end();
  if (success) {
    game2248ActiveSaveSlot = targetSlot;
    game2248MovesSinceAutoSave = 0;
    game2248LastAutoSaveScore = score2248;
    game2248StorageError = false;
  }
  return success;
}

bool load2248Game(uint8_t slot) {
  if (slot >= saved2248Count || !preferences.begin("game_cfg", true)) {
    return false;
  }
  Saved2248Game savedGame;
  const char *key = gameSaveKeys[max2048Saves + maxDropMergeSaves + slot];
  bool success = preferences.getBytesLength(key) == sizeof(Saved2248Game) &&
    preferences.getBytes(key, &savedGame, sizeof(Saved2248Game)) ==
      sizeof(Saved2248Game) &&
    valid2248Save(savedGame);
  preferences.end();
  if (!success) {
    return false;
  }
  apply2248Save(savedGame, slot);
  return save2248Checkpoint();
}

bool deleteCurrent2248Game() {
  if (!refresh2248SaveCount()) {
    return false;
  }
  Saved2248Game remaining[max2248Saves];
  uint8_t remainingCount = 0;
  uint8_t activeSlot = game2248ActiveSaveSlot;
  if (!preferences.begin("game_cfg", true)) {
    return false;
  }
  bool success = true;
  for (uint8_t slot = 0; slot < saved2248Count; slot++) {
    if (slot == activeSlot) {
      continue;
    }
    const char *key = gameSaveKeys[max2048Saves + maxDropMergeSaves + slot];
    if (preferences.getBytes(key, &remaining[remainingCount],
                             sizeof(Saved2248Game)) != sizeof(Saved2248Game)) {
      success = false;
      break;
    }
    remainingCount++;
  }
  preferences.end();
  if (!success || !preferences.begin("game_cfg", false)) {
    return false;
  }
  for (uint8_t slot = 0; slot < max2248Saves && success; slot++) {
    const char *key = gameSaveKeys[max2048Saves + maxDropMergeSaves + slot];
    if (slot < remainingCount) {
      success = preferences.putBytes(key, &remaining[slot],
                                     sizeof(Saved2248Game)) ==
        sizeof(Saved2248Game);
    } else if (preferences.isKey(key)) {
      success = preferences.remove(key);
    }
  }
  if (success) {
    success = preferences.putUChar("2248Slots", remainingCount) == 1;
  }
  if (success && preferences.isKey(last2248GameKey)) {
    success = preferences.remove(last2248GameKey);
  }
  if (success && preferences.isKey(last2248SlotKey)) {
    success = preferences.remove(last2248SlotKey);
  }
  preferences.end();
  if (success) {
    saved2248Count = remainingCount;
    game2248ActiveSaveSlot = no2048SaveSlot;
  }
  return success;
}

bool cleanup2248Saves() {
  Saved2248Game validSaves[max2248Saves];
  uint8_t validCount = 0;
  uint8_t storedCount = saved2248Count;
  uint8_t storedLastSlot = no2048SaveSlot;
  uint8_t compactedLastSlot = no2048SaveSlot;
  bool changed = false;
  bool hasLastGame = false;
  bool removeLastGame = false;
  bool removeLastSlot = false;

  if (!preferences.begin("game_cfg", true)) {
    return false;
  }
  bool success = true;
  hasLastGame = preferences.isKey(last2248GameKey);
  storedLastSlot = preferences.getUChar(last2248SlotKey, no2048SaveSlot);
  for (uint8_t slot = 0; slot < max2248Saves; slot++) {
    const char *key = gameSaveKeys[max2048Saves + maxDropMergeSaves + slot];
    if (!preferences.isKey(key)) {
      if (slot < storedCount) changed = true;
      continue;
    }
    Saved2248Game savedGame;
    if (preferences.getBytesLength(key) != sizeof(Saved2248Game)) {
      changed = true;
      continue;
    }
    if (preferences.getBytes(key, &savedGame, sizeof(Saved2248Game)) !=
        sizeof(Saved2248Game)) {
      success = false;
      break;
    }
    if (!valid2248Save(savedGame) || slot != validCount) {
      changed = true;
    }
    if (!valid2248Save(savedGame)) {
      continue;
    }
    if (slot == storedLastSlot) compactedLastSlot = validCount;
    validSaves[validCount++] = savedGame;
  }
  if (success && hasLastGame) {
    Saved2248Game lastGame;
    if (preferences.getBytesLength(last2248GameKey) != sizeof(Saved2248Game)) {
      removeLastGame = true;
      removeLastSlot = true;
      changed = true;
    } else if (preferences.getBytes(last2248GameKey, &lastGame,
                                    sizeof(Saved2248Game)) !=
               sizeof(Saved2248Game)) {
      success = false;
    } else if (!valid2248Save(lastGame)) {
      removeLastGame = true;
      removeLastSlot = true;
      changed = true;
    }
  } else if (success && preferences.isKey(last2248SlotKey)) {
    removeLastSlot = true;
    changed = true;
  }
  if (success && hasLastGame && !removeLastGame &&
      preferences.isKey(last2248SlotKey) &&
      storedLastSlot != compactedLastSlot) {
    changed = true;
  }
  if (storedCount != validCount) changed = true;
  preferences.end();
  if (!success) return false;

  if (changed) {
    if (!preferences.begin("game_cfg", false)) {
      return false;
    }
    for (uint8_t slot = 0; slot < max2248Saves && success; slot++) {
      const char *key = gameSaveKeys[max2048Saves + maxDropMergeSaves + slot];
      if (slot < validCount) {
        success = preferences.putBytes(key, &validSaves[slot],
                                       sizeof(Saved2248Game)) ==
          sizeof(Saved2248Game);
      } else if (preferences.isKey(key)) {
        success = preferences.remove(key);
      }
    }
    if (success && removeLastGame && preferences.isKey(last2248GameKey)) {
      success = preferences.remove(last2248GameKey);
    }
    if (success && removeLastSlot && preferences.isKey(last2248SlotKey)) {
      success = preferences.remove(last2248SlotKey);
    }
    if (success && hasLastGame && !removeLastGame &&
        preferences.isKey(last2248SlotKey)) {
      success = preferences.putUChar(last2248SlotKey, compactedLastSlot) == 1;
    }
    if (success) {
      success = preferences.putUChar("2248Slots", validCount) == 1;
    }
    preferences.end();
  }
  if (success) saved2248Count = validCount;
  return success;
}

bool canLink2248(uint8_t first, uint8_t second) {
  return first != 0 && second != 0 &&
    (first == second ||
     (first > second && first - second == 1) ||
     (second > first && second - first == 1));
}

bool isIn2248Chain(uint8_t cell) {
  for (uint8_t i = 0; i < chain2248Length; i++) {
    if (chain2248[i] == cell) {
      return true;
    }
  }
  return false;
}

bool board2248HasMoves() {
  bool hasEmptyCell = false;
  for (uint8_t row = 0; row < board2248Size; row++) {
    for (uint8_t column = 0; column < board2248Size; column++) {
      uint8_t value = board2248[row][column];
      if (value == 0) {
        hasEmptyCell = true;
        continue;
      }
      for (int8_t rowOffset = -1; rowOffset <= 1; rowOffset++) {
        for (int8_t columnOffset = -1; columnOffset <= 1; columnOffset++) {
          if (rowOffset == 0 && columnOffset == 0) {
            continue;
          }
          int8_t nextRow = row + rowOffset;
          int8_t nextColumn = column + columnOffset;
          if (nextRow >= 0 && nextRow < board2248Size &&
              nextColumn >= 0 && nextColumn < board2248Size &&
              canLink2248(value, board2248[nextRow][nextColumn])) {
            return true;
          }
        }
      }
    }
  }
  return hasEmptyCell;
}

void start2248Game() {
  do {
    for (uint8_t row = 0; row < board2248Size; row++) {
      for (uint8_t column = 0; column < board2248Size; column++) {
        uint8_t roll = random(0, 10);
        board2248[row][column] = roll < 5 ? 1 : roll < 9 ? 2 : 3;
      }
    }
  } while (!board2248HasMoves());
  score2248 = highestTile2248();
  if (score2248 > bestScore2248) bestScore2248 = score2248;
  chain2248Length = 0;
  game2248Locked = false;
  game2248Over = false;
  game2248OverSaveDeleted = false;
  game2248Started = true;
  game2248PendingDirection = false;
  game2248ActiveSaveSlot = no2048SaveSlot;
  game2248MovesSinceAutoSave = 0;
  game2248LastAutoSaveScore = score2248;
  cursor2248Row = board2248Size / 2;
  cursor2248Column = board2248Size / 2;
  game2248UpWasPressed = readSinglePlayerButton(ru, lu);
  game2248DownWasPressed = readSinglePlayerButton(rd, ld);
  game2248LeftWasPressed = readSinglePlayerButton(rl, ll);
  game2248RightWasPressed = readSinglePlayerButton(rr, lr);
  game2248SelectWasPressed = readButton(singlePlayerSelectPin()) == LOW;
}

void move2248Cursor(int8_t rowOffset, int8_t columnOffset) {
  int8_t nextRow = cursor2248Row + rowOffset;
  int8_t nextColumn = cursor2248Column + columnOffset;
  if (nextRow < 0 || nextRow >= board2248Size ||
      nextColumn < 0 || nextColumn >= board2248Size) {
    return;
  }
  uint8_t nextCell = nextRow * board2248Size + nextColumn;

  if (!game2248Locked) {
    cursor2248Row = nextRow;
    cursor2248Column = nextColumn;
    return;
  }
  if (chain2248Length > 1 && nextCell == chain2248[chain2248Length - 2]) {
    chain2248Length--;
    cursor2248Row = nextRow;
    cursor2248Column = nextColumn;
    return;
  }
  uint8_t currentCell = cursor2248Row * board2248Size + cursor2248Column;
  if (board2248[nextRow][nextColumn] != 0 &&
      !isIn2248Chain(nextCell) &&
      canLink2248(board2248[currentCell / board2248Size][currentCell % board2248Size],
                  board2248[nextRow][nextColumn]) &&
      chain2248Length < board2248Size * board2248Size) {
    chain2248[chain2248Length++] = nextCell;
    cursor2248Row = nextRow;
    cursor2248Column = nextColumn;
  }
}

bool directionsAreDiagonal2248(uint8_t first, uint8_t second) {
  return (first == 0 && (second == 2 || second == 3)) ||
         (first == 1 && (second == 2 || second == 3)) ||
         (second == 0 && (first == 2 || first == 3)) ||
         (second == 1 && (first == 2 || first == 3));
}

void move2248Direction(uint8_t direction) {
  if (direction == 0) {
    move2248Cursor(-1, 0);
  } else if (direction == 1) {
    move2248Cursor(1, 0);
  } else if (direction == 2) {
    move2248Cursor(0, -1);
  } else {
    move2248Cursor(0, 1);
  }
}

void move2248Diagonal(uint8_t first, uint8_t second) {
  int8_t rowOffset = 0;
  int8_t columnOffset = 0;
  if (first == 0 || second == 0) rowOffset = -1;
  if (first == 1 || second == 1) rowOffset = 1;
  if (first == 2 || second == 2) columnOffset = -1;
  if (first == 3 || second == 3) columnOffset = 1;
  move2248Cursor(rowOffset, columnOffset);
}

void handle2248DirectionTaps(bool upTapped, bool downTapped,
                             bool leftTapped, bool rightTapped) {
  uint8_t taps[4];
  uint8_t tapCount = 0;
  if (upTapped) taps[tapCount++] = 0;
  if (downTapped) taps[tapCount++] = 1;
  if (leftTapped) taps[tapCount++] = 2;
  if (rightTapped) taps[tapCount++] = 3;

  if (tapCount == 0) {
    if (game2248PendingDirection &&
        millis() - game2248PendingDirectionAt >= game2248DiagonalTapWindow) {
      move2248Direction(game2248PendingDirectionValue);
      game2248PendingDirection = false;
    }
    return;
  }
  if (game2248PendingDirection &&
      millis() - game2248PendingDirectionAt < game2248DiagonalTapWindow) {
    for (uint8_t i = 0; i < tapCount; i++) {
      if (directionsAreDiagonal2248(game2248PendingDirectionValue, taps[i])) {
        move2248Diagonal(game2248PendingDirectionValue, taps[i]);
        game2248PendingDirection = false;
        return;
      }
    }
  }
  if (game2248PendingDirection) {
    move2248Direction(game2248PendingDirectionValue);
  }
  game2248PendingDirection = true;
  game2248PendingDirectionValue = taps[0];
  game2248PendingDirectionAt = millis();
  if (tapCount > 1 && directionsAreDiagonal2248(taps[0], taps[1])) {
    move2248Diagonal(taps[0], taps[1]);
    game2248PendingDirection = false;
  }
}

void finish2248Chain() {
  if (chain2248Length < 2) {
    game2248Locked = false;
    chain2248Length = 0;
    return;
  }
  uint64_t chainSum = 0;
  for (uint8_t i = 0; i < chain2248Length; i++) {
    uint8_t cell = chain2248[i];
    uint32_t value = tileValueFromExponent(
      board2248[cell / board2248Size][cell % board2248Size]);
    chainSum += value;
    if (i + 1 < chain2248Length) {
      board2248[cell / board2248Size][cell % board2248Size] = 0;
    }
  }
  uint8_t finalCell = chain2248[chain2248Length - 1];
  uint8_t mergedExponent = 0;
  while (chainSum > 1 && mergedExponent < maxPowerOf2Exponent) {
    chainSum >>= 1;
    mergedExponent++;
  }
  board2248[finalCell / board2248Size][finalCell % board2248Size] = mergedExponent;
  fill2248EmptyCells();
  score2248 = highestTile2248();
  if (score2248 > bestScore2248) bestScore2248 = score2248;
  game2248Over = !board2248HasMoves();
  game2248Locked = false;
  chain2248Length = 0;
  if (game2248MovesSinceAutoSave < 20) {
    game2248MovesSinceAutoSave++;
  }
  if (game2248MovesSinceAutoSave >= 20 ||
      score2248 > game2248LastAutoSaveScore) {
    save2248Checkpoint();
  }
}

void draw2248Board() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(2, 0);
  display.print("S:");
  display.print(format2248Value(score2248));
  display.setCursor(68, 0);
  display.print("B:");
  display.print(format2248Value(bestScore2248));

  for (uint8_t row = 0; row < board2248Size; row++) {
    for (uint8_t column = 0; column < board2248Size; column++) {
      int x = board2048X + column * (board2048CellWidth + board2048Gap);
      int y = board2048Y + row * (board2048CellHeight + board2048Gap);
      uint8_t cell = row * board2248Size + column;
      uint32_t value = tileValueFromExponent(board2248[row][column]);
      bool selected = isIn2248Chain(cell);
      bool cursor = row == cursor2248Row && column == cursor2248Column;
      if (cursor || selected) {
        display.fillRoundRect(x, y, board2048CellWidth, board2048CellHeight, 2, SSD1306_BLACK);
        display.drawRoundRect(x, y, board2048CellWidth, board2048CellHeight, 2, SSD1306_WHITE);
      } else if (value != 0) {
        display.fillRoundRect(x, y, board2048CellWidth, board2048CellHeight, 2, SSD1306_WHITE);
      } else {
        display.drawRoundRect(x, y, board2048CellWidth, board2048CellHeight, 2, SSD1306_WHITE);
      }
      if (value != 0) {
        String label = format2248Value(value);
        int textWidth = label.length() * 6;
        display.setTextColor(cursor || selected ? SSD1306_WHITE : SSD1306_BLACK);
        display.setCursor(x + (board2048CellWidth - textWidth) / 2, y + 2);
        display.print(label);
        display.setTextColor(SSD1306_WHITE);
      }
    }
  }
  display.display();
}

void draw2248GameOver() {
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(22, 8);
  display.print("NO CHAINS");
  display.setTextSize(1);
  display.setCursor(10, 34);
  display.print("Score:");
  display.print(format2248Value(score2248));
  display.setCursor(10, 45);
  display.print("Select=Retry");
  display.setCursor(10, 55);
  display.print(leftHandedMode ? "RS=Menu" : "LS=Menu");
  display.display();
}

void open2248Menu() {
  game2248MenuOpen = true;
  game2248MenuPage = 0;
  game2248MenuSelection = 0;
  game2248MenuWaitRelease = true;
  game2248PendingDirection = false;
  game2248StorageError = !refresh2248SaveCount() || game2248StorageError;
}

void exit2248ToMenu() {
  game2248Started = false;
  game2248MenuOpen = false;
  returnToMainMenu(menu2248);
}

void save2248AndExit(bool overwriteOldest) {
  if (!refresh2248SaveCount()) {
    game2248StorageError = true;
    return;
  }
  if (game2248ActiveSaveSlot >= saved2248Count) {
    game2248ActiveSaveSlot = no2048SaveSlot;
  }
  uint8_t slotNumber = game2248ActiveSaveSlot < saved2248Count
    ? game2248ActiveSaveSlot + 1
    : saved2248Count < max2248Saves ? saved2248Count + 1 : max2248Saves;
  if (!save2248Game(overwriteOldest)) {
    game2248StorageError = true;
    return;
  }
  game2248SavedSlotNumber = slotNumber;
  game2248SaveNoticeStarted = 0;
  game2248MenuPage = 3;
  game2248MenuWaitRelease = true;
}

void draw2248Menu() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  if (game2248MenuPage == 0) {
    display.setCursor(2, 1);
    display.print("2248 MENU");
    const char *options[] = {
      "Save and Exit", "Don't Save and Exit", "Open Game", "New Game",
      "Delete Current Game"
    };
    for (uint8_t i = 0; i < 5; i++) {
      display.setCursor(4, 8 + i * 9);
      display.print(i == game2248MenuSelection ? ">" : " ");
      display.print(options[i]);
    }
    display.setCursor(2, 56);
    display.print(game2248StorageError ? "SAVE ERROR" :
      (leftHandedMode ? "LS=Select RS=Resume" : "RS=Select LS=Resume"));
  } else if (game2248MenuPage == 1) {
    display.setCursor(2, 1);
    display.print("OPEN GAME");
    display.setCursor(94, 1);
    display.print(saved2248Count == 0 ? 0 : game2248MenuSelection + 1);
    display.print("/");
    display.print(saved2248Count);
    if (saved2248Count == 0) {
      display.setCursor(12, 27);
      display.print("NO SAVED GAMES");
    } else {
      for (uint8_t row = 0; row < 4; row++) {
        uint8_t slot = game2248MenuFirstVisible + row;
        if (slot >= saved2248Count) break;
        display.setCursor(8, 12 + row * 10);
        display.print(slot == game2248MenuSelection ? ">" : " ");
        display.print("#");
        display.print(slot + 1);
      }
    }
    display.setCursor(2, 54);
    display.print(game2248StorageError ? "LOAD ERROR" :
      (leftHandedMode ? "LS=Open RS=Back" : "RS=Open LS=Back"));
  } else if (game2248MenuPage == 2) {
    display.setCursor(2, 5);
    display.print("ALL 4 SAVES FULL");
    display.setCursor(2, 23);
    display.print("Overwrite oldest #1?");
    display.setCursor(2, 48);
    display.print(game2248StorageError ? "SAVE ERROR" :
      (leftHandedMode ? "LS=Overwrite RS=Cancel" :
                        "RS=Overwrite LS=Cancel"));
  } else if (game2248MenuPage == 3) {
    display.setCursor(4, 19);
    display.print("SAVED TO SLOT #");
    display.print(game2248SavedSlotNumber);
    display.setCursor(19, 40);
    display.print("EXITING...");
  } else {
    display.setCursor(4, 8);
    display.print("DELETE CURRENT GAME?");
    display.setCursor(4, 23);
    if (game2248ActiveSaveSlot < saved2248Count) {
      display.print("SAVED GAME #");
      display.print(game2248ActiveSaveSlot + 1);
    } else {
      display.print("UNSAVED GAME");
    }
    display.setCursor(2, 48);
    display.print(game2248StorageError ? "DELETE ERROR" :
      (leftHandedMode ? "LS=Delete RS=Cancel" :
                        "RS=Delete LS=Cancel"));
  }
  display.display();
}

void handle2248Menu() {
  bool upPressed = readSinglePlayerButton(ru, lu);
  bool downPressed = readSinglePlayerButton(rd, ld);
  bool leftPressed = readSinglePlayerButton(rl, ll);
  bool rightPressed = readSinglePlayerButton(rr, lr);
  bool selectPressed = readButton(singlePlayerSelectPin()) == LOW;
  bool backPressed = readButton(singlePlayerBackPin()) == LOW;
  bool upTapped = upPressed && !game2248MenuUpWasPressed;
  bool downTapped = downPressed && !game2248MenuDownWasPressed;
  bool leftTapped = leftPressed && !game2248MenuLeftWasPressed;
  bool rightTapped = rightPressed && !game2248MenuRightWasPressed;
  bool selectTapped = selectPressed && !game2248MenuSelectWasPressed;
  bool backTapped = backPressed && !game2248MenuBackWasPressed;

  game2248MenuUpWasPressed = upPressed;
  game2248MenuDownWasPressed = downPressed;
  game2248MenuLeftWasPressed = leftPressed;
  game2248MenuRightWasPressed = rightPressed;
  game2248MenuSelectWasPressed = selectPressed;
  game2248MenuBackWasPressed = backPressed;

  if (game2248MenuWaitRelease) {
    if (!upPressed && !downPressed && !leftPressed && !rightPressed &&
        !selectPressed && !backPressed) {
      game2248MenuWaitRelease = false;
      if (game2248MenuPage == 3) {
        game2248SaveNoticeStarted = millis();
      }
    }
    return;
  }

  if (game2248MenuPage == 0) {
    if (upTapped || leftTapped) {
      game2248MenuSelection = (game2248MenuSelection + 4) % 5;
    } else if (downTapped || rightTapped) {
      game2248MenuSelection = (game2248MenuSelection + 1) % 5;
    }
    if (backTapped) {
      game2248MenuOpen = false;
      return;
    }
    if (selectTapped) {
      game2248StorageError = false;
      if (game2248MenuSelection == 0) {
        if (game2248Over) {
          if (deleteCurrent2248Game()) {
            exit2248ToMenu();
          } else {
            game2248StorageError = true;
          }
        } else if (!refresh2248SaveCount()) {
          game2248StorageError = true;
        } else if (saved2248Count == max2248Saves &&
                   game2248ActiveSaveSlot >= saved2248Count) {
          game2248MenuPage = 2;
          game2248MenuWaitRelease = true;
        } else {
          save2248AndExit(false);
        }
      } else if (game2248MenuSelection == 1) {
        if (deleteCurrent2248Game()) {
          exit2248ToMenu();
        } else {
          game2248StorageError = true;
        }
      } else if (game2248MenuSelection == 2) {
        game2248StorageError = !refresh2248SaveCount();
        game2248MenuPage = 1;
        game2248MenuSelection = 0;
        game2248MenuFirstVisible = 0;
        game2248MenuWaitRelease = true;
      } else if (game2248MenuSelection == 3) {
        if (clearLast2248Game()) {
          start2248Game();
          game2248MenuOpen = false;
        } else {
          game2248StorageError = true;
        }
      } else if (game2248MenuSelection == 4) {
        game2248MenuPage = 4;
        game2248StorageError = false;
        game2248MenuWaitRelease = true;
      }
    }
  } else if (game2248MenuPage == 1) {
    if (saved2248Count == 0) {
      if (backTapped) {
        game2248MenuPage = 0;
        game2248MenuSelection = 2;
        game2248MenuWaitRelease = true;
      }
    } else {
      if (upTapped || leftTapped) {
        game2248MenuSelection =
          (game2248MenuSelection + saved2248Count - 1) % saved2248Count;
      } else if (downTapped || rightTapped) {
        game2248MenuSelection =
          (game2248MenuSelection + 1) % saved2248Count;
      }
      if (game2248MenuSelection < game2248MenuFirstVisible) {
        game2248MenuFirstVisible = game2248MenuSelection;
      } else if (game2248MenuSelection >= game2248MenuFirstVisible + 4) {
        game2248MenuFirstVisible = game2248MenuSelection - 3;
      }
      if (backTapped) {
        game2248MenuPage = 0;
        game2248MenuSelection = 2;
        game2248MenuFirstVisible = 0;
        game2248MenuWaitRelease = true;
      } else if (selectTapped) {
        game2248StorageError = !load2248Game(game2248MenuSelection);
        if (!game2248StorageError) {
          game2248MenuOpen = false;
        }
      }
    }
  } else if (game2248MenuPage == 2) {
    if (backTapped) {
      game2248MenuPage = 0;
      game2248MenuSelection = 0;
      game2248StorageError = false;
      game2248MenuWaitRelease = true;
    } else if (selectTapped) {
      save2248AndExit(true);
    }
  } else if (game2248MenuPage == 3) {
    if (millis() - game2248SaveNoticeStarted >= 1800) {
      exit2248ToMenu();
    }
  } else if (game2248MenuPage == 4) {
    if (backTapped) {
      game2248MenuPage = 0;
      game2248MenuSelection = 4;
      game2248StorageError = false;
      game2248MenuWaitRelease = true;
    } else if (selectTapped) {
      game2248StorageError = !deleteCurrent2248Game();
      if (!game2248StorageError) {
        exit2248ToMenu();
      }
    }
  }
}

void Game2248() {
  if (!game2248Started) {
    int restoreResult = loadLast2248Game();
    if (restoreResult == 0) {
      start2248Game();
    } else if (restoreResult < 0) {
      start2248Game();
      open2248Menu();
      game2248StorageError = true;
    }
  }

  if (game2248Over && !game2248OverSaveDeleted) {
    if (!deleteCurrent2248Game()) {
      open2248Menu();
      game2248StorageError = true;
    } else {
      game2248OverSaveDeleted = true;
    }
  }

  bool rsPressed = readButton(rs) == LOW;
  bool lsPressed = readButton(ls) == LOW;
  bool exitChordPressed = rsPressed && lsPressed;
  bool exitChordTapped = exitChordPressed && !game2248ChordWasPressed;
  game2248ChordWasPressed = exitChordPressed;
  if (exitChordTapped && !game2248MenuOpen) {
    open2248Menu();
  }
  if (game2248MenuOpen) {
    handle2248Menu();
    if (game2248MenuOpen) {
      draw2248Menu();
    } else if (game2248Started) {
      if (game2248Over) {
        draw2248GameOver();
      } else {
        draw2248Board();
      }
    }
    return;
  }

  if (readButton(singlePlayerBackPin()) == LOW) {
    if (save2248Checkpoint()) {
      game2248Started = false;
      returnToMainMenu(menu2248);
    } else {
      open2248Menu();
      game2248StorageError = true;
    }
    delay(200);
    return;
  }
  if (game2248Over) {
    bool selectPressed = readButton(singlePlayerSelectPin()) == LOW;
    if (selectPressed && !game2248SelectWasPressed) {
      start2248Game();
    }
    game2248SelectWasPressed = selectPressed;
    draw2248GameOver();
    return;
  }

  bool upPressed = readSinglePlayerButton(ru, lu);
  bool downPressed = readSinglePlayerButton(rd, ld);
  bool leftPressed = readSinglePlayerButton(rl, ll);
  bool rightPressed = readSinglePlayerButton(rr, lr);
  bool selectPressed = readButton(singlePlayerSelectPin()) == LOW;
  bool upTapped = upPressed && !game2248UpWasPressed;
  bool downTapped = downPressed && !game2248DownWasPressed;
  bool leftTapped = leftPressed && !game2248LeftWasPressed;
  bool rightTapped = rightPressed && !game2248RightWasPressed;
  bool selectTapped = selectPressed && !game2248SelectWasPressed;
  game2248UpWasPressed = upPressed;
  game2248DownWasPressed = downPressed;
  game2248LeftWasPressed = leftPressed;
  game2248RightWasPressed = rightPressed;
  game2248SelectWasPressed = selectPressed;

  handle2248DirectionTaps(upTapped, downTapped, leftTapped, rightTapped);
  if (selectTapped) {
    if (game2248PendingDirection) {
      move2248Direction(game2248PendingDirectionValue);
      game2248PendingDirection = false;
    }
    if (!game2248Locked) {
      if (board2248[cursor2248Row][cursor2248Column] != 0) {
        uint8_t cell = cursor2248Row * board2248Size + cursor2248Column;
        chain2248[0] = cell;
        chain2248Length = 1;
        game2248Locked = true;
      }
    } else {
      finish2248Chain();
    }
  }
  draw2248Board();
}

const uint8_t dropMergeSize = 4;
const int dropMergeBoardX = 5;
const int dropMergeBoardY = 17;
const int dropMergeCellWidth = 28;
const int dropMergeCellHeight = 8;
const int dropMergeGap = 2;
uint8_t dropMergeBoard[dropMergeSize][dropMergeSize];
uint32_t dropMergeScore = 0;
uint8_t dropMergeTile = 1;
uint8_t dropMergeColumn = 1;
bool dropMergeStarted = false;
bool dropMergeGameOver = false;
bool dropMergeOverSaveDeleted = false;
bool dropMergeLeftWasPressed = false;
bool dropMergeRightWasPressed = false;
bool dropMergeDownWasPressed = false;
bool dropMergeSelectWasPressed = false;
bool dropMergeMenuOpen = false;
bool dropMergeMenuWaitRelease = false;
bool dropMergeGameplayWaitRelease = false;
bool dropMergeMenuChordWasPressed = false;
bool dropMergeMenuUpWasPressed = false;
bool dropMergeMenuDownWasPressed = false;
bool dropMergeMenuLeftWasPressed = false;
bool dropMergeMenuRightWasPressed = false;
bool dropMergeMenuSelectWasPressed = false;
bool dropMergeMenuBackWasPressed = false;
bool dropMergeStorageError = false;
uint8_t dropMergeActiveSaveSlot = no2048SaveSlot;
uint8_t dropMergeSavedCount = 0;
uint8_t dropMergeMenuPage = 0;
uint8_t dropMergeMenuSelection = 0;
uint8_t dropMergeMenuFirstVisible = 0;
uint8_t dropMergeSavedSlotNumber = 0;
unsigned long dropMergeSaveNoticeStarted = 0;
bool dropMergeSaveExists[maxDropMergeSaves] = {};

uint8_t randomDropMergeTile() {
  return random(0, 10) == 0 ? 2 : 1;
}

void startDropMergeGame() {
  for (uint8_t row = 0; row < dropMergeSize; row++) {
    for (uint8_t column = 0; column < dropMergeSize; column++) {
      dropMergeBoard[row][column] = 0;
    }
  }
  dropMergeScore = 0;
  dropMergeTile = randomDropMergeTile();
  dropMergeColumn = 1;
  dropMergeGameOver = false;
  dropMergeOverSaveDeleted = false;
  dropMergeStarted = true;
  dropMergeActiveSaveSlot = no2048SaveSlot;
  dropMergeLeftWasPressed = readSinglePlayerButton(rl, ll);
  dropMergeRightWasPressed = readSinglePlayerButton(rr, lr);
  dropMergeDownWasPressed = readSinglePlayerButton(rd, ld);
  dropMergeSelectWasPressed = readButton(singlePlayerSelectPin()) == LOW;
}

uint32_t highestDropMergeTile() {
  uint8_t highestExponent = 0;
  for (uint8_t row = 0; row < dropMergeSize; row++) {
    for (uint8_t column = 0; column < dropMergeSize; column++) {
      if (dropMergeBoard[row][column] > highestExponent) {
        highestExponent = dropMergeBoard[row][column];
      }
    }
  }
  return tileValueFromExponent(highestExponent);
}

void compactDropMergeBoard(uint8_t &activeRow, uint8_t activeColumn) {
  for (uint8_t column = 0; column < dropMergeSize; column++) {
    int8_t writeRow = dropMergeSize - 1;
    for (int8_t row = dropMergeSize - 1; row >= 0; row--) {
      if (dropMergeBoard[row][column] == 0) {
        continue;
      }
      if (column == activeColumn && row == activeRow) {
        activeRow = writeRow;
      }
      if (row != writeRow) {
        dropMergeBoard[writeRow][column] = dropMergeBoard[row][column];
        dropMergeBoard[row][column] = 0;
      }
      writeRow--;
    }
  }
}

void resolveDropMerge(uint8_t row, uint8_t column) {
  uint8_t activeColumn = column;
  while (true) {
    int8_t mergeRow = -1;
    int8_t mergeColumn = -1;
    uint8_t value = dropMergeBoard[row][activeColumn];
    if (value > 0 && row + 1 < dropMergeSize &&
        dropMergeBoard[row + 1][activeColumn] == value) {
      mergeRow = row + 1;
      mergeColumn = activeColumn;
    } else if (value > 0 && activeColumn > 0 &&
               dropMergeBoard[row][activeColumn - 1] == value) {
      mergeRow = row;
      mergeColumn = activeColumn - 1;
    } else if (value > 0 && activeColumn + 1 < dropMergeSize &&
               dropMergeBoard[row][activeColumn + 1] == value) {
      mergeRow = row;
      mergeColumn = activeColumn + 1;
    } else if (value > 0 && row > 0 &&
               dropMergeBoard[row - 1][activeColumn] == value) {
      mergeRow = row - 1;
      mergeColumn = activeColumn;
    }

    if (mergeRow < 0) {
      for (uint8_t scanRow = 0; scanRow < dropMergeSize && mergeRow < 0;
           scanRow++) {
        for (uint8_t scanColumn = 0;
             scanColumn < dropMergeSize && mergeRow < 0; scanColumn++) {
          value = dropMergeBoard[scanRow][scanColumn];
          if (value == 0 || value >= maxPowerOf2Exponent) {
            continue;
          }
          if (scanRow + 1 < dropMergeSize &&
              dropMergeBoard[scanRow + 1][scanColumn] == value) {
            row = scanRow;
            activeColumn = scanColumn;
            mergeRow = scanRow + 1;
            mergeColumn = scanColumn;
          } else if (scanColumn + 1 < dropMergeSize &&
                     dropMergeBoard[scanRow][scanColumn + 1] == value) {
            row = scanRow;
            activeColumn = scanColumn;
            mergeRow = scanRow;
            mergeColumn = scanColumn + 1;
          }
        }
      }
      if (mergeRow < 0) {
        break;
      }
    }

    value = dropMergeBoard[row][activeColumn];
    if (value >= maxPowerOf2Exponent) {
      break;
    }
    uint8_t mergedValue = value + 1;
    dropMergeBoard[row][activeColumn] = mergedValue;
    dropMergeBoard[mergeRow][mergeColumn] = 0;
    compactDropMergeBoard(row, activeColumn);
  }
}

bool dropMergeHasOpenColumn() {
  for (uint8_t column = 0; column < dropMergeSize; column++) {
    if (dropMergeBoard[0][column] == 0) {
      return true;
    }
  }
  return false;
}

void dropMergeTileIntoColumn() {
  int8_t row = dropMergeSize - 1;
  while (row >= 0 && dropMergeBoard[row][dropMergeColumn] != 0) {
    row--;
  }
  if (row < 0) {
    if (!dropMergeHasOpenColumn()) {
      dropMergeGameOver = true;
    }
    return;
  }

  dropMergeBoard[row][dropMergeColumn] = dropMergeTile;
  resolveDropMerge(row, dropMergeColumn);
  dropMergeScore = highestDropMergeTile();
  if (dropMergeScore > dropMergeHighScore) {
    dropMergeHighScore = dropMergeScore;
    highScoresDirty = true;
  }
  if (!dropMergeHasOpenColumn()) {
    dropMergeGameOver = true;
    return;
  }
  dropMergeTile = randomDropMergeTile();
}

void drawDropMergeTile(uint32_t value, int x, int y, bool preview) {
  if (preview) {
    display.drawRoundRect(x, y, dropMergeCellWidth, dropMergeCellHeight, 2,
                         SSD1306_WHITE);
  } else {
    display.fillRoundRect(x, y, dropMergeCellWidth, dropMergeCellHeight, 2,
                          SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK);
  }

  uint16_t textWidth = value < 10 ? 6 : value < 100 ? 12 :
                       value < 1000 ? 18 : 24;
  display.setCursor(x + (dropMergeCellWidth - textWidth) / 2, y);
  if (value < 10000) {
    display.print(value);
  } else {
    display.print(value / 1000);
    display.print("k");
  }
  if (!preview) {
    display.setTextColor(SSD1306_WHITE);
  }
}

void drawDropMergeGame() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(2, 0);
  display.print("S:");
  display.print(dropMergeScore);
  display.setCursor(72, 0);
  display.print("HI:");
  display.print(dropMergeHighScore);

  if (dropMergeGameOver) {
    display.setCursor(30, 25);
    display.print("BOARD FULL");
    display.setCursor(2, 40);
    display.print("SCORE:");
    display.print(dropMergeScore);
    display.setCursor(72, 40);
    display.print("HI:");
    display.print(dropMergeHighScore);
    display.setCursor(2, 56);
    display.print(leftHandedMode ? "LS=Retry RS=Menu" : "RS=Retry LS=Menu");
  } else {
    int previewX = dropMergeBoardX +
                   dropMergeColumn * (dropMergeCellWidth + dropMergeGap);
    drawDropMergeTile(tileValueFromExponent(dropMergeTile), previewX, 8, true);
    for (uint8_t row = 0; row < dropMergeSize; row++) {
      for (uint8_t column = 0; column < dropMergeSize; column++) {
        int x = dropMergeBoardX +
                column * (dropMergeCellWidth + dropMergeGap);
        int y = dropMergeBoardY +
                row * (dropMergeCellHeight + dropMergeGap);
        uint32_t value = tileValueFromExponent(dropMergeBoard[row][column]);
        if (value == 0) {
          display.drawRoundRect(x, y, dropMergeCellWidth,
                               dropMergeCellHeight, 2, SSD1306_WHITE);
        } else {
          drawDropMergeTile(value, x, y, false);
        }
      }
    }
    display.setCursor(2, 56);
    display.print("RS+LS=Menu D=Drop");
  }
  display.display();
}

bool refreshDropMergeSaves() {
  if (!preferences.begin("game_cfg", true)) {
    return false;
  }
  dropMergeSavedCount = 0;
  for (uint8_t slot = 0; slot < maxDropMergeSaves; slot++) {
    const char *key = gameSaveKeys[max2048Saves + slot];
    dropMergeSaveExists[slot] =
      preferences.getBytesLength(key) == sizeof(SavedDropMergeGame);
    if (dropMergeSaveExists[slot]) {
      dropMergeSavedCount++;
    }
  }
  preferences.end();
  return true;
}

bool reset2048SavedGames() {
  if (!preferences.begin("game_cfg", false)) {
    return false;
  }
  bool success = true;
  for (uint8_t slot = 0; slot < max2048Saves && success; slot++) {
    const char *key = gameSaveKeys[slot];
    if (preferences.isKey(key)) {
      success = preferences.remove(key);
    }
  }
  if (success && preferences.isKey(last2048GameKey)) {
    success = preferences.remove(last2048GameKey);
  }
  if (success && preferences.isKey(last2048SlotKey)) {
    success = preferences.remove(last2048SlotKey);
  }
  if (success) {
    success = preferences.remove("2048Slots") ||
      !preferences.isKey("2048Slots");
  }
  preferences.end();
  if (success) {
    if (!preferences.begin("game_cfg", true)) {
      return false;
    }
    for (uint8_t slot = 0; slot < max2048Saves && success; slot++) {
      success = !preferences.isKey(gameSaveKeys[slot]);
    }
    success = success && !preferences.isKey(last2048GameKey) &&
      !preferences.isKey(last2048SlotKey);
    preferences.end();
  }
  if (success) {
    success = refresh2048SaveCount() && saved2048Count == 0;
  }
  if (success) {
    game2048ActiveSaveSlot = no2048SaveSlot;
  }
  return success;
}

bool reset2248SavedGames() {
  if (!preferences.begin("game_cfg", false)) {
    return false;
  }
  bool success = true;
  for (uint8_t slot = 0; slot < max2248Saves && success; slot++) {
    const char *key = gameSaveKeys[max2048Saves + maxDropMergeSaves + slot];
    if (preferences.isKey(key)) {
      success = preferences.remove(key);
    }
  }
  if (success && preferences.isKey(last2248GameKey)) {
    success = preferences.remove(last2248GameKey);
  }
  if (success && preferences.isKey(last2248SlotKey)) {
    success = preferences.remove(last2248SlotKey);
  }
  if (success) {
    success = preferences.remove("2248Slots") ||
      !preferences.isKey("2248Slots");
  }
  preferences.end();
  if (success) {
    if (!preferences.begin("game_cfg", true)) {
      return false;
    }
    for (uint8_t slot = 0; slot < max2248Saves && success; slot++) {
      success = !preferences.isKey(
        gameSaveKeys[max2048Saves + maxDropMergeSaves + slot]);
    }
    success = success && !preferences.isKey(last2248GameKey) &&
      !preferences.isKey(last2248SlotKey);
    preferences.end();
  }
  if (success) {
    success = refresh2248SaveCount() && saved2248Count == 0;
  }
  if (success) {
    game2248ActiveSaveSlot = no2048SaveSlot;
  }
  return success;
}

bool resetDropMergeSavedGames() {
  if (!preferences.begin("game_cfg", false)) {
    return false;
  }
  bool success = true;
  for (uint8_t slot = 0; slot < maxDropMergeSaves && success; slot++) {
    const char *key = gameSaveKeys[max2048Saves + slot];
    if (preferences.isKey(key)) {
      success = preferences.remove(key);
    }
  }
  preferences.end();
  if (success) {
    success = refreshDropMergeSaves() && dropMergeSavedCount == 0;
  }
  if (success) {
    dropMergeActiveSaveSlot = no2048SaveSlot;
    for (uint8_t slot = 0; slot < maxDropMergeSaves; slot++) {
      dropMergeSaveExists[slot] = false;
    }
  }
  return success;
}

bool saveDropMergeGame(uint8_t slot) {
  if (slot >= maxDropMergeSaves) {
    return false;
  }
  SavedDropMergeGame savedGame = {};
  for (uint8_t row = 0; row < dropMergeSize; row++) {
    for (uint8_t column = 0; column < dropMergeSize; column++) {
      savedGame.tiles[row * dropMergeSize + column] =
        dropMergeBoard[row][column];
    }
  }
  savedGame.highestTile = dropMergeScore;
  savedGame.nextTile = dropMergeTile;
  savedGame.gameOver = dropMergeGameOver ? 1 : 0;

  if (!preferences.begin("game_cfg", false)) {
    return false;
  }
  const char *key = gameSaveKeys[max2048Saves + slot];
  bool success = preferences.putBytes(key, &savedGame, sizeof(savedGame)) ==
                 sizeof(savedGame);
  preferences.end();
  if (success) {
    bool wasSaved = dropMergeSaveExists[slot];
    dropMergeSaveExists[slot] = true;
    if (!wasSaved && dropMergeSavedCount < maxDropMergeSaves) {
      dropMergeSavedCount++;
    }
    dropMergeActiveSaveSlot = slot;
  }
  return success;
}

bool loadDropMergeGame(uint8_t slot) {
  if (slot >= maxDropMergeSaves || !preferences.begin("game_cfg", true)) {
    return false;
  }
  SavedDropMergeGame savedGame;
  const char *key = gameSaveKeys[max2048Saves + slot];
  bool success =
    preferences.getBytesLength(key) == sizeof(SavedDropMergeGame) &&
    preferences.getBytes(key, &savedGame, sizeof(savedGame)) ==
      sizeof(savedGame) &&
    savedGame.gameOver <= 1 &&
    (savedGame.nextTile == 1 || savedGame.nextTile == 2);
  preferences.end();
  if (!success) {
    return false;
  }

  uint8_t highestExponent = 0;
  for (uint8_t row = 0; row < dropMergeSize; row++) {
    for (uint8_t column = 0; column < dropMergeSize; column++) {
      uint8_t value = savedGame.tiles[row * dropMergeSize + column];
      if (value > maxPowerOf2Exponent) {
        return false;
      }
      if (value > highestExponent) {
        highestExponent = value;
      }
    }
  }
  uint32_t highestTile = tileValueFromExponent(highestExponent);
  if (highestTile != savedGame.highestTile) {
    return false;
  }
  for (uint8_t row = 0; row < dropMergeSize; row++) {
    for (uint8_t column = 0; column < dropMergeSize; column++) {
      dropMergeBoard[row][column] =
        savedGame.tiles[row * dropMergeSize + column];
    }
  }
  dropMergeScore = highestTile;
  dropMergeTile = savedGame.nextTile;
  dropMergeGameOver = savedGame.gameOver != 0;
  dropMergeOverSaveDeleted = false;
  dropMergeStarted = true;
  dropMergeActiveSaveSlot = slot;
  dropMergeLeftWasPressed = readSinglePlayerButton(rl, ll);
  dropMergeRightWasPressed = readSinglePlayerButton(rr, lr);
  dropMergeDownWasPressed = readSinglePlayerButton(rd, ld);
  dropMergeSelectWasPressed = readButton(singlePlayerSelectPin()) == LOW;
  dropMergeMenuOpen = false;
  return true;
}

bool deleteCurrentDropMergeGame() {
  if (!refreshDropMergeSaves()) {
    return false;
  }
  if (dropMergeActiveSaveSlot >= maxDropMergeSaves ||
      !dropMergeSaveExists[dropMergeActiveSaveSlot]) {
    return true;
  }

  SavedDropMergeGame remainingSaves[maxDropMergeSaves];
  uint8_t remainingCount = 0;
  if (!preferences.begin("game_cfg", true)) {
    return false;
  }
  bool success = true;
  for (uint8_t slot = 0; slot < maxDropMergeSaves; slot++) {
    if (!dropMergeSaveExists[slot] || slot == dropMergeActiveSaveSlot) {
      continue;
    }
    const char *key = gameSaveKeys[max2048Saves + slot];
    if (preferences.getBytes(key, &remainingSaves[remainingCount],
                             sizeof(SavedDropMergeGame)) !=
        sizeof(SavedDropMergeGame)) {
      success = false;
      break;
    }
    remainingCount++;
  }
  preferences.end();
  if (!success || !preferences.begin("game_cfg", false)) {
    return false;
  }

  for (uint8_t slot = 0; slot < maxDropMergeSaves && success; slot++) {
    const char *key = gameSaveKeys[max2048Saves + slot];
    if (slot < remainingCount) {
      success = preferences.putBytes(key, &remainingSaves[slot],
                                     sizeof(SavedDropMergeGame)) ==
                sizeof(SavedDropMergeGame);
    } else if (preferences.isKey(key)) {
      success = preferences.remove(key);
    }
  }
  preferences.end();
  if (success) {
    dropMergeActiveSaveSlot = no2048SaveSlot;
    success = refreshDropMergeSaves();
  }
  return success;
}

void exitDropMergeToMenu() {
  if (highScoresDirty) {
    saveSettingsToNVS();
  }
  dropMergeStarted = false;
  dropMergeMenuOpen = false;
  returnToMainMenu(menuDropMerge);
}

void saveDropMergeAndExit(bool overwriteOldest) {
  if (!refreshDropMergeSaves()) {
    dropMergeStorageError = true;
    return;
  }

  uint8_t targetSlot = dropMergeActiveSaveSlot;
  if (targetSlot >= maxDropMergeSaves || !dropMergeSaveExists[targetSlot]) {
    targetSlot = 0;
    while (targetSlot < maxDropMergeSaves &&
           dropMergeSaveExists[targetSlot]) {
      targetSlot++;
    }
    if (targetSlot == maxDropMergeSaves) {
      if (!overwriteOldest) {
        dropMergeMenuPage = 2;
        dropMergeMenuWaitRelease = true;
        return;
      }
      targetSlot = 0;
    }
  }

  if (!saveDropMergeGame(targetSlot)) {
    dropMergeStorageError = true;
    return;
  }
  dropMergeSavedSlotNumber = targetSlot + 1;
  dropMergeSaveNoticeStarted = 0;
  dropMergeMenuPage = 3;
  dropMergeMenuWaitRelease = true;
  dropMergeStorageError = false;
}

uint8_t nextDropMergeSaveSlot(uint8_t currentSlot, bool reverse) {
  for (uint8_t offset = 1; offset <= maxDropMergeSaves; offset++) {
    uint8_t candidate = reverse
      ? (currentSlot + maxDropMergeSaves - offset) % maxDropMergeSaves
      : (currentSlot + offset) % maxDropMergeSaves;
    if (dropMergeSaveExists[candidate]) {
      return candidate;
    }
  }
  return currentSlot;
}

void openDropMergeMenu() {
  if (highScoresDirty) {
    saveSettingsToNVS();
  }
  dropMergeMenuOpen = true;
  dropMergeMenuPage = 0;
  dropMergeMenuSelection = 0;
  dropMergeMenuWaitRelease = true;
  dropMergeStorageError =
    !refreshDropMergeSaves() || dropMergeStorageError;
}

void drawDropMergeMenu() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  if (dropMergeMenuPage == 0) {
    display.setCursor(2, 1);
    display.print("DROP MERGE MENU");
    const char *options[] = {
      "Save and Exit", "Don't Save and Exit", "Open Game", "New Game",
      "Delete Current Game"
    };
    for (uint8_t i = 0; i < 5; i++) {
      display.setCursor(4, 8 + i * 9);
      display.print(i == dropMergeMenuSelection ? ">" : " ");
      display.print(options[i]);
    }
    display.setCursor(2, 56);
    display.print(dropMergeStorageError ? "STORAGE ERROR" :
                  (leftHandedMode ? "LS=Select RS=Resume" :
                                    "RS=Select LS=Resume"));
  } else if (dropMergeMenuPage == 1) {
    display.setCursor(2, 1);
    display.print("OPEN GAME");
    display.setCursor(94, 1);
    display.print(dropMergeSavedCount == 0 ? 0 : dropMergeMenuSelection + 1);
    display.print("/");
    display.print(maxDropMergeSaves);
    if (dropMergeSavedCount == 0) {
      display.setCursor(12, 27);
      display.print("NO SAVED GAMES");
    } else {
      for (uint8_t row = 0; row < maxDropMergeSaves; row++) {
        uint8_t slot = dropMergeMenuFirstVisible + row;
        if (slot >= maxDropMergeSaves) {
          break;
        }
        if (!dropMergeSaveExists[slot]) {
          continue;
        }
        display.setCursor(8, 12 + row * 10);
        display.print(slot == dropMergeMenuSelection ? ">" : " ");
        display.print("#");
        display.print(slot + 1);
      }
    }
    display.setCursor(2, 54);
    display.print(dropMergeStorageError ? "LOAD ERROR" :
                  (leftHandedMode ? "LS=Open RS=Back" :
                                    "RS=Open LS=Back"));
  } else if (dropMergeMenuPage == 2) {
    display.setCursor(2, 5);
    display.print("ALL 4 SAVES FULL");
    display.setCursor(2, 23);
    display.print("Overwrite oldest #1?");
    display.setCursor(2, 48);
    display.print(dropMergeStorageError ? "SAVE ERROR" :
                  (leftHandedMode ? "LS=Overwrite RS=Cancel" :
                                    "RS=Overwrite LS=Cancel"));
  } else if (dropMergeMenuPage == 3) {
    display.setCursor(4, 19);
    display.print("SAVED TO SLOT #");
    display.print(dropMergeSavedSlotNumber);
    display.setCursor(19, 40);
    display.print("EXITING...");
  } else {
    display.setCursor(4, 8);
    display.print("DELETE CURRENT GAME?");
    display.setCursor(4, 23);
    if (dropMergeActiveSaveSlot < maxDropMergeSaves &&
        dropMergeSaveExists[dropMergeActiveSaveSlot]) {
      display.print("SAVED GAME #");
      display.print(dropMergeActiveSaveSlot + 1);
    } else {
      display.print("UNSAVED GAME");
    }
    display.setCursor(2, 48);
    display.print(dropMergeStorageError ? "DELETE ERROR" :
                  (leftHandedMode ? "LS=Delete RS=Cancel" :
                                    "RS=Delete LS=Cancel"));
  }
  display.display();
}

void handleDropMergeMenu() {
  bool upPressed = readSinglePlayerButton(ru, lu);
  bool downPressed = readSinglePlayerButton(rd, ld);
  bool leftPressed = readSinglePlayerButton(rl, ll);
  bool rightPressed = readSinglePlayerButton(rr, lr);
  bool selectPressed = readButton(singlePlayerSelectPin()) == LOW;
  bool backPressed = readButton(singlePlayerBackPin()) == LOW;
  bool upTapped = upPressed && !dropMergeMenuUpWasPressed;
  bool downTapped = downPressed && !dropMergeMenuDownWasPressed;
  bool leftTapped = leftPressed && !dropMergeMenuLeftWasPressed;
  bool rightTapped = rightPressed && !dropMergeMenuRightWasPressed;
  bool selectTapped = selectPressed && !dropMergeMenuSelectWasPressed;
  bool backTapped = backPressed && !dropMergeMenuBackWasPressed;
  dropMergeMenuUpWasPressed = upPressed;
  dropMergeMenuDownWasPressed = downPressed;
  dropMergeMenuLeftWasPressed = leftPressed;
  dropMergeMenuRightWasPressed = rightPressed;
  dropMergeMenuSelectWasPressed = selectPressed;
  dropMergeMenuBackWasPressed = backPressed;

  if (dropMergeMenuWaitRelease) {
    if (!upPressed && !downPressed && !leftPressed && !rightPressed &&
        !selectPressed && !backPressed) {
      dropMergeMenuWaitRelease = false;
      if (dropMergeMenuPage == 3) {
        dropMergeSaveNoticeStarted = millis();
      }
    }
    return;
  }

  if (dropMergeMenuPage == 0) {
    if (upTapped || leftTapped) {
      dropMergeMenuSelection = (dropMergeMenuSelection + 4) % 5;
    } else if (downTapped || rightTapped) {
      dropMergeMenuSelection = (dropMergeMenuSelection + 1) % 5;
    }
    if (backTapped) {
      dropMergeMenuOpen = false;
    } else if (selectTapped) {
      dropMergeStorageError = false;
      if (dropMergeMenuSelection == 0) {
        if (dropMergeGameOver) {
          if (deleteCurrentDropMergeGame()) {
            exitDropMergeToMenu();
          } else {
            dropMergeStorageError = true;
          }
        } else {
          saveDropMergeAndExit(false);
        }
      } else if (dropMergeMenuSelection == 1) {
        if (deleteCurrentDropMergeGame()) {
          exitDropMergeToMenu();
        } else {
          dropMergeStorageError = true;
        }
      } else if (dropMergeMenuSelection == 2) {
        dropMergeStorageError = !refreshDropMergeSaves();
        dropMergeMenuPage = 1;
        dropMergeMenuSelection = 0;
        while (dropMergeMenuSelection < maxDropMergeSaves &&
               !dropMergeSaveExists[dropMergeMenuSelection]) {
          dropMergeMenuSelection++;
        }
        dropMergeMenuFirstVisible = 0;
        dropMergeMenuWaitRelease = true;
      } else if (dropMergeMenuSelection == 3) {
        startDropMergeGame();
        dropMergeMenuOpen = false;
      } else if (dropMergeMenuSelection == 4) {
        dropMergeMenuPage = 4;
        dropMergeStorageError = false;
        dropMergeMenuWaitRelease = true;
      }
    }
  } else if (dropMergeMenuPage == 1) {
    if (dropMergeSavedCount == 0) {
      if (backTapped) {
        dropMergeMenuPage = 0;
        dropMergeMenuSelection = 2;
        dropMergeMenuWaitRelease = true;
      }
    } else {
      if (upTapped || leftTapped) {
        dropMergeMenuSelection =
          nextDropMergeSaveSlot(dropMergeMenuSelection, true);
      } else if (downTapped || rightTapped) {
        dropMergeMenuSelection =
          nextDropMergeSaveSlot(dropMergeMenuSelection, false);
      }
      if (dropMergeMenuSelection < dropMergeMenuFirstVisible) {
        dropMergeMenuFirstVisible = dropMergeMenuSelection;
      } else if (dropMergeMenuSelection >= dropMergeMenuFirstVisible + 4) {
        dropMergeMenuFirstVisible = dropMergeMenuSelection - 3;
      }
      if (backTapped) {
        dropMergeMenuPage = 0;
        dropMergeMenuSelection = 2;
        dropMergeMenuFirstVisible = 0;
        dropMergeMenuWaitRelease = true;
      } else if (selectTapped) {
        dropMergeStorageError =
          !loadDropMergeGame(dropMergeMenuSelection);
      }
    }
  } else if (dropMergeMenuPage == 2) {
    if (backTapped) {
      dropMergeMenuPage = 0;
      dropMergeMenuSelection = 0;
      dropMergeStorageError = false;
      dropMergeMenuWaitRelease = true;
    } else if (selectTapped) {
      saveDropMergeAndExit(true);
    }
  } else if (dropMergeMenuPage == 3) {
    if (millis() - dropMergeSaveNoticeStarted >= 1800) {
      exitDropMergeToMenu();
    }
  } else if (dropMergeMenuPage == 4) {
    if (backTapped) {
      dropMergeMenuPage = 0;
      dropMergeMenuSelection = 4;
      dropMergeStorageError = false;
      dropMergeMenuWaitRelease = true;
    } else if (selectTapped) {
      dropMergeStorageError = !deleteCurrentDropMergeGame();
      if (!dropMergeStorageError) {
        exitDropMergeToMenu();
      }
    }
  }
}

void DropMergeGame() {
  if (!dropMergeStarted) {
    startDropMergeGame();
  }

  if (dropMergeGameOver && !dropMergeOverSaveDeleted) {
    if (!deleteCurrentDropMergeGame()) {
      openDropMergeMenu();
      dropMergeStorageError = true;
    } else {
      dropMergeOverSaveDeleted = true;
    }
  }

  bool menuChordPressed = readButton(rs) == LOW && readButton(ls) == LOW;
  bool menuChordTapped = menuChordPressed && !dropMergeMenuChordWasPressed;
  dropMergeMenuChordWasPressed = menuChordPressed;
  if (menuChordTapped && !dropMergeMenuOpen) {
    openDropMergeMenu();
  }
  if (dropMergeMenuOpen) {
    handleDropMergeMenu();
    if (!dropMergeMenuOpen && dropMergeStarted) {
      dropMergeGameplayWaitRelease = true;
    }
    if (dropMergeMenuOpen) {
      drawDropMergeMenu();
    } else if (dropMergeStarted) {
      drawDropMergeGame();
    }
    return;
  }

  if (dropMergeGameplayWaitRelease) {
    bool upPressed = readSinglePlayerButton(ru, lu);
    bool downPressed = readSinglePlayerButton(rd, ld);
    bool leftPressed = readSinglePlayerButton(rl, ll);
    bool rightPressed = readSinglePlayerButton(rr, lr);
    bool selectPressed = readButton(singlePlayerSelectPin()) == LOW;
    bool backPressed = readButton(singlePlayerBackPin()) == LOW;
    dropMergeLeftWasPressed = leftPressed;
    dropMergeRightWasPressed = rightPressed;
    dropMergeDownWasPressed = downPressed;
    dropMergeSelectWasPressed = selectPressed;
    if (!upPressed && !downPressed && !leftPressed && !rightPressed &&
        !selectPressed && !backPressed) {
      dropMergeGameplayWaitRelease = false;
    }
    drawDropMergeGame();
    return;
  }

  if (dropMergeGameOver) {
    if (highScoresDirty) {
      saveSettingsToNVS();
    }
    bool selectPressed = readButton(singlePlayerSelectPin()) == LOW;
    bool selectTapped = selectPressed && !dropMergeSelectWasPressed;
    dropMergeSelectWasPressed = selectPressed;
    if (selectTapped) {
      startDropMergeGame();
      delay(200);
    } else if (readButton(singlePlayerBackPin()) == LOW) {
      dropMergeStarted = false;
      returnToMainMenu(menuDropMerge);
      delay(200);
    }
    drawDropMergeGame();
    return;
  }

  if (readButton(singlePlayerBackPin()) == LOW) {
    if (highScoresDirty) {
      saveSettingsToNVS();
    }
    dropMergeStarted = false;
    returnToMainMenu(menuDropMerge);
    delay(200);
    return;
  }

  bool leftPressed = readSinglePlayerButton(rl, ll);
  bool rightPressed = readSinglePlayerButton(rr, lr);
  bool downPressed = readSinglePlayerButton(rd, ld);
  bool selectPressed = readButton(singlePlayerSelectPin()) == LOW;
  bool leftTapped = leftPressed && !dropMergeLeftWasPressed;
  bool rightTapped = rightPressed && !dropMergeRightWasPressed;
  bool dropTapped = (downPressed && !dropMergeDownWasPressed) ||
                    (selectPressed && !dropMergeSelectWasPressed);
  dropMergeLeftWasPressed = leftPressed;
  dropMergeRightWasPressed = rightPressed;
  dropMergeDownWasPressed = downPressed;
  dropMergeSelectWasPressed = selectPressed;

  if (leftTapped && dropMergeColumn > 0) {
    dropMergeColumn--;
  } else if (rightTapped && dropMergeColumn + 1 < dropMergeSize) {
    dropMergeColumn++;
  }
  if (dropTapped) {
    dropMergeTileIntoColumn();
  }
  drawDropMergeGame();
}

const uint8_t sokobanWidth = 16;
const uint8_t sokobanHeight = 6;
const uint8_t sokobanCellSize = 8;
const uint8_t sokobanBoardX = 0;
const uint8_t sokobanBoardY = 12;
bool sokobanWalls[sokobanHeight][sokobanWidth];
bool sokobanTargets[sokobanHeight][sokobanWidth];
bool sokobanBoxes[sokobanHeight][sokobanWidth];
bool sokobanReserved[sokobanHeight][sokobanWidth];
int8_t sokobanPlayerX = 0;
int8_t sokobanPlayerY = 0;
uint16_t sokobanLevel = 1;
uint16_t sokobanMoves = 0;
bool sokobanStarted = false;
bool sokobanLevelComplete = false;
bool sokobanGameOver = false;
bool sokobanUpWasPressed = false;
bool sokobanDownWasPressed = false;
bool sokobanLeftWasPressed = false;
bool sokobanRightWasPressed = false;
bool sokobanSelectWasPressed = false;

bool sokobanLayoutAccessible() {
  bool reachable[sokobanHeight][sokobanWidth] = {};
  uint8_t queueX[sokobanWidth * sokobanHeight];
  uint8_t queueY[sokobanWidth * sokobanHeight];
  uint8_t readIndex = 0;
  uint8_t writeIndex = 0;

  reachable[sokobanPlayerY][sokobanPlayerX] = true;
  queueX[writeIndex] = sokobanPlayerX;
  queueY[writeIndex++] = sokobanPlayerY;
  const int8_t moveX[4] = { 0, 0, -1, 1 };
  const int8_t moveY[4] = { -1, 1, 0, 0 };

  while (readIndex < writeIndex) {
    uint8_t x = queueX[readIndex];
    uint8_t y = queueY[readIndex++];
    for (uint8_t direction = 0; direction < 4; direction++) {
      int nextX = x + moveX[direction];
      int nextY = y + moveY[direction];
      if (nextX < 0 || nextX >= sokobanWidth ||
          nextY < 0 || nextY >= sokobanHeight ||
          reachable[nextY][nextX] || sokobanWalls[nextY][nextX] ||
          sokobanBoxes[nextY][nextX]) {
        continue;
      }
      reachable[nextY][nextX] = true;
      queueX[writeIndex] = nextX;
      queueY[writeIndex++] = nextY;
    }
  }

  for (uint8_t y = 0; y < sokobanHeight; y++) {
    for (uint8_t x = 0; x < sokobanWidth; x++) {
      if (sokobanTargets[y][x] && !sokobanBoxes[y][x] &&
          !reachable[y][x]) {
        return false;
      }
      if (!sokobanBoxes[y][x]) {
        continue;
      }
      bool canReachBox = (x > 0 && reachable[y][x - 1]) ||
                         (x + 1 < sokobanWidth && reachable[y][x + 1]) ||
                         (y > 0 && reachable[y - 1][x]) ||
                         (y + 1 < sokobanHeight && reachable[y + 1][x]);
      if (!canReachBox) {
        return false;
      }
    }
  }
  return true;
}

void loadSokobanLevel() {
  sokobanMoves = 0;
  sokobanLevelComplete = false;
  sokobanGameOver = false;
  if (sokobanLevel > sokobanHighLevel) {
    sokobanHighLevel = sokobanLevel;
    highScoresDirty = true;
    saveSettingsToNVS();
  }
  for (uint8_t y = 0; y < sokobanHeight; y++) {
    for (uint8_t x = 0; x < sokobanWidth; x++) {
      sokobanWalls[y][x] = false;
      sokobanTargets[y][x] = false;
      sokobanBoxes[y][x] = false;
      sokobanReserved[y][x] = false;
    }
  }

  int8_t pushDirection = random(0, 2) == 0 ? -1 : 1;
  uint8_t boxCount = random(4, 6);
  uint8_t boxSpacing = boxCount == 5 ? 2 : 3;
  uint8_t maxBase = sokobanWidth - 1 - (boxCount - 1) * boxSpacing - 3;
  uint8_t base = random(1, maxBase + 1);
  uint8_t boxRow = random(1, sokobanHeight - 1);

  for (uint8_t box = 0; box < boxCount; box++) {
    uint8_t boxX = pushDirection > 0
      ? base + box * boxSpacing
      : sokobanWidth - 1 - base - box * boxSpacing;
    uint8_t distance = random(2, 4);
    uint8_t targetX = boxX + pushDirection * distance;
    uint8_t targetY;
    do {
      targetY = random(0, sokobanHeight);
    } while (targetY == boxRow ||
             abs((int)targetY - boxRow) == distance);
    int8_t goalDirection = targetY > boxRow ? 1 : -1;

    sokobanBoxes[boxRow][boxX] = true;
    sokobanTargets[targetY][targetX] = true;
    sokobanReserved[boxRow][boxX] = true;
    sokobanReserved[targetY][targetX] = true;
    for (int y = boxRow; y != targetY; y += goalDirection) {
      sokobanReserved[y][targetX] = true;
    }
  }

  sokobanPlayerX = pushDirection > 0 ? base - 1 : sokobanWidth - base;
  sokobanPlayerY = boxRow;
  sokobanReserved[boxRow][sokobanPlayerX] = true;
  for (uint8_t x = 0; x < sokobanWidth; x++) {
    sokobanReserved[boxRow][x] = true;
    for (int8_t offset = -1; offset <= 1; offset += 2) {
      int pusherRow = boxRow + offset;
      if (pusherRow >= 0 && pusherRow < sokobanHeight) {
        sokobanReserved[pusherRow][x] = true;
      }
    }
  }

  static const int8_t wallShapeOffsets[8][3][2] = {
    {{0, 0}, {1, 0}, {0, 0}},
    {{0, 0}, {0, 1}, {0, 0}},
    {{0, 0}, {1, 0}, {2, 0}},
    {{0, 0}, {0, 1}, {0, 2}},
    {{0, 0}, {1, 0}, {0, 1}},
    {{0, 0}, {1, 0}, {1, 1}},
    {{0, 0}, {0, 1}, {1, 1}},
    {{1, 0}, {0, 1}, {1, 1}}
  };
  uint8_t shapeCount = random(3, 6);
  uint8_t shapesPlaced = 0;
  for (uint8_t attempt = 0; attempt < 120 && shapesPlaced < shapeCount; attempt++) {
    uint8_t shape = random(0, 8);
    uint8_t blockCount = shape < 2 ? 2 : 3;
    uint8_t shapeX = random(0, sokobanWidth);
    uint8_t shapeY = random(0, sokobanHeight);
    uint8_t blockX[3];
    uint8_t blockY[3];
    bool canPlace = true;

    for (uint8_t block = 0; block < blockCount; block++) {
      int x = shapeX + wallShapeOffsets[shape][block][0];
      int y = shapeY + wallShapeOffsets[shape][block][1];
      if (x < 0 || x >= sokobanWidth ||
          y < 0 || y >= sokobanHeight ||
          sokobanWalls[y][x] || sokobanBoxes[y][x] ||
          sokobanTargets[y][x] ||
          sokobanReserved[y][x] ||
          (x == sokobanPlayerX && y == sokobanPlayerY)) {
        canPlace = false;
        break;
      }

      for (uint8_t adjacent = 0; adjacent < 4; adjacent++) {
        int adjacentX = x + (adjacent == 0 ? -1 : adjacent == 1 ? 1 : 0);
        int adjacentY = y + (adjacent == 2 ? -1 : adjacent == 3 ? 1 : 0);
        if (adjacentX >= 0 && adjacentX < sokobanWidth &&
            adjacentY >= 0 && adjacentY < sokobanHeight &&
            sokobanWalls[adjacentY][adjacentX]) {
          canPlace = false;
          break;
        }
      }
      if (!canPlace) {
        break;
      }
      blockX[block] = x;
      blockY[block] = y;
    }
    if (!canPlace) {
      continue;
    }

    for (uint8_t block = 0; block < blockCount; block++) {
      sokobanWalls[blockY[block]][blockX[block]] = true;
    }
    bool trapsBox = false;
    for (uint8_t boxY = 1; boxY < sokobanHeight - 1 && !trapsBox; boxY++) {
      for (uint8_t boxX = 1; boxX < sokobanWidth - 1; boxX++) {
        if (!sokobanBoxes[boxY][boxX] || sokobanTargets[boxY][boxX]) {
          continue;
        }
        bool blockedHorizontally = sokobanWalls[boxY][boxX - 1] ||
                                   sokobanWalls[boxY][boxX + 1];
        bool blockedVertically = sokobanWalls[boxY - 1][boxX] ||
                                 sokobanWalls[boxY + 1][boxX];
        if (blockedHorizontally && blockedVertically) {
          trapsBox = true;
          break;
        }
      }
    }
    if (trapsBox || !sokobanLayoutAccessible()) {
      for (uint8_t block = 0; block < blockCount; block++) {
        sokobanWalls[blockY[block]][blockX[block]] = false;
      }
    } else {
      shapesPlaced++;
    }
  }

  sokobanUpWasPressed = readSinglePlayerButton(ru, lu);
  sokobanDownWasPressed = readSinglePlayerButton(rd, ld);
  sokobanLeftWasPressed = readSinglePlayerButton(rl, ll);
  sokobanRightWasPressed = readSinglePlayerButton(rr, lr);
  sokobanSelectWasPressed = readButton(singlePlayerSelectPin()) == LOW;
}

void startSokobanGame() {
  sokobanLevel = 1;
  sokobanStarted = true;
  loadSokobanLevel();
}

bool sokobanHasDeadlockedBox() {
  for (uint8_t y = 0; y < sokobanHeight; y++) {
    for (uint8_t x = 0; x < sokobanWidth; x++) {
      if (!sokobanBoxes[y][x] || sokobanTargets[y][x]) {
        continue;
      }
      bool blockedHorizontally = x == 0 || x == sokobanWidth - 1 ||
                                 (x > 0 && sokobanWalls[y][x - 1]) ||
                                 (x + 1 < sokobanWidth && sokobanWalls[y][x + 1]);
      bool blockedVertically = y == 0 || y == sokobanHeight - 1 ||
                               (y > 0 && sokobanWalls[y - 1][x]) ||
                               (y + 1 < sokobanHeight && sokobanWalls[y + 1][x]);
      if (blockedHorizontally && blockedVertically) {
        return true;
      }
    }
  }
  return false;
}

bool sokobanIsSolved() {
  for (uint8_t y = 0; y < sokobanHeight; y++) {
    for (uint8_t x = 0; x < sokobanWidth; x++) {
      if (sokobanTargets[y][x] && !sokobanBoxes[y][x]) {
        return false;
      }
    }
  }
  return true;
}

void moveSokobanPlayer(int8_t dx, int8_t dy) {
  int8_t nextX = sokobanPlayerX + dx;
  int8_t nextY = sokobanPlayerY + dy;
  if (nextX < 0 || nextX >= sokobanWidth ||
      nextY < 0 || nextY >= sokobanHeight ||
      sokobanWalls[nextY][nextX]) {
    return;
  }

  bool pushedBox = sokobanBoxes[nextY][nextX];
  if (pushedBox) {
    int8_t boxX = nextX + dx;
    int8_t boxY = nextY + dy;
    if (boxX < 0 || boxX >= sokobanWidth ||
        boxY < 0 || boxY >= sokobanHeight ||
        sokobanWalls[boxY][boxX] || sokobanBoxes[boxY][boxX]) {
      return;
    }
    sokobanBoxes[nextY][nextX] = false;
    sokobanBoxes[boxY][boxX] = true;
  }

  sokobanPlayerX = nextX;
  sokobanPlayerY = nextY;
  if (sokobanMoves < 65535) {
    sokobanMoves++;
  }
  if (pushedBox && sokobanHasDeadlockedBox()) {
    sokobanGameOver = true;
  } else {
    sokobanLevelComplete = sokobanIsSolved();
  }
}

void drawSokobanGame() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  if (sokobanGameOver) {
    display.setCursor(23, 8);
    display.print("BOX IN CORNER");
    display.setCursor(35, 25);
    display.print("GAME OVER");
    display.setCursor(2, 53);
    display.print(leftHandedMode ? "LS=New RS=Menu" : "RS=New LS=Menu");
  } else if (sokobanLevelComplete) {
    display.setCursor(25, 8);
    display.print("PUZZLE CLEAR");
    display.setCursor(32, 25);
    display.print("PUZZLE ");
    display.print(sokobanLevel);
    display.setCursor(32, 37);
    display.print("BEST ");
    display.print(sokobanHighLevel);
    display.setCursor(2, 53);
    display.print(leftHandedMode ? "LS=New RS=Menu" : "RS=New LS=Menu");
  } else {
    display.setCursor(2, 1);
    display.print("P:");
    display.print(sokobanLevel);
    display.setCursor(44, 1);
    display.print("HI:");
    display.print(sokobanHighLevel);
    display.setCursor(91, 1);
    display.print("M:");
    display.print(sokobanMoves);

    for (uint8_t y = 0; y < sokobanHeight; y++) {
      for (uint8_t x = 0; x < sokobanWidth; x++) {
        int pixelX = sokobanBoardX + x * sokobanCellSize;
        int pixelY = sokobanBoardY + y * sokobanCellSize;
        if (sokobanWalls[y][x]) {
          display.fillRect(pixelX, pixelY, sokobanCellSize, sokobanCellSize,
                           SSD1306_WHITE);
        } else if (sokobanBoxes[y][x]) {
          display.fillRect(pixelX + 1, pixelY + 1, 6, 6, SSD1306_WHITE);
          display.drawRect(pixelX + 2, pixelY + 2, 4, 4, SSD1306_BLACK);
          if (sokobanTargets[y][x]) {
            display.drawPixel(pixelX + 3, pixelY + 3, SSD1306_WHITE);
          }
        } else if (sokobanTargets[y][x]) {
          display.drawCircle(pixelX + 4, pixelY + 4, 2, SSD1306_WHITE);
        }
      }
    }
    int playerPixelX = sokobanBoardX + sokobanPlayerX * sokobanCellSize;
    int playerPixelY = sokobanBoardY + sokobanPlayerY * sokobanCellSize;
    display.fillCircle(playerPixelX + 4, playerPixelY + 4, 3, SSD1306_WHITE);
    display.drawPixel(playerPixelX + 5, playerPixelY + 3, SSD1306_BLACK);
  }
  display.display();
}

void SokobanGame() {
  if (!sokobanStarted) {
    startSokobanGame();
  }

  if (readButton(singlePlayerBackPin()) == LOW) {
    sokobanStarted = false;
    returnToMainMenu(menuSokoban);
    delay(200);
    return;
  }

  if (sokobanGameOver) {
    bool selectPressed = readButton(singlePlayerSelectPin()) == LOW;
    bool selectTapped = selectPressed && !sokobanSelectWasPressed;
    sokobanSelectWasPressed = selectPressed;
    if (selectTapped) {
      startSokobanGame();
      delay(200);
    }
    drawSokobanGame();
    return;
  }

  if (sokobanLevelComplete) {
    bool selectPressed = readButton(singlePlayerSelectPin()) == LOW;
    bool selectTapped = selectPressed && !sokobanSelectWasPressed;
    sokobanSelectWasPressed = selectPressed;
    if (selectTapped) {
      if (sokobanLevel < 65535) {
        sokobanLevel++;
      }
      loadSokobanLevel();
      delay(200);
    }
    drawSokobanGame();
    return;
  }

  bool upPressed = readSinglePlayerButton(ru, lu);
  bool downPressed = readSinglePlayerButton(rd, ld);
  bool leftPressed = readSinglePlayerButton(rl, ll);
  bool rightPressed = readSinglePlayerButton(rr, lr);
  if (upPressed && !sokobanUpWasPressed) {
    moveSokobanPlayer(0, -1);
  } else if (downPressed && !sokobanDownWasPressed) {
    moveSokobanPlayer(0, 1);
  } else if (leftPressed && !sokobanLeftWasPressed) {
    moveSokobanPlayer(-1, 0);
  } else if (rightPressed && !sokobanRightWasPressed) {
    moveSokobanPlayer(1, 0);
  }
  sokobanUpWasPressed = upPressed;
  sokobanDownWasPressed = downPressed;
  sokobanLeftWasPressed = leftPressed;
  sokobanRightWasPressed = rightPressed;
  sokobanSelectWasPressed = readButton(singlePlayerSelectPin()) == LOW;
  drawSokobanGame();
}

const uint8_t pacmanWidth = 32;
const uint8_t pacmanHeight = 12;
const uint8_t pacmanCellSize = 8;
const uint8_t pacmanBoardY = 8;
const uint8_t pacmanViewWidth = 128 / pacmanCellSize;
const uint8_t pacmanViewHeight = (56 - pacmanBoardY) / pacmanCellSize;
const uint8_t pacmanGhostCount = 2;
const unsigned long pacmanMoveInterval = 135;
const unsigned long pacmanGhostMoveInterval = 420;
const unsigned long pacmanPowerDuration = 5000;
const char *const pacmanMaze[pacmanHeight] = {
  "################################",
  "#P..........................#..#",
  "#...#####...#######.........#..#",
  "#o..#..........#.......######.o#",
  "#...#..........#...............#",
  "#..............#...............#",
  "#...#######.....#..............#",
  "#....#....#.....#......######..#",
  "#....#....#..#######...#.......#",
  "#o#######..............#......o#",
  "#..............................#",
  "################################"
};
struct PacmanGhost {
  uint8_t x;
  uint8_t y;
  uint8_t homeX;
  uint8_t homeY;
};
bool pacmanDots[pacmanHeight][pacmanWidth];
bool pacmanPowerDots[pacmanHeight][pacmanWidth];
PacmanGhost pacmanGhosts[pacmanGhostCount];
uint8_t pacmanX = 1;
uint8_t pacmanY = 1;
uint8_t pacmanDirection = 0;
uint8_t pacmanNextDirection = 0;
uint8_t pacmanLives = 3;
uint16_t pacmanPelletsRemaining = 0;
uint32_t pacmanScore = 0;
unsigned long pacmanLastMove = 0;
unsigned long pacmanLastGhostMove = 0;
unsigned long pacmanPowerUntil = 0;
unsigned long pacmanInvulnerableUntil = 0;
bool pacmanStarted = false;
bool pacmanGameOver = false;
bool pacmanWon = false;

const int8_t pacmanDirectionX[4] = { 1, 0, -1, 0 };
const int8_t pacmanDirectionY[4] = { 0, 1, 0, -1 };

bool pacmanIsWall(int x, int y) {
  return x < 0 || x >= pacmanWidth || y < 0 || y >= pacmanHeight ||
         pacmanMaze[y][x] == '#';
}

void startPacmanGame() {
  pacmanScore = 0;
  pacmanLives = 3;
  pacmanPelletsRemaining = 0;
  pacmanX = 1;
  pacmanY = 1;
  pacmanDirection = 0;
  pacmanNextDirection = 0;
  pacmanPowerUntil = 0;
  pacmanInvulnerableUntil = 0;
  pacmanGameOver = false;
  pacmanWon = false;
  pacmanStarted = true;
  for (uint8_t y = 0; y < pacmanHeight; y++) {
    for (uint8_t x = 0; x < pacmanWidth; x++) {
      char cell = pacmanMaze[y][x];
      pacmanDots[y][x] = cell == '.' || cell == 'o';
      pacmanPowerDots[y][x] = cell == 'o';
      if (pacmanDots[y][x]) {
        pacmanPelletsRemaining++;
      }
    }
  }
  pacmanGhosts[0] = { 30, 1, 30, 1 };
  pacmanGhosts[1] = { 30, 10, 30, 10 };
  pacmanLastMove = millis();
  pacmanLastGhostMove = pacmanLastMove;
}

void updatePacmanHighScore() {
  if (pacmanScore > pacmanHighScore) {
    pacmanHighScore = pacmanScore;
    highScoresDirty = true;
  }
}

void consumePacmanPellet(unsigned long now) {
  if (!pacmanDots[pacmanY][pacmanX]) {
    return;
  }
  bool powerPellet = pacmanPowerDots[pacmanY][pacmanX];
  pacmanDots[pacmanY][pacmanX] = false;
  pacmanPelletsRemaining--;
  pacmanScore += powerPellet ? 50 : 10;
  pacmanPowerDots[pacmanY][pacmanX] = false;
  if (powerPellet) {
    pacmanPowerUntil = now + pacmanPowerDuration;
  }
  if (pacmanScore > pacmanHighScore) {
    updatePacmanHighScore();
  }
  if (pacmanPelletsRemaining == 0) {
    pacmanWon = true;
    pacmanGameOver = true;
  }
}

void drawPacmanGame() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.print("S:");
  display.print(pacmanScore);
  display.setCursor(58, 0);
  display.print("L:");
  display.print(pacmanLives);
  display.setCursor(82, 0);
  display.print("HI:");
  display.print(pacmanHighScore);

  int cameraX = (int)pacmanX - pacmanViewWidth / 2;
  int cameraY = (int)pacmanY - pacmanViewHeight / 2;
  for (uint8_t screenY = 0; screenY < pacmanViewHeight; screenY++) {
    for (uint8_t screenX = 0; screenX < pacmanViewWidth; screenX++) {
      int mapX = cameraX + screenX;
      int mapY = cameraY + screenY;
      int pixelX = screenX * pacmanCellSize;
      int pixelY = pacmanBoardY + screenY * pacmanCellSize;
      if (pacmanIsWall(mapX, mapY)) {
        if (!pacmanIsWall(mapX, mapY - 1)) {
          display.drawFastHLine(pixelX, pixelY, pacmanCellSize, SSD1306_WHITE);
        }
        if (!pacmanIsWall(mapX, mapY + 1)) {
          display.drawFastHLine(pixelX, pixelY + pacmanCellSize - 1,
                                pacmanCellSize, SSD1306_WHITE);
        }
        if (!pacmanIsWall(mapX - 1, mapY)) {
          display.drawFastVLine(pixelX, pixelY, pacmanCellSize, SSD1306_WHITE);
        }
        if (!pacmanIsWall(mapX + 1, mapY)) {
          display.drawFastVLine(pixelX + pacmanCellSize - 1, pixelY,
                                pacmanCellSize, SSD1306_WHITE);
        }
      } else if (pacmanDots[mapY][mapX]) {
        display.fillCircle(pixelX + 4, pixelY + 4,
                           pacmanPowerDots[mapY][mapX] ? 2 : 1,
                           SSD1306_WHITE);
      }
    }
  }

  bool scared = millis() < pacmanPowerUntil;
  for (uint8_t i = 0; i < pacmanGhostCount; i++) {
    int ghostScreenX = pacmanGhosts[i].x - cameraX;
    int ghostScreenY = pacmanGhosts[i].y - cameraY;
    if (ghostScreenX < 0 || ghostScreenX >= pacmanViewWidth ||
        ghostScreenY < 0 || ghostScreenY >= pacmanViewHeight) {
      continue;
    }
    int ghostX = ghostScreenX * pacmanCellSize;
    int ghostY = pacmanBoardY + ghostScreenY * pacmanCellSize;
    if (scared) {
      display.drawRoundRect(ghostX + 1, ghostY + 1, 6, 6, 2, SSD1306_WHITE);
      display.drawPixel(ghostX + 3, ghostY + 3, SSD1306_WHITE);
      display.drawPixel(ghostX + 5, ghostY + 3, SSD1306_WHITE);
    } else {
      display.fillRoundRect(ghostX + 1, ghostY + 1, 6, 6, 2, SSD1306_WHITE);
      display.drawPixel(ghostX + 3, ghostY + 3, SSD1306_BLACK);
      display.drawPixel(ghostX + 5, ghostY + 3, SSD1306_BLACK);
    }
  }

  int playerX = pacmanViewWidth / 2 * pacmanCellSize + 4;
  int playerY = pacmanBoardY + pacmanViewHeight / 2 * pacmanCellSize + 4;
  display.fillCircle(playerX, playerY, 3, SSD1306_WHITE);
  if (pacmanDirection == 0) {
    display.fillTriangle(playerX, playerY, playerX + 4, playerY - 2,
                         playerX + 4, playerY + 2, SSD1306_BLACK);
  } else if (pacmanDirection == 1) {
    display.fillTriangle(playerX, playerY, playerX - 2, playerY + 4,
                         playerX + 2, playerY + 4, SSD1306_BLACK);
  } else if (pacmanDirection == 2) {
    display.fillTriangle(playerX, playerY, playerX - 4, playerY - 2,
                         playerX - 4, playerY + 2, SSD1306_BLACK);
  } else {
    display.fillTriangle(playerX, playerY, playerX - 2, playerY - 4,
                         playerX + 2, playerY - 4, SSD1306_BLACK);
  }

  display.setCursor(2, 56);
  display.print(leftHandedMode ? "RS=Menu D-pad=Move" :
                                 "LS=Menu D-pad=Move");
  if (pacmanGameOver) {
    display.fillRect(8, 23, 112, 20, SSD1306_BLACK);
    display.drawRect(8, 23, 112, 20, SSD1306_WHITE);
    display.setCursor(pacmanWon ? 47 : 40, 26);
    display.print(pacmanWon ? "YOU WIN!" : "GAME OVER");
    display.setCursor(16, 35);
    display.print(leftHandedMode ? "LS=Retry RS=Menu" :
                                   "RS=Retry LS=Menu");
  }
  display.display();
}

uint8_t pacmanPathDirection(uint8_t ghostX, uint8_t ghostY) {
  int8_t firstDirection[pacmanHeight][pacmanWidth];
  uint8_t queueX[pacmanWidth * pacmanHeight];
  uint8_t queueY[pacmanWidth * pacmanHeight];
  for (uint8_t y = 0; y < pacmanHeight; y++) {
    for (uint8_t x = 0; x < pacmanWidth; x++) {
      firstDirection[y][x] = -1;
    }
  }

  uint16_t readIndex = 0;
  uint16_t writeIndex = 0;
  queueX[writeIndex] = ghostX;
  queueY[writeIndex++] = ghostY;
  firstDirection[ghostY][ghostX] = 4;
  while (readIndex < writeIndex) {
    uint8_t x = queueX[readIndex];
    uint8_t y = queueY[readIndex++];
    for (uint8_t direction = 0; direction < 4; direction++) {
      int nextX = x + pacmanDirectionX[direction];
      int nextY = y + pacmanDirectionY[direction];
      if (pacmanIsWall(nextX, nextY) ||
          firstDirection[nextY][nextX] >= 0) {
        continue;
      }
      firstDirection[nextY][nextX] = firstDirection[y][x] == 4
        ? direction
        : firstDirection[y][x];
      if (nextX == pacmanX && nextY == pacmanY) {
        return firstDirection[nextY][nextX];
      }
      queueX[writeIndex] = nextX;
      queueY[writeIndex++] = nextY;
    }
  }
  return 4;
}

void checkPacmanCollisions(unsigned long now) {
  for (uint8_t i = 0; i < pacmanGhostCount; i++) {
    if (pacmanX != pacmanGhosts[i].x || pacmanY != pacmanGhosts[i].y ||
        now < pacmanInvulnerableUntil) {
      continue;
    }
    if (now < pacmanPowerUntil) {
      pacmanScore += 200;
      updatePacmanHighScore();
      pacmanGhosts[i].x = pacmanGhosts[i].homeX;
      pacmanGhosts[i].y = pacmanGhosts[i].homeY;
      continue;
    }
    if (pacmanLives > 0) {
      pacmanLives--;
    }
    if (pacmanLives == 0) {
      pacmanGameOver = true;
      return;
    }
    pacmanX = 1;
    pacmanY = 1;
    pacmanDirection = 0;
    pacmanNextDirection = 0;
    for (uint8_t ghost = 0; ghost < pacmanGhostCount; ghost++) {
      pacmanGhosts[ghost].x = pacmanGhosts[ghost].homeX;
      pacmanGhosts[ghost].y = pacmanGhosts[ghost].homeY;
    }
    pacmanInvulnerableUntil = now + 1200;
    return;
  }
}

void PacmanGame() {
  if (!pacmanStarted) {
    startPacmanGame();
  }

  if (pacmanGameOver) {
    if (highScoresDirty) {
      saveSettingsToNVS();
    }
    drawPacmanGame();
    if (readButton(singlePlayerSelectPin()) == LOW) {
      startPacmanGame();
      delay(200);
    } else if (readButton(singlePlayerBackPin()) == LOW) {
      pacmanStarted = false;
      returnToMainMenu(menuPacman);
      delay(200);
    }
    return;
  }

  if (readButton(singlePlayerBackPin()) == LOW) {
    if (highScoresDirty) {
      saveSettingsToNVS();
    }
    pacmanStarted = false;
    returnToMainMenu(menuPacman);
    delay(200);
    return;
  }

  if (readSinglePlayerButton(ru, lu)) {
    pacmanNextDirection = 3;
  } else if (readSinglePlayerButton(rd, ld)) {
    pacmanNextDirection = 1;
  } else if (readSinglePlayerButton(rl, ll)) {
    pacmanNextDirection = 2;
  } else if (readSinglePlayerButton(rr, lr)) {
    pacmanNextDirection = 0;
  }

  unsigned long now = millis();
  if (now - pacmanLastMove >= pacmanMoveInterval) {
    pacmanLastMove = now;
    int nextX = pacmanX + pacmanDirectionX[pacmanNextDirection];
    int nextY = pacmanY + pacmanDirectionY[pacmanNextDirection];
    if (!pacmanIsWall(nextX, nextY)) {
      pacmanX = nextX;
      pacmanY = nextY;
      pacmanDirection = pacmanNextDirection;
    } else {
      nextX = pacmanX + pacmanDirectionX[pacmanDirection];
      nextY = pacmanY + pacmanDirectionY[pacmanDirection];
      if (!pacmanIsWall(nextX, nextY)) {
        pacmanX = nextX;
        pacmanY = nextY;
      }
    }
    consumePacmanPellet(now);
    checkPacmanCollisions(now);
  }

  if (!pacmanGameOver && now - pacmanLastGhostMove >= pacmanGhostMoveInterval) {
    pacmanLastGhostMove = now;
    for (uint8_t i = 0; i < pacmanGhostCount; i++) {
      uint8_t direction =
        pacmanPathDirection(pacmanGhosts[i].x, pacmanGhosts[i].y);
      if (direction < 4) {
        pacmanGhosts[i].x += pacmanDirectionX[direction];
        pacmanGhosts[i].y += pacmanDirectionY[direction];
      }
    }
    checkPacmanCollisions(now);
  }

  drawPacmanGame();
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
    if (highScoresDirty) {
      saveSettingsToNVS();
    }
    drawFlappyGameOver();
    if (readButton(singlePlayerSelectPin()) == LOW) {
      startFlappyGame();
      delay(200);
    }
    if (readButton(singlePlayerBackPin()) == LOW) {
      flappyStarted = false;
      flappyGameOver = false;
      returnToMainMenu(menuFlappyBird);
      delay(200);
    }
    return;
  }

  unsigned long now = millis();
  if (now - flappyLastFrame > 70) {
    flappyLastFrame = now;
    if (readSinglePlayerButton(ru, lu) && flappyBirdY > 0) {
      flappyBirdVy = -4;
    }
    flappyBirdVy += 1;
    flappyBirdY += flappyBirdVy;
    if (flappyBirdY < 0) {
      flappyBirdY = 0;
      flappyBirdVy = 0;
    }
    uint32_t pipeSpeed = 3;
    if (flappyPipesPassed > 20) {
      pipeSpeed += (flappyPipesPassed - 20 + 4) / 5;
    }
    if (pipeSpeed > 6) {
      pipeSpeed = 6;
    }
    flappyScore += pipeSpeed;
    if (flappyScore > flappyHighScore) {
      flappyHighScore = flappyScore;
      highScoresDirty = true;
    }
    for (int i = 0; i < 3; i++) {
      flappyPipes[i].x -= (int)pipeSpeed;
      if (flappyPipes[i].x < -6) {
        flappyPipes[i].x = 128;
        flappyPipes[i].gapY = random(4, 19);
        flappyPipesPassed++;
      }
      if (flappyCollides(flappyPipes[i].x, flappyPipes[i].gapY, flappyPipes[i].gapHeight)) {
        flappyGameOver = true;
      }
    }
  }
  drawFlappyGame();
}

const uint8_t snakeGridWidth = 25;
const uint8_t snakeGridHeight = 10;
const uint8_t snakeCellCount = snakeGridWidth * snakeGridHeight;
const uint8_t snakeCellSize = 5;
const int snakeBoardX = 1;
const int snakeBoardY = 0;
SnakeSegment snakeBody[snakeCellCount];
uint8_t snakeLength = 3;
uint8_t snakeDirection = 0;
uint8_t snakeNextDirection = 0;
uint8_t snakeFoodX = 0;
uint8_t snakeFoodY = 0;
bool snakeStarted = false;
bool snakeGameOver = false;
bool snakeWon = false;
bool snakeModeChosen = false;
bool snakeSinglePlayer = true;
bool snakeModeWaitRelease = true;
bool snakeModeUpWasPressed = false;
bool snakeModeDownWasPressed = false;
unsigned long snakeLastMove = 0;
unsigned long snakeReadyUntil = 0;

void drawSnakeFood(uint8_t foodX, uint8_t foodY) {
  int fx = snakeBoardX + foodX * snakeCellSize + 2;
  int fy = snakeBoardY + foodY * snakeCellSize + 2;
  if ((millis() / 220) % 2 == 0) {
    display.fillCircle(fx, fy, 2, SSD1306_WHITE);
  } else {
    display.drawCircle(fx, fy, 2, SSD1306_WHITE);
  }
}

void drawSnakeBody(const SnakeSegment body[], uint8_t length, bool hollow) {
  for (uint8_t i = 0; i < length; i++) {
    int x = snakeBoardX + body[i].x * snakeCellSize;
    int y = snakeBoardY + body[i].y * snakeCellSize;
    if (!hollow) {
      if (i == 0) {
        display.fillRect(x, y, snakeCellSize, snakeCellSize, SSD1306_WHITE);
        display.drawPixel(x + 2, y + 2, SSD1306_BLACK);
      } else {
        display.fillRect(x, y, snakeCellSize - 1, snakeCellSize - 1,
                         SSD1306_WHITE);
      }
    } else {
      if (i == 0) {
        display.drawRect(x, y, snakeCellSize, snakeCellSize, SSD1306_WHITE);
        display.drawPixel(x + 2, y + 2, SSD1306_WHITE);
      } else {
        display.drawRect(x, y, snakeCellSize - 1, snakeCellSize - 1,
                         SSD1306_WHITE);
      }
    }
  }
}

void drawSnakeReadyBanner() {
  display.fillRect(43, 19, 42, 13, SSD1306_BLACK);
  display.drawRect(43, 19, 42, 13, SSD1306_WHITE);
  display.setCursor(49, 22);
  display.print("READY");
}

void startSnake2PGame();
void Snake2PGame();

void drawSnakeModeSelect() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(34, 5);
  display.print("SNAKE MODE");
  display.setCursor(26, 22);
  display.print(snakeSinglePlayer ? "> 1 PLAYER" : "  1 PLAYER");
  display.setCursor(26, 34);
  display.print(snakeSinglePlayer ? "  2 PLAYER" : "> 2 PLAYER");
  display.setCursor(15, 53);
  display.print("UP/DOWN  RS=PLAY");
  display.display();
}

bool spawnSnakeFood() {
  uint8_t emptyCells[snakeCellCount];
  uint8_t emptyCount = 0;
  for (uint8_t cell = 0; cell < snakeCellCount; cell++) {
    uint8_t x = cell % snakeGridWidth;
    uint8_t y = cell / snakeGridWidth;
    bool occupied = false;
    for (uint8_t i = 0; i < snakeLength; i++) {
      if (snakeBody[i].x == x && snakeBody[i].y == y) {
        occupied = true;
        break;
      }
    }
    if (!occupied) {
      emptyCells[emptyCount++] = cell;
    }
  }
  if (emptyCount == 0) {
    return false;
  }
  uint8_t foodCell = emptyCells[random(0, emptyCount)];
  snakeFoodX = foodCell % snakeGridWidth;
  snakeFoodY = foodCell / snakeGridWidth;
  return true;
}

void startSnakeGame() {
  uint8_t startX = snakeGridWidth / 2;
  uint8_t startY = snakeGridHeight / 2;
  snakeLength = 3;
  snakeBody[0] = { startX, startY };
  snakeBody[1] = { (uint8_t)(startX - 1), startY };
  snakeBody[2] = { (uint8_t)(startX - 2), startY };
  snakeDirection = 0;
  snakeNextDirection = 0;
  snakeGameOver = false;
  snakeWon = false;
  snakeStarted = true;
  snakeReadyUntil = millis() + 700;
  snakeLastMove = snakeReadyUntil;
  spawnSnakeFood();
}

void drawSnakeGame() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  if (snakeGameOver) {
    const char *title = snakeWon ? "YOU WIN!" : "GAME OVER";
    int titleWidth = strlen(title) * 12;
    display.setTextSize(2);
    display.setCursor((128 - titleWidth) / 2, 6);
    display.print(title);

    display.setTextSize(1);
    display.fillRect(10, 29, 5, 5, SSD1306_WHITE);
    display.setCursor(18, 28);
    display.print("SCORE:");
    display.print(snakeLength - 3);
    display.setCursor(76, 28);
    display.print("HI:");
    display.print(snakeHighScore);
    display.setCursor(14, 54);
    display.print(leftHandedMode ? "LS=Retry  RS=Menu" : "RS=Retry  LS=Menu");
  } else {
    display.drawLine(0, 51, 127, 51, SSD1306_WHITE);
    drawSnakeBody(snakeBody, snakeLength, false);
    drawSnakeFood(snakeFoodX, snakeFoodY);
    if (millis() < snakeReadyUntil) {
      drawSnakeReadyBanner();
    }
    display.fillRect(2, 56, 5, 5, SSD1306_WHITE);
    display.setCursor(9, 55);
    display.print("S:");
    display.print(snakeLength - 3);
    display.setCursor(45, 55);
    display.print("HI:");
    display.print(snakeHighScore);
    display.setCursor(86, 55);
    display.print(leftHandedMode ? "RS=Menu" : "LS=Menu");
  }
  display.display();
}

void SnakeGame() {
  if (!snakeModeChosen) {
    bool upPressed = readButton(ru) == LOW;
    bool downPressed = readButton(rd) == LOW;
    if (snakeModeWaitRelease) {
      if (readButton(rs) == HIGH && readButton(ls) == HIGH) {
        snakeModeWaitRelease = false;
      }
      snakeModeUpWasPressed = upPressed;
      snakeModeDownWasPressed = downPressed;
      drawSnakeModeSelect();
      return;
    }

    if (upPressed && !snakeModeUpWasPressed) {
      snakeSinglePlayer = true;
    } else if (downPressed && !snakeModeDownWasPressed) {
      snakeSinglePlayer = false;
    }
    snakeModeUpWasPressed = upPressed;
    snakeModeDownWasPressed = downPressed;

    if (readButton(rs) == LOW) {
      snakeModeChosen = true;
      if (snakeSinglePlayer) {
        startSnakeGame();
      } else {
        startSnake2PGame();
      }
    } else if (readButton(ls) == LOW) {
      snakeModeWaitRelease = true;
      returnToMainMenu(menuSnake);
      return;
    } else {
      drawSnakeModeSelect();
      return;
    }
  }

  if (!snakeSinglePlayer) {
    Snake2PGame();
    return;
  }

  if (!snakeStarted) {
    startSnakeGame();
  }

  if (snakeGameOver) {
    if (highScoresDirty) {
      saveSettingsToNVS();
    }
    if (readButton(singlePlayerSelectPin()) == LOW) {
      startSnakeGame();
      delay(200);
    } else if (readButton(singlePlayerBackPin()) == LOW) {
      snakeStarted = false;
      snakeModeChosen = false;
      snakeModeWaitRelease = true;
      returnToMainMenu(menuSnake);
      delay(200);
    }
    drawSnakeGame();
    return;
  }

  if (readButton(singlePlayerBackPin()) == LOW) {
    if (highScoresDirty) {
      saveSettingsToNVS();
    }
    snakeStarted = false;
    snakeModeChosen = false;
    snakeModeWaitRelease = true;
    returnToMainMenu(menuSnake);
    delay(200);
    return;
  }

  uint8_t requestedDirection = snakeNextDirection;
  if (readSinglePlayerButton(ru, lu)) {
    requestedDirection = 3;
  } else if (readSinglePlayerButton(rd, ld)) {
    requestedDirection = 1;
  } else if (readSinglePlayerButton(rl, ll)) {
    requestedDirection = 2;
  } else if (readSinglePlayerButton(rr, lr)) {
    requestedDirection = 0;
  }
  if (requestedDirection != (snakeDirection + 2) % 4) {
    snakeNextDirection = requestedDirection;
  }

  unsigned long now = millis();
  uint16_t foodEaten = snakeLength - 3;
  unsigned long moveInterval = foodEaten >= 20 ? 120UL : 200UL - foodEaten * 4UL;
  if (now >= snakeReadyUntil && now - snakeLastMove >= moveInterval) {
    snakeLastMove = now;
    snakeDirection = snakeNextDirection;
    int nextX = snakeBody[0].x;
    int nextY = snakeBody[0].y;
    if (snakeDirection == 0) nextX++;
    if (snakeDirection == 1) nextY++;
    if (snakeDirection == 2) nextX--;
    if (snakeDirection == 3) nextY--;

    bool eating = nextX == snakeFoodX && nextY == snakeFoodY;
    if (nextX < 0 || nextX >= snakeGridWidth ||
        nextY < 0 || nextY >= snakeGridHeight) {
      snakeGameOver = true;
    } else {
      uint8_t collisionSegments = snakeLength - (eating ? 0 : 1);
      for (uint8_t i = 0; i < collisionSegments; i++) {
        if (snakeBody[i].x == nextX && snakeBody[i].y == nextY) {
          snakeGameOver = true;
          break;
        }
      }
    }

    if (!snakeGameOver) {
      if (eating) {
        snakeLength++;
        uint32_t score = snakeLength - 3;
        if (score > snakeHighScore) {
          snakeHighScore = score;
          highScoresDirty = true;
        }
      }
      for (int i = snakeLength - 1; i > 0; i--) {
        snakeBody[i] = snakeBody[i - 1];
      }
      snakeBody[0].x = nextX;
      snakeBody[0].y = nextY;
      if (eating && !spawnSnakeFood()) {
        snakeGameOver = true;
        snakeWon = true;
      }
    }
  }
  drawSnakeGame();
}

//snake 2p--------------------------------
SnakeSegment snake2PBody[2][snakeCellCount];
uint8_t snake2PLength[2] = { 3, 3 };
uint8_t snake2PDirection[2] = { 0, 2 };
uint8_t snake2PNextDirection[2] = { 0, 2 };
uint8_t snake2PFoodX = 0;
uint8_t snake2PFoodY = 0;
uint8_t snake2PWinner = 2; // 0 = P1, 1 = P2, 2 = Draw
uint8_t snake2PWins[2] = { 0, 0 };
bool snake2PStarted = false;
bool snake2PGameOver = false;
bool snake2PSelectWasPressed[2] = { false, false };
unsigned long snake2PLastMove = 0;
unsigned long snake2PReadyUntil = 0;

bool snake2PCellOccupied(uint8_t x, uint8_t y) {
  for (uint8_t p = 0; p < 2; p++) {
    for (uint8_t i = 0; i < snake2PLength[p]; i++) {
      if (snake2PBody[p][i].x == x && snake2PBody[p][i].y == y) {
        return true;
      }
    }
  }
  return false;
}

bool spawnSnake2PFood() {
  uint8_t emptyCells[snakeCellCount];
  uint8_t emptyCount = 0;
  for (uint8_t cell = 0; cell < snakeCellCount; cell++) {
    uint8_t x = cell % snakeGridWidth;
    uint8_t y = cell / snakeGridWidth;
    if (!snake2PCellOccupied(x, y)) {
      emptyCells[emptyCount++] = cell;
    }
  }
  if (emptyCount == 0) {
    return false;
  }
  uint8_t foodCell = emptyCells[random(0, emptyCount)];
  snake2PFoodX = foodCell % snakeGridWidth;
  snake2PFoodY = foodCell / snakeGridWidth;
  return true;
}

void startSnake2PGame() {
  uint8_t startY = snakeGridHeight / 2;
  snake2PLength[0] = 3;
  snake2PBody[0][0] = { 5, startY };
  snake2PBody[0][1] = { 4, startY };
  snake2PBody[0][2] = { 3, startY };
  snake2PDirection[0] = 0;
  snake2PNextDirection[0] = 0;

  snake2PLength[1] = 3;
  snake2PBody[1][0] = { (uint8_t)(snakeGridWidth - 6), startY };
  snake2PBody[1][1] = { (uint8_t)(snakeGridWidth - 5), startY };
  snake2PBody[1][2] = { (uint8_t)(snakeGridWidth - 4), startY };
  snake2PDirection[1] = 2;
  snake2PNextDirection[1] = 2;

  snake2PWinner = 2;
  snake2PGameOver = false;
  snake2PStarted = true;
  snake2PSelectWasPressed[0] = readButton(ls) == LOW;
  snake2PSelectWasPressed[1] = readButton(rs) == LOW;
  snake2PReadyUntil = millis() + 700;
  snake2PLastMove = snake2PReadyUntil;
  spawnSnake2PFood();
}

void updateSnake2PDirection(uint8_t player, uint8_t upPin, uint8_t downPin,
                            uint8_t leftPin, uint8_t rightPin) {
  uint8_t requested = snake2PNextDirection[player];
  if (readButton(upPin) == LOW) {
    requested = 3;
  } else if (readButton(downPin) == LOW) {
    requested = 1;
  } else if (readButton(leftPin) == LOW) {
    requested = 2;
  } else if (readButton(rightPin) == LOW) {
    requested = 0;
  }
  if (requested != (snake2PDirection[player] + 2) % 4) {
    snake2PNextDirection[player] = requested;
  }
}

void drawSnake2PGame() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  if (snake2PGameOver) {
    const char *title = snake2PWinner == 0
      ? "P1 WINS!"
      : snake2PWinner == 1 ? "P2 WINS!" : "DRAW!";
    int titleWidth = strlen(title) * 12;
    display.setTextSize(2);
    display.setCursor((128 - titleWidth) / 2, 6);
    display.print(title);

    display.setTextSize(1);
    display.fillRect(10, 29, 5, 5, SSD1306_WHITE);
    display.setCursor(18, 28);
    display.print("P1:");
    display.print(snake2PLength[0] - 3);

    display.drawRect(70, 29, 5, 5, SSD1306_WHITE);
    display.setCursor(78, 28);
    display.print("P2:");
    display.print(snake2PLength[1] - 3);

    display.setCursor(34, 40);
    display.print("WINS ");
    display.print(snake2PWins[0]);
    display.print("-");
    display.print(snake2PWins[1]);

    display.setCursor(14, 54);
    display.print("RS=Retry  LS=Menu");
  } else {
    display.drawLine(0, 51, 127, 51, SSD1306_WHITE);
    drawSnakeBody(snake2PBody[0], snake2PLength[0], false);
    drawSnakeBody(snake2PBody[1], snake2PLength[1], true);
    drawSnakeFood(snake2PFoodX, snake2PFoodY);

    if (millis() < snake2PReadyUntil) {
      drawSnakeReadyBanner();
    }

    display.fillRect(2, 56, 5, 5, SSD1306_WHITE);
    display.setCursor(9, 55);
    display.print("P1:");
    display.print(snake2PLength[0] - 3);

    display.drawRect(45, 56, 5, 5, SSD1306_WHITE);
    display.setCursor(52, 55);
    display.print("P2:");
    display.print(snake2PLength[1] - 3);

    display.setCursor(92, 55);
    display.print("LS+RS");
  }
  display.display();
}

void Snake2PGame() {
  if (!snake2PStarted) {
    startSnake2PGame();
    drawSnake2PGame();
    return;
  }

  bool selectPressed[2] = {
    readButton(ls) == LOW,
    readButton(rs) == LOW
  };
  bool selectTapped[2] = {
    selectPressed[0] && !snake2PSelectWasPressed[0],
    selectPressed[1] && !snake2PSelectWasPressed[1]
  };
  snake2PSelectWasPressed[0] = selectPressed[0];
  snake2PSelectWasPressed[1] = selectPressed[1];

  if (snake2PGameOver) {
    if (selectTapped[1] && !selectPressed[0]) {
      startSnake2PGame();
    } else if (selectTapped[0] && !selectPressed[1]) {
      snake2PStarted = false;
      snake2PWins[0] = 0;
      snake2PWins[1] = 0;
      snakeModeChosen = false;
      snakeModeWaitRelease = true;
      returnToMainMenu(menuSnake);
    }
    drawSnake2PGame();
    return;
  }

  if (selectPressed[0] && selectPressed[1]) {
    snake2PStarted = false;
    snake2PWins[0] = 0;
    snake2PWins[1] = 0;
    snakeModeChosen = false;
    snakeModeWaitRelease = true;
    returnToMainMenu(menuSnake);
    return;
  }

  updateSnake2PDirection(0, lu, ld, ll, lr);
  updateSnake2PDirection(1, ru, rd, rl, rr);

  unsigned long now = millis();
  uint16_t foodEaten = (snake2PLength[0] - 3) + (snake2PLength[1] - 3);
  unsigned long moveInterval = foodEaten >= 20 ? 120UL : 200UL - foodEaten * 4UL;
  if (now >= snake2PReadyUntil && now - snake2PLastMove >= moveInterval) {
    snake2PLastMove = now;
    int nextX[2];
    int nextY[2];
    bool eating[2];
    bool dead[2] = { false, false };

    for (uint8_t p = 0; p < 2; p++) {
      snake2PDirection[p] = snake2PNextDirection[p];
      nextX[p] = snake2PBody[p][0].x;
      nextY[p] = snake2PBody[p][0].y;
      if (snake2PDirection[p] == 0) nextX[p]++;
      if (snake2PDirection[p] == 1) nextY[p]++;
      if (snake2PDirection[p] == 2) nextX[p]--;
      if (snake2PDirection[p] == 3) nextY[p]--;
      eating[p] = nextX[p] == snake2PFoodX && nextY[p] == snake2PFoodY;
      if (nextX[p] < 0 || nextX[p] >= snakeGridWidth ||
          nextY[p] < 0 || nextY[p] >= snakeGridHeight) {
        dead[p] = true;
      }
    }

    if (nextX[0] == nextX[1] && nextY[0] == nextY[1]) {
      dead[0] = true;
      dead[1] = true;
    } else if (nextX[0] == snake2PBody[1][0].x &&
               nextY[0] == snake2PBody[1][0].y &&
               nextX[1] == snake2PBody[0][0].x &&
               nextY[1] == snake2PBody[0][0].y) {
      dead[0] = true;
      dead[1] = true;
    }

    for (uint8_t p = 0; p < 2; p++) {
      if (dead[p]) continue;
      for (uint8_t other = 0; other < 2 && !dead[p]; other++) {
        uint8_t limit = snake2PLength[other] - (eating[other] ? 0 : 1);
        for (uint8_t i = 0; i < limit; i++) {
          if (snake2PBody[other][i].x == nextX[p] &&
              snake2PBody[other][i].y == nextY[p]) {
            dead[p] = true;
            break;
          }
        }
      }
    }

    if (dead[0] || dead[1]) {
      snake2PGameOver = true;
      if (dead[0] && dead[1]) {
        snake2PWinner = 2;
      } else if (dead[0]) {
        snake2PWinner = 1;
        snake2PWins[1]++;
      } else {
        snake2PWinner = 0;
        snake2PWins[0]++;
      }
    } else {
      bool anyAte = false;
      for (uint8_t p = 0; p < 2; p++) {
        if (eating[p]) {
          snake2PLength[p]++;
          anyAte = true;
        }
        for (int i = snake2PLength[p] - 1; i > 0; i--) {
          snake2PBody[p][i] = snake2PBody[p][i - 1];
        }
        snake2PBody[p][0].x = nextX[p];
        snake2PBody[p][0].y = nextY[p];
      }
      if (anyAte && !spawnSnake2PFood()) {
        snake2PGameOver = true;
        if (snake2PLength[0] > snake2PLength[1]) {
          snake2PWinner = 0;
          snake2PWins[0]++;
        } else if (snake2PLength[1] > snake2PLength[0]) {
          snake2PWinner = 1;
          snake2PWins[1]++;
        } else {
          snake2PWinner = 2;
        }
      }
    }
  }
  drawSnake2PGame();
}

const uint8_t asteroidsMaxCount = 3;
const uint8_t asteroidsMaxBullets = 6;
struct AsteroidsObject {
  float x;
  float y;
  float vx;
  float vy;
  float radius;
  float angle;
  float spin;
  uint8_t size;
  uint8_t shapeSeed;
  bool active;
};
struct AsteroidsBullet {
  float x;
  float y;
  float vx;
  float vy;
  bool active;
};

AsteroidsObject asteroidsObjects[asteroidsMaxCount];
AsteroidsBullet asteroidsBullets[asteroidsMaxBullets];
float asteroidsShipX = 64.0f;
float asteroidsShipY = 32.0f;
float asteroidsShipVx = 0.0f;
float asteroidsShipVy = 0.0f;
float asteroidsShipAngle = -PI / 2.0f;
uint32_t asteroidsScore = 0;
uint8_t asteroidsLives = 3;
uint8_t asteroidsWave = 1;
bool asteroidsStarted = false;
bool asteroidsGameOver = false;
bool asteroidsShipActive = true;
bool asteroidsThrusting = false;
bool asteroidsShootWasPressed = false;
bool asteroidsExplosionActive = false;
float asteroidsExplosionX = 64.0f;
float asteroidsExplosionY = 36.0f;
unsigned long asteroidsExplosionStartedAt = 0;
unsigned long asteroidsLastFrame = 0;
unsigned long asteroidsLastShot = 0;
unsigned long asteroidsInvulnerableUntil = 0;
unsigned long asteroidsRespawnAt = 0;
unsigned long asteroidsLastHyperspace = 0;
unsigned long asteroidsStartedAt = 0;

float asteroidsSpeedMultiplier(unsigned long now) {
  float waveBonus = (asteroidsWave > 1 ? asteroidsWave - 1 : 0) * 0.12f;
  float timeBonus = (now - asteroidsStartedAt) / 30000.0f * 0.05f;
  float multiplier = 1.0f + waveBonus + timeBonus;
  if (multiplier > 2.5f) multiplier = 2.5f;
  return multiplier;
}

void wrapAsteroidsObject(float &x, float &y) {
  if (x < 0.0f) x += 128.0f;
  if (x >= 128.0f) x -= 128.0f;
  if (y < 8.0f) y += 56.0f;
  if (y >= 64.0f) y -= 56.0f;
}

void spawnAsteroid(int index, float x, float y, uint8_t size) {
  float heading = random(0, 628) / 100.0f;
  float speed = size == 2 ? random(10, 20) : random(15, 26);
  asteroidsObjects[index].x = x;
  asteroidsObjects[index].y = y;
  asteroidsObjects[index].vx = cos(heading) * speed / 35.0f;
  asteroidsObjects[index].vy = sin(heading) * speed / 35.0f;
  asteroidsObjects[index].radius = size == 2 ? 4.5f : 3.0f;
  asteroidsObjects[index].angle = random(0, 628) / 100.0f;
  asteroidsObjects[index].spin = (random(0, 2) ? 0.025f : -0.025f);
  asteroidsObjects[index].size = size;
  asteroidsObjects[index].shapeSeed = random(0, 256);
  asteroidsObjects[index].active = true;
}

void spawnSideAsteroid(int index, bool fromLeft) {
  asteroidsObjects[index].x = fromLeft ? 3.0f : 124.0f;
  asteroidsObjects[index].y = random(12, 60);
  asteroidsObjects[index].vx = fromLeft ? random(15, 25) / 35.0f
                                       : -random(15, 25) / 35.0f;
  asteroidsObjects[index].vy = (random(0, 2) ? 1.0f : -1.0f) *
                               random(6, 12) / 35.0f;
  asteroidsObjects[index].radius = 2.0f;
  asteroidsObjects[index].angle = random(0, 628) / 100.0f;
  asteroidsObjects[index].spin = (random(0, 2) ? 0.035f : -0.035f);
  asteroidsObjects[index].size = 0;
  asteroidsObjects[index].shapeSeed = random(0, 256);
  asteroidsObjects[index].active = true;
}

void respawnAsteroidsShip() {
  asteroidsShipX = 64.0f;
  asteroidsShipY = 36.0f;
  asteroidsShipVx = 0.0f;
  asteroidsShipVy = 0.0f;
  asteroidsShipAngle = -PI / 2.0f;
  asteroidsShipActive = true;
  asteroidsInvulnerableUntil = millis() + 1800;
}

void startAsteroidsWave() {
  for (uint8_t i = 0; i < asteroidsMaxCount; i++) {
    asteroidsObjects[i].active = false;
  }
  uint8_t count = asteroidsWave + 1;
  if (count > asteroidsMaxCount - 2) count = asteroidsMaxCount - 2;
  for (uint8_t i = 0; i < count; i++) {
    float x;
    float y;
    do {
      x = random(8, 120);
      y = random(10, 62);
    } while (abs(x - 64.0f) < 28.0f && abs(y - 36.0f) < 22.0f);
    spawnAsteroid(i, x, y, 2);
  }
  spawnSideAsteroid(count, true);
  if (count + 1 < asteroidsMaxCount) {
    spawnSideAsteroid(count + 1, false);
  }
}

void startAsteroidsGame() {
  asteroidsScore = 0;
  asteroidsLives = 3;
  asteroidsWave = 1;
  asteroidsGameOver = false;
  asteroidsStarted = true;
  asteroidsShootWasPressed = readButton(singlePlayerSelectPin()) == LOW;
  asteroidsExplosionActive = false;
  asteroidsStartedAt = millis();
  for (uint8_t i = 0; i < asteroidsMaxBullets; i++) {
    asteroidsBullets[i].active = false;
  }
  respawnAsteroidsShip();
  startAsteroidsWave();
  asteroidsLastFrame = millis();
  asteroidsLastShot = millis();
  asteroidsLastHyperspace = millis();
}

void drawAsteroid(float asteroidX, float asteroidY, float asteroidRadius,
                  float asteroidAngle, uint8_t asteroidShapeSeed) {
  int previousX = 0;
  int previousY = 0;
  for (uint8_t i = 0; i <= 8; i++) {
    uint8_t point = i % 8;
    float theta = asteroidAngle + point * 2.0f * PI / 8.0f;
    int variation = ((asteroidShapeSeed + point * 37) % 3) - 1;
    float r = asteroidRadius + variation;
    int px = (int)(asteroidX + cos(theta) * r);
    int py = (int)(asteroidY + sin(theta) * r);
    if (i > 0) {
      display.drawLine(previousX, previousY, px, py, SSD1306_WHITE);
    }
    previousX = px;
    previousY = py;
  }
}

const uint8_t asteroidsExplosionSmall[] PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x01, 0x80, 0x01, 0x90,
  0x07, 0xE0, 0x1F, 0xF8, 0x1F, 0xF8, 0x07, 0xE0,
  0x01, 0x80, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00
};
const uint8_t asteroidsExplosionSmallMedium[] PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x18, 0x00, 0x00, 0x3C, 0x00, 0x00,
  0x3D, 0xC0, 0x01, 0xFF, 0x80, 0x00, 0xFF, 0x00,
  0x0F, 0xFF, 0xF0, 0x0F, 0xFF, 0xF0, 0x00, 0xFF,
  0x00, 0x01, 0xFF, 0x80, 0x00, 0x3C, 0x80, 0x00,
  0x3C, 0x00, 0x00, 0x18, 0x00, 0x00, 0x18, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};
const uint8_t asteroidsExplosionMedium[] PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x80, 0x00,
  0x00, 0x01, 0x80, 0x00, 0x00, 0x03, 0xC0, 0x00,
  0x00, 0x03, 0xC0, 0x00, 0x00, 0x63, 0xCE, 0x00,
  0x00, 0x3F, 0xFE, 0x00, 0x00, 0x3F, 0xFC, 0x00,
  0x00, 0xFF, 0xFF, 0x00, 0x07, 0xFF, 0xFF, 0xE0,
  0x07, 0xFF, 0xFF, 0xE0, 0x00, 0xFF, 0xFF, 0x00,
  0x00, 0x3F, 0xFC, 0x00, 0x00, 0x3F, 0xFE, 0x00,
  0x00, 0x07, 0xEE, 0x00, 0x00, 0x07, 0xE0, 0x00,
  0x00, 0x03, 0xC0, 0x00, 0x00, 0x03, 0xC0, 0x00,
  0x00, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};
const uint8_t asteroidsExplosionLargeMedium[] PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0x00,
  0x00, 0x00, 0x00, 0x3C, 0x00, 0x00, 0x00, 0x00,
  0x3C, 0x00, 0x00, 0x00, 0x00, 0x7E, 0x00, 0x00,
  0x00, 0x00, 0x7E, 0x00, 0x00, 0x00, 0x0E, 0x7E,
  0x78, 0x00, 0x00, 0x0F, 0xFF, 0xF8, 0x00, 0x00,
  0x0F, 0xFF, 0xF0, 0x00, 0x00, 0x07, 0xFF, 0xE0,
  0x00, 0x00, 0x7F, 0xFF, 0xFF, 0x00, 0x03, 0xFF,
  0xFF, 0xFF, 0xC0, 0x03, 0xFF, 0xFF, 0xFF, 0xC0,
  0x00, 0x7F, 0xFF, 0xFF, 0x00, 0x00, 0x07, 0xFF,
  0xE0, 0x00, 0x00, 0x07, 0xFF, 0xF0, 0x00, 0x00,
  0x0F, 0xFF, 0xF0, 0x00, 0x00, 0x08, 0x7E, 0x78,
  0x00, 0x00, 0x00, 0x7E, 0x00, 0x00, 0x00, 0x00,
  0x7E, 0x00, 0x00, 0x00, 0x00, 0x7E, 0x00, 0x00,
  0x00, 0x00, 0x3C, 0x00, 0x00, 0x00, 0x00, 0x18,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};
const uint8_t asteroidsExplosionLarge[] PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x0F, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0F, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x1F, 0x80, 0x00, 0x00,
  0x00, 0x00, 0x1F, 0x80, 0x00, 0x00, 0x00, 0x00,
  0x1F, 0x87, 0x00, 0x00, 0x00, 0x07, 0x9F, 0xBF,
  0x00, 0x00, 0x00, 0x07, 0xFF, 0xFE, 0x00, 0x00,
  0x00, 0x03, 0xFF, 0xFE, 0x00, 0x00, 0x00, 0x03,
  0xFF, 0xF8, 0x00, 0x00, 0x00, 0x7F, 0xFF, 0xFF,
  0xE0, 0x00, 0x01, 0xFF, 0xFF, 0xFF, 0xFC, 0x00,
  0x01, 0xFF, 0xFF, 0xFF, 0xFC, 0x00, 0x00, 0x7F,
  0xFF, 0xFF, 0xE0, 0x00, 0x00, 0x01, 0xFF, 0xFC,
  0x00, 0x00, 0x00, 0x03, 0xFF, 0xFC, 0x00, 0x00,
  0x00, 0x03, 0xFF, 0xFE, 0x00, 0x00, 0x00, 0x07,
  0x9F, 0x9E, 0x00, 0x00, 0x00, 0x00, 0x3F, 0xC1,
  0x00, 0x00, 0x00, 0x00, 0x3F, 0xC0, 0x00, 0x00,
  0x00, 0x00, 0x1F, 0x80, 0x00, 0x00, 0x00, 0x00,
  0x1F, 0x80, 0x00, 0x00, 0x00, 0x00, 0x0F, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x06, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};
const uint8_t asteroidsExplosionFinal[] PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x01, 0x80, 0x00, 0x00, 0x00, 0x00, 0x03, 0xC0,
  0x00, 0x00, 0x00, 0x00, 0x07, 0xE0, 0x00, 0x00,
  0x00, 0x00, 0x07, 0xE0, 0x00, 0x00, 0x00, 0x00,
  0x07, 0xE0, 0x00, 0x00, 0x00, 0x00, 0x0F, 0xF0,
  0x60, 0x00, 0x00, 0x03, 0xCF, 0xF7, 0xE0, 0x00,
  0x00, 0x03, 0xFF, 0xEF, 0xC0, 0x00, 0x00, 0x01,
  0xFF, 0xFF, 0xC0, 0x00, 0x00, 0x01, 0xFF, 0xFF,
  0x80, 0x00, 0x00, 0x06, 0xFF, 0xFF, 0x40, 0x00,
  0x00, 0x3F, 0xFF, 0xFF, 0xFE, 0x00, 0x01, 0xFF,
  0xFF, 0xFF, 0xFF, 0xC0, 0x01, 0xFF, 0xFF, 0xFF,
  0xFF, 0xC0, 0x00, 0x3F, 0xFF, 0xFF, 0xFE, 0x00,
  0x00, 0x06, 0xFF, 0xFF, 0x40, 0x00, 0x00, 0x00,
  0xFF, 0xFF, 0x80, 0x00, 0x00, 0x01, 0xFF, 0xFF,
  0xC0, 0x00, 0x00, 0x01, 0xF7, 0xEF, 0xC0, 0x00,
  0x00, 0x01, 0x0F, 0xF3, 0xC0, 0x00, 0x00, 0x00,
  0x0F, 0xF0, 0x00, 0x00, 0x00, 0x00, 0x0F, 0xF0,
  0x00, 0x00, 0x00, 0x00, 0x0F, 0xF0, 0x00, 0x00,
  0x00, 0x00, 0x07, 0xE0, 0x00, 0x00, 0x00, 0x00,
  0x03, 0xC0, 0x00, 0x00, 0x00, 0x00, 0x03, 0xC0,
  0x00, 0x00, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

void drawAsteroidsGame() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  if (asteroidsGameOver) {
    display.setCursor(28, 4);
    display.print("GAME OVER");
    display.setCursor(10, 20);
    display.print("SCORE:");
    display.print(asteroidsScore);
    display.setCursor(72, 20);
    display.print("HI:");
    display.print(asteroidsHighScore);
    display.setCursor(2, 53);
    display.print(leftHandedMode ? "LS=Retry RS=Menu" : "RS=Retry LS=Menu");
  } else {
    display.setCursor(2, 0);
    display.print("S:");
    display.print(asteroidsScore);
    display.setCursor(70, 0);
    display.print("L:");
    display.print(asteroidsLives);
    display.setCursor(96, 0);
    display.print("W:");
    display.print(asteroidsWave);

    for (uint8_t i = 0; i < asteroidsMaxCount; i++) {
      if (asteroidsObjects[i].active) {
        drawAsteroid(asteroidsObjects[i].x, asteroidsObjects[i].y,
                     asteroidsObjects[i].radius, asteroidsObjects[i].angle,
                     asteroidsObjects[i].shapeSeed);
      }
    }
    for (uint8_t i = 0; i < asteroidsMaxBullets; i++) {
      if (asteroidsBullets[i].active) {
        display.drawPixel((int)asteroidsBullets[i].x, (int)asteroidsBullets[i].y, SSD1306_WHITE);
      }
    }

    if (asteroidsShipActive && millis() >= asteroidsInvulnerableUntil ||
        asteroidsShipActive && (millis() / 100) % 2 == 0) {
      float noseX = asteroidsShipX + cos(asteroidsShipAngle) * 3.5f;
      float noseY = asteroidsShipY + sin(asteroidsShipAngle) * 3.5f;
      float leftX = asteroidsShipX + cos(asteroidsShipAngle + 2.55f) * 3.5f;
      float leftY = asteroidsShipY + sin(asteroidsShipAngle + 2.55f) * 3.5f;
      float rightX = asteroidsShipX + cos(asteroidsShipAngle - 2.55f) * 3.5f;
      float rightY = asteroidsShipY + sin(asteroidsShipAngle - 2.55f) * 3.5f;
      display.drawTriangle((int)noseX, (int)noseY, (int)leftX, (int)leftY,
                           (int)rightX, (int)rightY, SSD1306_WHITE);
      if (asteroidsThrusting) {
        display.drawPixel((int)(asteroidsShipX - cos(asteroidsShipAngle) * 4),
                          (int)(asteroidsShipY - sin(asteroidsShipAngle) * 4),
                          SSD1306_WHITE);
      }
    }
  }
  if (asteroidsExplosionActive) {
    unsigned long elapsed = millis() - asteroidsExplosionStartedAt;
    if (elapsed < 840) {
      const uint8_t *bitmap;
      uint8_t width;
      uint8_t height;
      if (elapsed < 140) {
        bitmap = asteroidsExplosionSmall;
        width = 16;
        height = 12;
      } else if (elapsed < 280) {
        bitmap = asteroidsExplosionSmallMedium;
        width = 24;
        height = 18;
      } else if (elapsed < 420) {
        bitmap = asteroidsExplosionMedium;
        width = 32;
        height = 24;
      } else if (elapsed < 560) {
        bitmap = asteroidsExplosionLargeMedium;
        width = 40;
        height = 30;
      } else if (elapsed < 700) {
        bitmap = asteroidsExplosionLarge;
        width = 44;
        height = 32;
      } else {
        bitmap = asteroidsExplosionFinal;
        width = 48;
        height = 36;
      }
      display.drawBitmap((int)asteroidsExplosionX - width / 2,
                         (int)asteroidsExplosionY - height / 2,
                         bitmap, width, height, SSD1306_WHITE);
    } else if (elapsed < 1000) {
      display.fillScreen(SSD1306_WHITE);
    } else {
      asteroidsExplosionActive = false;
    }
  }
  display.display();
}

void AsteroidsGame() {
  if (!asteroidsStarted) {
    startAsteroidsGame();
  }

  if (asteroidsGameOver) {
    if (highScoresDirty) {
      saveSettingsToNVS();
    }
    if (readButton(singlePlayerSelectPin()) == LOW) {
      startAsteroidsGame();
      delay(200);
    } else if (readButton(singlePlayerBackPin()) == LOW) {
      asteroidsStarted = false;
      returnToMainMenu(menuAsteroids);
      delay(200);
    }
    drawAsteroidsGame();
    return;
  }

  if (readButton(singlePlayerBackPin()) == LOW) {
    if (highScoresDirty) {
      saveSettingsToNVS();
    }
    asteroidsStarted = false;
    returnToMainMenu(menuAsteroids);
    delay(200);
    return;
  }

  unsigned long now = millis();
  bool rotatingLeft = readSinglePlayerButton(rl, ll);
  bool rotatingRight = readSinglePlayerButton(rr, lr);
  asteroidsThrusting = readButton(ru) == LOW;

  if (now - asteroidsLastFrame >= 30) {
    float dt = (now - asteroidsLastFrame) / 100.0f;
    float cameraDx = 0.0f;
    float cameraDy = 0.0f;
    asteroidsLastFrame = now;

    if (rotatingLeft) asteroidsShipAngle -= 0.12f * dt * 3.0f;
    if (rotatingRight) asteroidsShipAngle += 0.12f * dt * 3.0f;
    if (asteroidsThrusting && asteroidsShipActive) {
      asteroidsShipVx += cos(asteroidsShipAngle) * 0.12f * dt * 3.0f;
      asteroidsShipVy += sin(asteroidsShipAngle) * 0.12f * dt * 3.0f;
    }
    if (asteroidsShipVx > 1.4f) asteroidsShipVx = 1.4f;
    if (asteroidsShipVx < -1.4f) asteroidsShipVx = -1.4f;
    if (asteroidsShipVy > 1.4f) asteroidsShipVy = 1.4f;
    if (asteroidsShipVy < -1.4f) asteroidsShipVy = -1.4f;
    asteroidsShipVx *= 0.96f;
    asteroidsShipVy *= 0.96f;
    if (asteroidsShipActive) {
      cameraDx = asteroidsShipVx;
      cameraDy = asteroidsShipVy;
    } else if (now >= asteroidsRespawnAt) {
      respawnAsteroidsShip();
    }

    if (readButton(rd) == LOW && now - asteroidsLastHyperspace >= 1500 &&
        asteroidsShipActive) {
      asteroidsLastHyperspace = now;
      float warpX = random(-55, 56);
      float warpY = random(-24, 25);
      for (uint8_t i = 0; i < asteroidsMaxCount; i++) {
        if (asteroidsObjects[i].active) {
          asteroidsObjects[i].x -= warpX;
          asteroidsObjects[i].y -= warpY;
          wrapAsteroidsObject(asteroidsObjects[i].x, asteroidsObjects[i].y);
        }
      }
      for (uint8_t i = 0; i < asteroidsMaxBullets; i++) {
        if (asteroidsBullets[i].active) {
          asteroidsBullets[i].x -= warpX;
          asteroidsBullets[i].y -= warpY;
          wrapAsteroidsObject(asteroidsBullets[i].x, asteroidsBullets[i].y);
        }
      }
      asteroidsShipVx = 0.0f;
      asteroidsShipVy = 0.0f;
      cameraDx = 0.0f;
      cameraDy = 0.0f;
    }

    float asteroidSpeed = asteroidsSpeedMultiplier(now);
    for (uint8_t i = 0; i < asteroidsMaxCount; i++) {
      if (asteroidsObjects[i].active) {
        asteroidsObjects[i].x += asteroidsObjects[i].vx * asteroidSpeed - cameraDx;
        asteroidsObjects[i].y += asteroidsObjects[i].vy * asteroidSpeed - cameraDy;
        asteroidsObjects[i].angle += asteroidsObjects[i].spin;
        wrapAsteroidsObject(asteroidsObjects[i].x, asteroidsObjects[i].y);
      }
    }

    for (uint8_t i = 0; i < asteroidsMaxBullets; i++) {
      if (asteroidsBullets[i].active) {
        asteroidsBullets[i].x += asteroidsBullets[i].vx - cameraDx;
        asteroidsBullets[i].y += asteroidsBullets[i].vy - cameraDy;
        if (asteroidsBullets[i].x < 0.0f || asteroidsBullets[i].x >= 128.0f ||
            asteroidsBullets[i].y < 8.0f || asteroidsBullets[i].y >= 64.0f) {
          asteroidsBullets[i].active = false;
        }
      }
    }

    for (uint8_t b = 0; b < asteroidsMaxBullets; b++) {
      if (!asteroidsBullets[b].active) continue;
      for (uint8_t a = 0; a < asteroidsMaxCount; a++) {
        if (!asteroidsObjects[a].active) continue;
        float dx = asteroidsBullets[b].x - asteroidsObjects[a].x;
        float dy = asteroidsBullets[b].y - asteroidsObjects[a].y;
        float hitRadius = asteroidsObjects[a].radius + 1.5f;
        if (dx * dx + dy * dy < hitRadius * hitRadius) {
          asteroidsBullets[b].active = false;
          uint8_t oldSize = asteroidsObjects[a].size;
          float oldX = asteroidsObjects[a].x;
          float oldY = asteroidsObjects[a].y;
          asteroidsObjects[a].active = false;
          asteroidsScore += oldSize == 2 ? 20 : 50;
          if (oldSize == 2) {
            int slots = 0;
            for (uint8_t i = 0; i < asteroidsMaxCount && slots < 2; i++) {
              if (!asteroidsObjects[i].active) {
                spawnAsteroid(i, oldX, oldY, 1);
                slots++;
              }
            }
          }
          if (asteroidsScore > asteroidsHighScore) {
            asteroidsHighScore = asteroidsScore;
            highScoresDirty = true;
          }
          break;
        }
      }
    }

    if (asteroidsShipActive && now >= asteroidsInvulnerableUntil) {
      for (uint8_t i = 0; i < asteroidsMaxCount; i++) {
        if (!asteroidsObjects[i].active) continue;
        float dx = asteroidsShipX - asteroidsObjects[i].x;
        float dy = asteroidsShipY - asteroidsObjects[i].y;
        if (dx * dx + dy * dy < (asteroidsObjects[i].radius + 2.0f) *
                                (asteroidsObjects[i].radius + 2.0f)) {
          asteroidsObjects[i].active = false;
          asteroidsShipActive = false;
          asteroidsExplosionX = asteroidsShipX;
          asteroidsExplosionY = asteroidsShipY;
          asteroidsExplosionStartedAt = now;
          asteroidsExplosionActive = true;
          if (asteroidsLives > 0) asteroidsLives--;
          if (asteroidsLives == 0) {
            asteroidsGameOver = true;
          } else {
            asteroidsRespawnAt = now + 1400;
          }
          break;
        }
      }
    }

    bool anyAsteroids = false;
    for (uint8_t i = 0; i < asteroidsMaxCount; i++) {
      if (asteroidsObjects[i].active) {
        anyAsteroids = true;
        break;
      }
    }
    if (!anyAsteroids && !asteroidsGameOver) {
      asteroidsWave++;
      asteroidsScore += 100;
      if (asteroidsScore > asteroidsHighScore) {
        asteroidsHighScore = asteroidsScore;
        highScoresDirty = true;
      }
      startAsteroidsWave();
    }
  }

  bool shootPressed = readButton(singlePlayerSelectPin()) == LOW;
  if (shootPressed && !asteroidsShootWasPressed &&
      asteroidsShipActive && now - asteroidsLastShot >= 180) {
    int slot = -1;
    for (uint8_t i = 0; i < asteroidsMaxBullets; i++) {
      if (!asteroidsBullets[i].active) {
        slot = i;
        break;
      }
    }
    if (slot >= 0) {
      asteroidsBullets[slot].x = asteroidsShipX + cos(asteroidsShipAngle) * 4.5f;
      asteroidsBullets[slot].y = asteroidsShipY + sin(asteroidsShipAngle) * 4.5f;
      asteroidsBullets[slot].vx = cos(asteroidsShipAngle) * 3.2f + asteroidsShipVx;
      asteroidsBullets[slot].vy = sin(asteroidsShipAngle) * 3.2f + asteroidsShipVy;
      asteroidsBullets[slot].active = true;
      asteroidsLastShot = now;
    }
  }
  asteroidsShootWasPressed = shootPressed;

  drawAsteroidsGame();
}

const uint8_t invadersColumns = 7;
const uint8_t invadersRows = 3;
const uint8_t invadersCount = invadersColumns * invadersRows;
const uint8_t invadersFormationWidth = invadersColumns * 8 + (invadersColumns - 1) * 4;
const uint8_t invadersBulletCount = 2;
bool invadersAlive[invadersCount];
int invadersFormationX = 24;
int invadersFormationY = 12;
int invadersDirection = 1;
int invadersPlayerX = 59;
int invadersPlayerBulletX = 0;
int invadersPlayerBulletY = 0;
int invadersEnemyBulletX[invadersBulletCount];
int invadersEnemyBulletY[invadersBulletCount];
bool invadersEnemyBulletActive[invadersBulletCount];
uint32_t invadersScore = 0;
uint8_t invadersLives = 3;
uint8_t invadersWave = 1;
bool invadersStarted = false;
bool invadersGameOver = false;
bool invadersWon = false;
bool invadersPlayerBulletActive = false;
unsigned long invadersLastMove = 0;
unsigned long invadersLastAlienMove = 0;
unsigned long invadersLastBulletMove = 0;
unsigned long invadersLastShot = 0;
unsigned long invadersLastEnemyShot = 0;

void resetInvadersWave() {
  for (uint8_t i = 0; i < invadersCount; i++) {
    invadersAlive[i] = true;
  }
  invadersFormationX = 24;
  invadersFormationY = 12;
  invadersDirection = 1;
}

void startInvadersGame() {
  invadersScore = 0;
  invadersLives = 3;
  invadersWave = 1;
  invadersPlayerX = 59;
  invadersPlayerBulletActive = false;
  for (uint8_t i = 0; i < invadersBulletCount; i++) {
    invadersEnemyBulletActive[i] = false;
  }
  invadersGameOver = false;
  invadersWon = false;
  invadersStarted = true;
  unsigned long now = millis();
  invadersLastMove = now;
  invadersLastAlienMove = now;
  invadersLastBulletMove = now;
  invadersLastShot = now;
  invadersLastEnemyShot = now;
  resetInvadersWave();
}

void drawInvader(int x, int y) {
  display.fillRect(x + 2, y, 4, 2, SSD1306_WHITE);
  display.fillRect(x, y + 2, 8, 3, SSD1306_WHITE);
  display.drawPixel(x + 1, y + 5, SSD1306_WHITE);
  display.drawPixel(x + 6, y + 5, SSD1306_WHITE);
  display.drawPixel(x + 2, y + 3, SSD1306_BLACK);
  display.drawPixel(x + 5, y + 3, SSD1306_BLACK);
}

void drawInvadersGame() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  if (invadersGameOver) {
    display.setCursor(28, 4);
    display.print(invadersWon ? "YOU WIN!" : "GAME OVER");
    display.setCursor(10, 22);
    display.print("SCORE:");
    display.print(invadersScore);
    display.setCursor(72, 22);
    display.print("HI:");
    display.print(invadersHighScore);
    display.setCursor(2, 53);
    display.print(leftHandedMode ? "LS=Retry RS=Menu" : "RS=Retry LS=Menu");
  } else {
    display.setCursor(2, 1);
    display.print("S:");
    display.print(invadersScore);
    display.setCursor(54, 1);
    display.print("HI:");
    display.print(invadersHighScore);
    display.setCursor(104, 1);
    display.print("L:");
    display.print(invadersLives);

    for (uint8_t i = 0; i < invadersCount; i++) {
      if (invadersAlive[i]) {
        int x = invadersFormationX + (i % invadersColumns) * 12;
        int y = invadersFormationY + (i / invadersColumns) * 8;
        drawInvader(x, y);
      }
    }

    if (invadersPlayerBulletActive) {
      display.drawFastVLine(invadersPlayerBulletX, invadersPlayerBulletY, 4, SSD1306_WHITE);
    }
    for (uint8_t i = 0; i < invadersBulletCount; i++) {
      if (invadersEnemyBulletActive[i]) {
        display.drawFastVLine(invadersEnemyBulletX[i], invadersEnemyBulletY[i], 3, SSD1306_WHITE);
      }
    }
    display.fillTriangle(invadersPlayerX, 61, invadersPlayerX + 5, 53,
                         invadersPlayerX + 10, 61, SSD1306_WHITE);
    display.drawLine(0, 62, 127, 62, SSD1306_WHITE);
  }
  display.display();
}

void InvadersGame() {
  if (!invadersStarted) {
    startInvadersGame();
  }

  if (invadersGameOver) {
    if (highScoresDirty) {
      saveSettingsToNVS();
    }
    if (readButton(singlePlayerSelectPin()) == LOW) {
      startInvadersGame();
      delay(200);
    } else if (readButton(singlePlayerBackPin()) == LOW) {
      invadersStarted = false;
      returnToMainMenu(menuInvaders);
      delay(200);
    }
    drawInvadersGame();
    return;
  }

  if (readButton(singlePlayerBackPin()) == LOW) {
    if (highScoresDirty) {
      saveSettingsToNVS();
    }
    invadersStarted = false;
    returnToMainMenu(menuInvaders);
    delay(200);
    return;
  }

  unsigned long now = millis();
  bool movingLeft = readSinglePlayerButton(rl, ll);
  bool movingRight = readSinglePlayerButton(rr, lr);
  if (now - invadersLastMove >= 45) {
    invadersLastMove = now;
    if (movingLeft && invadersPlayerX > 1) {
      invadersPlayerX -= 2;
    }
    if (movingRight && invadersPlayerX < 117) {
      invadersPlayerX += 2;
    }
  }

  if (readButton(singlePlayerSelectPin()) == LOW &&
      !invadersPlayerBulletActive && now - invadersLastShot >= 250) {
    invadersPlayerBulletActive = true;
    invadersPlayerBulletX = invadersPlayerX + 5;
    invadersPlayerBulletY = 51;
    invadersLastShot = now;
  }

  unsigned long alienMoveInterval = 360 - (invadersWave - 1) * 30;
  if (alienMoveInterval < 90) {
    alienMoveInterval = 90;
  }
  if (now - invadersLastAlienMove >= alienMoveInterval) {
    invadersLastAlienMove = now;
    int nextX = invadersFormationX + invadersDirection * 2;
    if (nextX <= 1 || nextX + invadersFormationWidth >= 127) {
      invadersDirection = -invadersDirection;
      invadersFormationY += 3;
    } else {
      invadersFormationX = nextX;
    }
    if (invadersFormationY + (invadersRows - 1) * 8 + 5 >= 52) {
      invadersGameOver = true;
    }
  }

  if (now - invadersLastBulletMove >= 35) {
    invadersLastBulletMove = now;
    if (invadersPlayerBulletActive) {
      invadersPlayerBulletY -= 3;
      if (invadersPlayerBulletY < 0) {
        invadersPlayerBulletActive = false;
      } else {
        for (uint8_t i = 0; i < invadersCount; i++) {
          if (invadersAlive[i]) {
            int alienX = invadersFormationX + (i % invadersColumns) * 12;
            int alienY = invadersFormationY + (i / invadersColumns) * 8;
            if (invadersPlayerBulletX >= alienX && invadersPlayerBulletX < alienX + 8 &&
                invadersPlayerBulletY <= alienY + 5 && invadersPlayerBulletY + 3 >= alienY) {
              invadersAlive[i] = false;
              invadersPlayerBulletActive = false;
              invadersScore += 10;
              if (invadersScore > invadersHighScore) {
                invadersHighScore = invadersScore;
                highScoresDirty = true;
              }
              break;
            }
          }
        }
      }
    }

    for (uint8_t i = 0; i < invadersBulletCount; i++) {
      if (invadersEnemyBulletActive[i]) {
        invadersEnemyBulletY[i] += 2;
        if (invadersEnemyBulletY[i] >= 63) {
          invadersEnemyBulletActive[i] = false;
        } else if (invadersEnemyBulletY[i] + 3 >= 53 &&
                   invadersEnemyBulletX[i] >= invadersPlayerX &&
                   invadersEnemyBulletX[i] <= invadersPlayerX + 10) {
          invadersEnemyBulletActive[i] = false;
          if (invadersLives > 0) {
            invadersLives--;
          }
          if (invadersLives == 0) {
            invadersGameOver = true;
          }
        }
      }
    }
  }

  int enemyShotInterval = 900 - (invadersWave - 1) * 35;
  if (enemyShotInterval < 250) {
    enemyShotInterval = 250;
  }
  if (now - invadersLastEnemyShot >= enemyShotInterval) {
    invadersLastEnemyShot = now;
    int bulletSlot = -1;
    for (uint8_t i = 0; i < invadersBulletCount; i++) {
      if (!invadersEnemyBulletActive[i]) {
        bulletSlot = i;
        break;
      }
    }
    if (bulletSlot >= 0) {
      uint8_t column = random(0, invadersColumns);
      int firingAlien = -1;
      for (int row = invadersRows - 1; row >= 0 && firingAlien < 0; row--) {
        uint8_t index = row * invadersColumns + column;
        if (invadersAlive[index]) {
          firingAlien = index;
        }
      }
      if (firingAlien >= 0) {
        invadersEnemyBulletX[bulletSlot] =
          invadersFormationX + (firingAlien % invadersColumns) * 12 + 4;
        invadersEnemyBulletY[bulletSlot] =
          invadersFormationY + (firingAlien / invadersColumns) * 8 + 6;
        invadersEnemyBulletActive[bulletSlot] = true;
      }
    }
  }

  bool anyAliensAlive = false;
  for (uint8_t i = 0; i < invadersCount; i++) {
    if (invadersAlive[i]) {
      anyAliensAlive = true;
      break;
    }
  }
  if (!anyAliensAlive) {
    invadersWave++;
    if (invadersWave > 20) {
      invadersGameOver = true;
      invadersWon = true;
    } else {
      resetInvadersWave();
    }
  }

  drawInvadersGame();
}

const uint8_t simonMaxSequence = 64;
const uint8_t simonPlaybackShow = 0;
const uint8_t simonPlaybackGap = 1;
const uint8_t simonAwaitInput = 2;
const uint8_t simonInputFeedback = 3;
const uint8_t simonFailed = 4;
const uint8_t simonWon = 5;
uint8_t simonSequence[simonMaxSequence];
uint8_t simonSequenceLength = 1;
uint8_t simonPlaybackIndex = 0;
uint8_t simonInputIndex = 0;
uint8_t simonState = simonPlaybackShow;
uint8_t simonLitDirection = 0;
bool simonStarted = false;
bool simonButtonsWerePressed = false;
unsigned long simonStepStarted = 0;

void startSimonGame() {
  simonSequenceLength = 1;
  simonSequence[0] = random(0, 4);
  simonPlaybackIndex = 0;
  simonInputIndex = 0;
  simonState = simonPlaybackShow;
  simonLitDirection = simonSequence[0];
  simonStarted = true;
  simonStepStarted = millis();
  simonButtonsWerePressed =
    readSinglePlayerButton(ru, lu) || readSinglePlayerButton(rd, ld) ||
    readSinglePlayerButton(rl, ll) || readSinglePlayerButton(rr, lr);
}

void drawSimonArrow(uint8_t direction, bool highlighted) {
  uint16_t color = SSD1306_WHITE;
  if (direction == 0) {
    if (highlighted) {
      display.fillTriangle(64, 13, 56, 23, 72, 23, color);
      display.fillRect(61, 23, 6, 8, color);
    } else {
      display.drawTriangle(64, 13, 56, 23, 72, 23, color);
      display.drawRect(61, 23, 6, 8, color);
    }
  } else if (direction == 1) {
    if (highlighted) {
      display.fillTriangle(64, 52, 56, 42, 72, 42, color);
      display.fillRect(61, 34, 6, 8, color);
    } else {
      display.drawTriangle(64, 52, 56, 42, 72, 42, color);
      display.drawRect(61, 34, 6, 8, color);
    }
  } else if (direction == 2) {
    if (highlighted) {
      display.fillTriangle(23, 34, 33, 26, 33, 42, color);
      display.fillRect(33, 31, 10, 6, color);
    } else {
      display.drawTriangle(23, 34, 33, 26, 33, 42, color);
      display.drawRect(33, 31, 10, 6, color);
    }
  } else {
    if (highlighted) {
      display.fillTriangle(105, 34, 95, 26, 95, 42, color);
      display.fillRect(85, 31, 10, 6, color);
    } else {
      display.drawTriangle(105, 34, 95, 26, 95, 42, color);
      display.drawRect(85, 31, 10, 6, color);
    }
  }
}

void drawSimonGame() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(2, 1);
  display.print("ROUND:");
  display.print(simonSequenceLength);
  display.setCursor(76, 1);
  display.print("BEST:");
  display.print(simonHighScore);

  display.setCursor(2, 10);
  if (simonState == simonPlaybackShow || simonState == simonPlaybackGap) {
    display.print("WATCH");
  } else if (simonState == simonAwaitInput || simonState == simonInputFeedback) {
    display.print("REPEAT");
  } else if (simonState == simonFailed) {
    display.print("WRONG! SCORE:");
    display.print(simonSequenceLength - 1);
  } else {
    display.print("PERFECT! SCORE:");
    display.print(simonSequenceLength);
  }

  for (uint8_t direction = 0; direction < 4; direction++) {
    drawSimonArrow(direction,
                   (simonState == simonPlaybackShow ||
                    simonState == simonInputFeedback) &&
                     simonLitDirection == direction);
  }

  if (simonState == simonFailed || simonState == simonWon) {
    display.setCursor(2, 55);
    display.print(leftHandedMode ? "LS=Retry RS=Menu" : "RS=Retry LS=Menu");
  } else {
    display.setCursor(2, 55);
    display.print(leftHandedMode ? "RS=Menu" : "LS=Menu");
  }
  display.display();
}

void SimonGame() {
  if (!simonStarted) {
    startSimonGame();
  }

  if (simonState == simonFailed || simonState == simonWon) {
    if (highScoresDirty) {
      saveSettingsToNVS();
    }
    if (readButton(singlePlayerSelectPin()) == LOW) {
      startSimonGame();
      delay(200);
    } else if (readButton(singlePlayerBackPin()) == LOW) {
      simonStarted = false;
      returnToMainMenu(menuSimon);
      delay(200);
    }
    drawSimonGame();
    return;
  }

  if (readButton(singlePlayerBackPin()) == LOW) {
    if (highScoresDirty) {
      saveSettingsToNVS();
    }
    simonStarted = false;
    returnToMainMenu(menuSimon);
    delay(200);
    return;
  }

  unsigned long now = millis();
  bool upPressed = readSinglePlayerButton(ru, lu);
  bool downPressed = readSinglePlayerButton(rd, ld);
  bool leftPressed = readSinglePlayerButton(rl, ll);
  bool rightPressed = readSinglePlayerButton(rr, lr);
  bool directionPressed = upPressed || downPressed || leftPressed || rightPressed;
  uint8_t pressedDirection = upPressed ? 0 : downPressed ? 1 :
                             leftPressed ? 2 : 3;

  if (simonState == simonPlaybackShow && now - simonStepStarted >= 420) {
    simonLitDirection = 255;
    simonState = simonPlaybackGap;
    simonStepStarted = now;
  } else if (simonState == simonPlaybackGap && now - simonStepStarted >= 180) {
    simonPlaybackIndex++;
    if (simonPlaybackIndex >= simonSequenceLength) {
      simonState = simonAwaitInput;
      simonInputIndex = 0;
    } else {
      simonLitDirection = simonSequence[simonPlaybackIndex];
      simonState = simonPlaybackShow;
    }
    simonStepStarted = now;
  } else if (simonState == simonAwaitInput) {
    if (directionPressed && !simonButtonsWerePressed) {
      if (pressedDirection == simonSequence[simonInputIndex]) {
        simonLitDirection = pressedDirection;
        simonInputIndex++;
        simonState = simonInputFeedback;
        simonStepStarted = now;
      } else {
        simonState = simonFailed;
      }
    }
  } else if (simonState == simonInputFeedback &&
             now - simonStepStarted >= 220) {
    simonLitDirection = 255;
    if (simonInputIndex >= simonSequenceLength) {
      if (simonSequenceLength > simonHighScore) {
        simonHighScore = simonSequenceLength;
        highScoresDirty = true;
      }
      if (simonSequenceLength >= simonMaxSequence) {
        simonState = simonWon;
      } else {
        simonSequence[simonSequenceLength] = random(0, 4);
        simonSequenceLength++;
        simonPlaybackIndex = 0;
        simonInputIndex = 0;
        simonLitDirection = simonSequence[0];
        simonState = simonPlaybackShow;
      }
    } else {
      simonState = simonAwaitInput;
    }
    simonStepStarted = now;
  }

  simonButtonsWerePressed = directionPressed;
  drawSimonGame();
}

// two-player pong--------------------------------
int pongPaddleY[2] = {24, 24};
int pongBallX = 64;
int pongBallY = 32;
int pongBallVx = 2;
int pongBallVy = 1;
uint8_t pongScore[2] = {0, 0};
bool pongStarted = false;
bool pongGameOver = false;
bool pongServePaused = false;
bool pongModeChosen = false;
bool pongSinglePlayer = true;
bool pongModeWaitRelease = true;
bool pongModeUpWasPressed = false;
bool pongModeDownWasPressed = false;
unsigned long pongServeUntil = 0;
unsigned long pongLastFrame = 0;
unsigned long pongCpuLastMove = 0;
bool pongSelectWasPressed[2] = {false, false};

uint8_t pongHumanPaddleIndex() {
  return leftHandedMode ? 0 : 1;
}

void startPongGame() {
  pongPaddleY[0] = 24;
  pongPaddleY[1] = 24;
  pongScore[0] = 0;
  pongScore[1] = 0;
  pongStarted = true;
  pongGameOver = false;
  pongServePaused = true;
  pongServeUntil = millis() + 800;
  pongBallX = 64;
  pongBallY = 32;
  pongBallVx = random(0, 2) ? 2 : -2;
  pongBallVy = random(0, 2) ? 1 : -1;
  pongLastFrame = millis();
  pongCpuLastMove = pongLastFrame;
  pongSelectWasPressed[0] = readButton(ls) == LOW;
  pongSelectWasPressed[1] = readButton(rs) == LOW;
}

void drawPongModeSelect() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(31, 5);
  display.print("PONG MODE");
  display.setCursor(26, 22);
  display.print(pongSinglePlayer ? "> 1 PLAYER" : "  1 PLAYER");
  display.setCursor(26, 34);
  display.print(pongSinglePlayer ? "  2 PLAYER" : "> 2 PLAYER");
  display.setCursor(15, 53);
  display.print("UP/DOWN  RS=PLAY");
  display.display();
}

void servePongBall(int direction) {
  pongBallX = 64;
  pongBallY = 32;
  pongBallVx = direction * 2;
  pongBallVy = random(0, 2) ? 1 : -1;
  pongServePaused = true;
  pongServeUntil = millis() + 700;
  pongCpuLastMove = millis();
}

void drawPongGame() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(48, 0);
  display.print(pongScore[0]);
  display.print(" : ");
  display.print(pongScore[1]);
  for (int y = 8; y < 56; y += 6) {
    display.drawPixel(64, y, SSD1306_WHITE);
  }

  display.fillRect(3, pongPaddleY[0], 4, 20, SSD1306_WHITE);
  display.fillRect(121, pongPaddleY[1], 4, 20, SSD1306_WHITE);
  display.fillCircle(pongBallX, pongBallY, 3, SSD1306_WHITE);

  if (pongSinglePlayer) {
    display.setCursor(leftHandedMode ? 88 : 10, 0);
    display.print("CPU");
  }
  if (pongServePaused) {
    display.setCursor(50, 58);
    display.print("READY");
  }
  display.display();
}

void drawPongGameOver() {
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(16, 7);
  if (pongSinglePlayer) {
    display.print(pongScore[pongHumanPaddleIndex()] >= 7 ? "YOU WIN!" : "CPU WINS!");
  } else if (pongScore[0] >= 7) {
    display.print("P1 WINS!");
  } else {
    display.print("P2 WINS!");
  }
  display.setTextSize(1);
  display.setCursor(18, 31);
  display.print(pongScore[0]);
  display.print(" : ");
  display.print(pongScore[1]);
  display.setCursor(17, 44);
  display.print("RS = Retry");
  display.setCursor(17, 56);
  display.print("LS = Menu");
  display.display();
}

void updatePongGame() {
  unsigned long now = millis();
  if (pongServePaused) {
    if (now >= pongServeUntil) {
      pongServePaused = false;
    }
  } else if (now - pongLastFrame >= 25) {
    pongLastFrame = now;

    if (pongSinglePlayer) {
      uint8_t humanPaddle = pongHumanPaddleIndex();
      uint8_t cpuPaddle = 1 - humanPaddle;
      uint8_t upPin = humanPaddle == 0 ? lu : ru;
      uint8_t downPin = humanPaddle == 0 ? ld : rd;
      if (readButton(upPin) == LOW && pongPaddleY[humanPaddle] > 8) {
        pongPaddleY[humanPaddle] = max(8, pongPaddleY[humanPaddle] - 5);
      }
      if (readButton(downPin) == LOW && pongPaddleY[humanPaddle] < 36) {
        pongPaddleY[humanPaddle] = min(36, pongPaddleY[humanPaddle] + 5);
      }

      int cpuDeficit = (int)pongScore[humanPaddle] - (int)pongScore[cpuPaddle];
      if (cpuDeficit < 0) cpuDeficit = 0;
      if (cpuDeficit > 3) cpuDeficit = 3;
      uint8_t cpuMoveInterval = 80 - cpuDeficit * 10;
      if (now - pongCpuLastMove >= cpuMoveInterval) {
        pongCpuLastMove = now;
        int cpuCenter = pongPaddleY[cpuPaddle] + 10;
        if (pongBallY < cpuCenter - 2 && pongPaddleY[cpuPaddle] > 8) {
          pongPaddleY[cpuPaddle] = max(8, pongPaddleY[cpuPaddle] - 1);
        } else if (pongBallY > cpuCenter + 2 && pongPaddleY[cpuPaddle] < 36) {
          pongPaddleY[cpuPaddle] = min(36, pongPaddleY[cpuPaddle] + 1);
        }
      }
    } else {
      if (readButton(lu) == LOW && pongPaddleY[0] > 8) {
        pongPaddleY[0] = max(8, pongPaddleY[0] - 5);
      }
      if (readButton(ld) == LOW && pongPaddleY[0] < 36) {
        pongPaddleY[0] = min(36, pongPaddleY[0] + 5);
      }
      if (readButton(ru) == LOW && pongPaddleY[1] > 8) {
        pongPaddleY[1] = max(8, pongPaddleY[1] - 5);
      }
      if (readButton(rd) == LOW && pongPaddleY[1] < 36) {
        pongPaddleY[1] = min(36, pongPaddleY[1] + 5);
      }
    }

    pongBallX += pongBallVx;
    pongBallY += pongBallVy;
    if (pongBallY < 10) {
      pongBallY = 10;
      pongBallVy = abs(pongBallVy);
    } else if (pongBallY > 52) {
      pongBallY = 52;
      pongBallVy = -abs(pongBallVy);
    }

    if (pongBallVx < 0 && pongBallX <= 8 &&
        pongBallY + 2 >= pongPaddleY[0] &&
        pongBallY - 2 <= pongPaddleY[0] + 20) {
      pongBallX = 8;
      pongBallVx = 2;
      int impact = (pongBallY - (pongPaddleY[0] + 10)) / 4;
      pongBallVy = impact < -2 ? -2 : (impact > 2 ? 2 : impact);
      if (pongBallVy == 0) pongBallVy = random(0, 2) ? 1 : -1;
    } else if (pongBallVx > 0 && pongBallX >= 119 &&
               pongBallY + 2 >= pongPaddleY[1] &&
               pongBallY - 2 <= pongPaddleY[1] + 20) {
      pongBallX = 119;
      pongBallVx = -2;
      int impact = (pongBallY - (pongPaddleY[1] + 10)) / 4;
      pongBallVy = impact < -2 ? -2 : (impact > 2 ? 2 : impact);
      if (pongBallVy == 0) pongBallVy = random(0, 2) ? 1 : -1;
    }

    if (pongBallX < 0) {
      pongScore[1]++;
      if (pongScore[1] >= 7) {
        pongGameOver = true;
      } else {
        servePongBall(-1);
      }
    } else if (pongBallX > 127) {
      pongScore[0]++;
      if (pongScore[0] >= 7) {
        pongGameOver = true;
      } else {
        servePongBall(1);
      }
    }
  }
}

void PongGame() {
  if (!pongModeChosen) {
    bool upPressed = readButton(ru) == LOW;
    bool downPressed = readButton(rd) == LOW;
    if (pongModeWaitRelease) {
      if (readButton(rs) == HIGH && readButton(ls) == HIGH) {
        pongModeWaitRelease = false;
      }
      pongModeUpWasPressed = upPressed;
      pongModeDownWasPressed = downPressed;
      drawPongModeSelect();
      return;
    }

    if (upPressed && !pongModeUpWasPressed) {
      pongSinglePlayer = true;
    } else if (downPressed && !pongModeDownWasPressed) {
      pongSinglePlayer = false;
    }
    pongModeUpWasPressed = upPressed;
    pongModeDownWasPressed = downPressed;

    if (readButton(rs) == LOW) {
      pongModeChosen = true;
      startPongGame();
    } else if (readButton(ls) == LOW) {
      pongModeWaitRelease = true;
      returnToMainMenu(menuPong);
      return;
    } else {
      drawPongModeSelect();
      return;
    }
  }

  if (!pongStarted) {
    startPongGame();
  }

  bool selectPressed[2] = {
    readButton(ls) == LOW,
    readButton(rs) == LOW
  };
  bool selectTapped[2] = {
    selectPressed[0] && !pongSelectWasPressed[0],
    selectPressed[1] && !pongSelectWasPressed[1]
  };
  pongSelectWasPressed[0] = selectPressed[0];
  pongSelectWasPressed[1] = selectPressed[1];

  if (pongGameOver) {
    if (selectTapped[1] && !selectPressed[0]) {
      startPongGame();
    } else if (selectTapped[0] && !selectPressed[1]) {
      pongStarted = false;
      pongGameOver = false;
      pongModeChosen = false;
      pongModeWaitRelease = true;
      returnToMainMenu(menuPong);
    }
    drawPongGameOver();
    return;
  }

  if (selectPressed[0] && selectPressed[1]) {
    pongStarted = false;
    pongGameOver = false;
    pongModeChosen = false;
    pongModeWaitRelease = true;
    returnToMainMenu(menuPong);
    return;
  }

  updatePongGame();
  drawPongGame();
}

// two-player shooter duel--------------------------------
struct DuelPlayer {
  int x;
  int y;
  int directionX;
  int directionY;
  uint8_t hits;
  bool alive;
};

struct DuelShot {
  int x;
  int y;
  int directionX;
  int directionY;
  uint8_t owner;
  uint8_t damage;
  uint8_t speed;
  bool active;
};

const uint8_t duelShotCount = 32;
const unsigned long duelMaxChargeMs = 1500;
const uint8_t duelMaxShotDamage = 3;
const uint8_t duelBaseShotSpeed = 3;
const uint8_t duelMaxShotSpeed = 6;
DuelPlayer duelPlayers[2];
DuelShot duelShots[duelShotCount];
uint8_t duelNextShot = 0;
bool duelStarted = false;
bool duelGameOver = false;
bool duelSelectWasPressed[2] = { false, false };
bool duelCharging[2] = { false, false };
unsigned long duelChargeStarted[2] = { 0, 0 };
unsigned long duelLastMove = 0;
unsigned long duelLastShotMove = 0;

void startDuelGame() {
  duelPlayers[0] = { 16, 32, 1, 0, 0, true };
  duelPlayers[1] = { 111, 32, -1, 0, 0, true };
  for (uint8_t i = 0; i < duelShotCount; i++) {
    duelShots[i].active = false;
  }
  duelNextShot = 0;
  duelGameOver = false;
  duelStarted = true;
  duelLastMove = millis();
  duelLastShotMove = millis();
  duelSelectWasPressed[0] = readButton(rs) == LOW;
  duelSelectWasPressed[1] = readButton(ls) == LOW;
  duelCharging[0] = false;
  duelCharging[1] = false;
}

void drawDuelPlayer(uint8_t playerIndex) {
  const DuelPlayer &player = duelPlayers[playerIndex];
  int sideX = -player.directionY * 4;
  int sideY = player.directionX * 4;
  display.fillTriangle(
    player.x + player.directionX * 6,
    player.y + player.directionY * 6,
    player.x - player.directionX * 4 + sideX,
    player.y - player.directionY * 4 + sideY,
    player.x - player.directionX * 4 - sideX,
    player.y - player.directionY * 4 - sideY,
    SSD1306_WHITE);
}

void drawDuelGame() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(2, 1);
  display.print("P1:");
  display.print(duelPlayers[0].hits);
  display.print("/10");
  display.setCursor(78, 1);
  display.print("P2:");
  display.print(duelPlayers[1].hits);
  display.print("/10");

  for (uint8_t i = 0; i < 2; i++) {
    int barX = i == 0 ? 2 : 66;
    display.drawRect(barX, 10, 60, 4, SSD1306_WHITE);
    if (duelCharging[i]) {
      unsigned long chargeTime = millis() - duelChargeStarted[i];
      int chargeWidth = min(56, (int)(chargeTime * 56 / duelMaxChargeMs));
      display.fillRect(barX + 2, 12, chargeWidth, 1, SSD1306_WHITE);
    }
  }

  for (int y = 12; y < 53; y += 6) {
    display.drawPixel(64, y, SSD1306_WHITE);
  }
  for (uint8_t i = 0; i < duelShotCount; i++) {
    if (duelShots[i].active) {
      int radius = 2 + (duelShots[i].damage - 1) / 2;
      display.fillCircle(duelShots[i].x, duelShots[i].y, radius, SSD1306_WHITE);
    }
  }
  for (uint8_t i = 0; i < 2; i++) {
    if (duelPlayers[i].alive) {
      drawDuelPlayer(i);
    }
  }
  display.setCursor(19, 56);
  display.print("RS / LS = SHOOT");
  display.display();
}

void drawDuelGameOver() {
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(16, 8);
  display.print(duelPlayers[0].alive ? "P1 WINS!" : "P2 WINS!");
  display.setTextSize(1);
  display.setCursor(18, 30);
  display.print("10 hits - you win!");
  display.setCursor(16, 43);
  display.print("RS = Retry");
  display.setCursor(16, 55);
  display.print("LS = Menu");
  display.display();
}

void moveDuelPlayer(uint8_t playerIndex, uint8_t upPin, uint8_t downPin,
                    uint8_t leftPin, uint8_t rightPin) {
  DuelPlayer &player = duelPlayers[playerIndex];
  if (!player.alive) {
    return;
  }
  int directionX = 0;
  int directionY = 0;
  if (readButton(upPin) == LOW) {
    directionY = -1;
  } else if (readButton(downPin) == LOW) {
    directionY = 1;
  } else if (readButton(leftPin) == LOW) {
    directionX = -1;
  } else if (readButton(rightPin) == LOW) {
    directionX = 1;
  }
  if (directionX == 0 && directionY == 0) {
    return;
  }

  player.directionX = directionX;
  player.directionY = directionY;
  player.x += directionX * 2;
  player.y += directionY * 2;
  if (player.x < 7) player.x = 7;
  if (player.x > 120) player.x = 120;
  if (player.y < 18) player.y = 18;
  if (player.y > 46) player.y = 46;
}

void shootDuelShot(uint8_t playerIndex, unsigned long chargeTime) {
  const DuelPlayer &player = duelPlayers[playerIndex];
  if (!player.alive) {
    return;
  }
  if (chargeTime > duelMaxChargeMs) {
    chargeTime = duelMaxChargeMs;
  }
  DuelShot &shot = duelShots[duelNextShot];
  duelNextShot = (duelNextShot + 1) % duelShotCount;
  shot.x = player.x + player.directionX * 8;
  shot.y = player.y + player.directionY * 8;
  shot.directionX = player.directionX;
  shot.directionY = player.directionY;
  shot.owner = playerIndex;
  shot.damage = 1 + chargeTime * (duelMaxShotDamage - 1) / duelMaxChargeMs;
  shot.speed = duelBaseShotSpeed +
    chargeTime * (duelMaxShotSpeed - duelBaseShotSpeed) / duelMaxChargeMs;
  shot.active = true;
}

void updateDuelShots() {
  for (uint8_t i = 0; i < duelShotCount; i++) {
    DuelShot &shot = duelShots[i];
    if (!shot.active) {
      continue;
    }
    shot.x += shot.directionX * shot.speed;
    shot.y += shot.directionY * shot.speed;
    if (shot.x < 0 || shot.x > 127 || shot.y < 10 || shot.y > 54) {
      shot.active = false;
      continue;
    }

    uint8_t targetIndex = 1 - shot.owner;
    DuelPlayer &target = duelPlayers[targetIndex];
    int dx = shot.x - target.x;
    int dy = shot.y - target.y;
    int hitRadius = 5 + 2 + (shot.damage - 1) / 2;
    if (target.alive && dx * dx + dy * dy <= hitRadius * hitRadius) {
      shot.active = false;
      target.hits = min((int)target.hits + shot.damage, 10);
      if (target.hits >= 10) {
        target.alive = false;
        duelGameOver = true;
        break;
      }
    }
  }
}

void DuelGame() {
  if (!duelStarted) {
    startDuelGame();
    drawDuelGame();
    return;
  }

  bool selectPressed[2] = {
    readButton(ls) == LOW,
    readButton(rs) == LOW
  };
  bool selectWasPressed[2] = {
    duelSelectWasPressed[0],
    duelSelectWasPressed[1]
  };
  bool selectTapped[2] = {
    selectPressed[0] && !selectWasPressed[0],
    selectPressed[1] && !selectWasPressed[1]
  };
  duelSelectWasPressed[0] = selectPressed[0];
  duelSelectWasPressed[1] = selectPressed[1];

  if (duelGameOver) {
    if (selectTapped[0] && !selectPressed[1]) {
      startDuelGame();
    } else if (selectTapped[1] && !selectPressed[0]) {
      duelStarted = false;
      returnToMainMenu(menuDuel);
    }
    drawDuelGameOver();
    return;
  }

  if (!(selectPressed[0] && selectPressed[1])) {
    for (uint8_t i = 0; i < 2; i++) {
      if (selectPressed[i] && !selectWasPressed[i]) {
        duelCharging[i] = true;
        duelChargeStarted[i] = millis();
      } else if (!selectPressed[i] && selectWasPressed[i] && duelCharging[i]) {
        shootDuelShot(i, millis() - duelChargeStarted[i]);
        duelCharging[i] = false;
      }
    }
  } else {
    duelCharging[0] = false;
    duelCharging[1] = false;
  }
  duelSelectWasPressed[0] = selectPressed[0];
  duelSelectWasPressed[1] = selectPressed[1];

  unsigned long now = millis();
  if (now - duelLastMove >= 45) {
    duelLastMove = now;
    moveDuelPlayer(0, lu, ld, ll, lr);
    moveDuelPlayer(1, ru, rd, rl, rr);
  }
  if (now - duelLastShotMove >= 30) {
    duelLastShotMove = now;
    updateDuelShots();
  }
  if (duelGameOver) {
    drawDuelGameOver();
  } else {
    drawDuelGame();
  }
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
      returnToMainMenu(menuMouse);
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
  if (mode == settingsMode && cnt % 20 == 0) {
    if (waitForSettingsRelease) {
      if (readButton(rs) == HIGH) {
        waitForSettingsRelease = false;
      }
      return;
    }

    if (settingsOption == 0) {
      if (readButton(rs) == LOW) {
        settingsOption = viewingSettingsOption + 1;
        if (viewingSettingsOption == 6) {
          resetSettingsPage = resetSettingsMain;
          resetSettingsSelection = 0;
          resetSettingsFirstVisible = 0;
          resetSettingsError = false;
          resetSettingsUpWasPressed = false;
          resetSettingsDownWasPressed = false;
          resetSettingsSelectWasPressed = false;
          resetSettingsBackWasPressed = false;
        }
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
  Game2048,
  Game2248,
  DropMergeGame,
  SokobanGame,
  PacmanGame,
  FlappyBird,
  PongGame,
  DuelGame,
  MouseEmulator,
  SnakeGame,
  InvadersGame,
  AsteroidsGame,
  SimonGame,
  Settings
};
static_assert(ARRAY_LENGTH(viewingModes) == ARRAY_LENGTH(gameList),
              "Every menu entry must have a matching game handler");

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
  game2048StorageError = !cleanup2048Saves();
  game2248StorageError = !cleanup2248Saves();
  delay(500);
  display.setRotation(orientationFlipped ? 0 : 2);
  randomSeed(analogRead(1));
  drawLoadingScreen(random(1500, 2500));
  lastUserActivityMs = millis();
}

void enterScreenSleep() {
  if (settingsDirty || highScoresDirty) {
    saveSettingsToNVS();
  }
  if (mode == menu2048 + 1 && game2048Started && !game2048Over) {
    save2048AutoCheckpoint();
  } else if (mode == menu2248 + 1 && game2248Started && !game2248Over) {
    save2248Checkpoint();
  }

  mode = 0;
  settingsOption = 0;
  resetSettingsPage = resetSettingsMain;
  waitForMenuRelease = true;
  game2048MenuOpen = false;
  game2248MenuOpen = false;
  dropMergeMenuOpen = false;
  screenSleeping = true;
  waitForWakeRelease = false;
  display.clearDisplay();
  display.display();
  display.ssd1306_command(SSD1306_DISPLAYOFF);
}

void loop() {
  cnt++;
  delay(screenSleeping ? 25 : 5);

  if (screenSleeping) {
    if (anyButtonPressed()) {
      display.ssd1306_command(SSD1306_DISPLAYON);
      screenSleeping = false;
      waitForWakeRelease = true;
      waitForMenuRelease = true;
      lastUserActivityMs = millis();
      printCenteredText(viewingModes[viewingMode], 2);
    }
    return;
  }

  bool buttonActive = anyButtonPressed();
  if (waitForWakeRelease) {
    if (!buttonActive) {
      waitForWakeRelease = false;
      lastUserActivityMs = millis();
    }
    printCenteredText(viewingModes[viewingMode], 2);
    return;
  }

  if (buttonActive) {
    lastUserActivityMs = millis();
  } else if (millis() - lastUserActivityMs >= screenSleepTimeoutMs) {
    enterScreenSleep();
    return;
  }

  //-------------------------logic for changing states-----------------------------
  if (mode == 0) {
    if (waitForMenuRelease) {
      if (readButton(rs) == HIGH && readButton(ls) == HIGH) {
        waitForMenuRelease = false;
      }
    } else if (cnt % 15 == 0) {
      if (readButton(rs) == LOW) {
        mode = viewingMode + 1;
        if (mode == settingsMode) {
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