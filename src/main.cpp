#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <SPI.h>
#include <EEPROM.h>
#include <math.h>

// =============== FUNCTION PROTOTYPES ===============
void showMainMenu();
void handleMenu();
void startNewGame();
void readJoystick();
bool buttonPressed();
void moveSnake();
void checkCollisions();
void generateFood();
void updateLevel();
void drawGame();
void drawScoreAndLevel();
void drawCountdown();
void endGame();
// ===============================================================

#define TFT_CS   10
#define TFT_DC   9
#define TFT_RST  8
#define JOY_X    A0 
#define JOY_Y    A1
#define JOY_SEL  2
#define BUZZER   7

#define BLOCK  10
#define MAX_LEN 200

Adafruit_ILI9341 tft = Adafruit_ILI9341(TFT_CS, TFT_DC, TFT_RST);

int snakeX[MAX_LEN], snakeY[MAX_LEN];
int snakeLen = 3;
int dirX = 1, dirY = 0;

int foodX, foodY;
bool isBadFood = false;
unsigned long foodSpawnTime = 0;

int score = 0;
int level = 1;
int highScore = 0;
bool gameRunning = false;
unsigned long lastMoveTime = 0;
int gameSpeed = 180;

const int BARRIER_DIGIT = 7;   // ඔයාගේ Index අංකයේ අන්තිම අංකයට වෙනස් කරන්න
int barrierX = 160;
int barrierY = 100;

// ====================== SETUP ======================
void setup() {
  Serial.begin(115200);
  pinMode(BUZZER, OUTPUT);
  pinMode(JOY_SEL, INPUT_PULLUP);

  tft.begin();
  tft.setRotation(3);
  tft.fillScreen(ILI9341_BLACK);

  randomSeed(analogRead(A0));
  EEPROM.get(0, highScore);

  showMainMenu();
}

// ====================== LOOP ======================
void loop() {
  if (!gameRunning) {
    handleMenu();
    return;
  }

  readJoystick();

  if (millis() - lastMoveTime >= gameSpeed) {
    lastMoveTime = millis();
    moveSnake();
    checkCollisions();
    updateLevel();
    drawGame();
  }
}

// ====================== INPUT ======================
void readJoystick() {
  int xVal = analogRead(JOY_X);
  int yVal = analogRead(JOY_Y);

  if (xVal < 400 && dirX != 1) { dirX = -1; dirY = 0; }
  else if (xVal > 600 && dirX != -1) { dirX = 1; dirY = 0; }
  else if (yVal < 400 && dirY != 1) { dirY = -1; dirX = 0; }
  else if (yVal > 600 && dirY != -1) { dirY = 1; dirX = 0; }
}

bool buttonPressed() {
  return digitalRead(JOY_SEL) == LOW;
}

// ====================== MENU ======================
void showMainMenu() {
  gameRunning = false;
  tft.fillScreen(ILI9341_BLACK);
  
  tft.setTextSize(4);
  tft.setTextColor(ILI9341_CYAN);
  tft.setCursor(90, 50);
  tft.print("SNAKE");

  tft.setTextSize(2);
  tft.setTextColor(ILI9341_WHITE);
  tft.setCursor(40, 130);
  tft.print("Press Button");
  tft.setCursor(70, 160);
  tft.print("to Start");

  tft.setTextSize(1);
  tft.setCursor(10, 210);
  tft.print("High Score: ");
  tft.print(highScore);
}

void handleMenu() {
  if (buttonPressed()) {
    delay(250);
    startNewGame();
  }
}

void startNewGame() {
  gameRunning = true;
  score = 0;
  level = 1;
  snakeLen = 3;
  dirX = 1; dirY = 0;
  gameSpeed = 180;

  for (int i = 0; i < snakeLen; i++) {
    snakeX[i] = 100 - i * BLOCK;
    snakeY[i] = 100;
  }

  tft.fillScreen(ILI9341_BLACK);
  generateFood();
  drawScoreAndLevel();
}

// ====================== GAME LOGIC ======================
void moveSnake() {
  for (int i = snakeLen - 1; i > 0; i--) {
    snakeX[i] = snakeX[i-1];
    snakeY[i] = snakeY[i-1];
  }

  int nextX = snakeX[0] + dirX * BLOCK;
  int nextY = snakeY[0] + dirY * BLOCK;

  if (nextX < 0) nextX = tft.width() - BLOCK;
  if (nextX >= tft.width()) nextX = 0;
  if (nextY < 0) nextY = tft.height() - BLOCK;
  if (nextY >= tft.height()) nextY = 0;

  snakeX[0] = nextX;
  snakeY[0] = nextY;
}

void checkCollisions() {
  // Food Collision
  if (snakeX[0] == foodX && snakeY[0] == foodY) {
    tone(BUZZER, isBadFood ? 400 : 1200, 80);
    if (isBadFood) {
      score = max(0, score - 1);
    } else {
      snakeLen++;
      score++;
    }
    generateFood();
  }

  // Self Collision
  for (int i = 1; i < snakeLen; i++) {
    if (snakeX[0] == snakeX[i] && snakeY[0] == snakeY[i]) {
      endGame();
      return;
    }
  }

  // Barrier Collision (Level 2+)
  if (level >= 2 && snakeX[0] == barrierX && snakeY[0] == barrierY) {
    endGame();
    return;
  }
}

void generateFood() {
  bool valid;
  do {
    valid = true;
    foodX = random(0, 32) * BLOCK;
    foodY = random(0, 24) * BLOCK;

    for (int i = 0; i < snakeLen; i++) {
      if (snakeX[i] == foodX && snakeY[i] == foodY) valid = false;
    }

    // Food not too close to barrier (Level 2+)
    if (level >= 2 && abs(foodX - barrierX) < 40 && abs(foodY - barrierY) < 40) 
      valid = false;
  } while (!valid);

  foodSpawnTime = millis();

  // Red (Bad) Food Logic - Level 4 වලින් පස්සේ
  if (level >= 4) {
    int chance = 25 + (level * 6);     // Level 4 ≈ 49%, Level 5 ≈ 55% ...
    isBadFood = (random(0, 100) < chance);
  } else {
    isBadFood = false;
  }
}

void updateLevel() {
  int newLevel = (score / 2) + 1;
  
  if (newLevel != level) {
    level = newLevel;
    tone(BUZZER, 900, 150);

    // Level 2 Special: Move snake if near center
    if (level == 2 && snakeX[0] > 100 && snakeX[0] < 220) {
      snakeX[0] = 40; 
      snakeY[0] = 40;
    }

    // Speed Increase - Level 5 වලින් පස්සේ 20% per level
    if (level >= 5) {
      gameSpeed = max(40, (int)(180 * pow(0.8, level - 4)));
    }
  }
}

// ====================== DRAWING ======================
void drawGame() {
  // Clear tail
  tft.fillRect(snakeX[snakeLen-1], snakeY[snakeLen-1], BLOCK, BLOCK, ILI9341_BLACK);
  // Draw head
  tft.fillRect(snakeX[0], snakeY[0], BLOCK, BLOCK, ILI9341_GREEN);
  // Draw food
  tft.fillRect(foodX, foodY, BLOCK, BLOCK, isBadFood ? ILI9341_RED : ILI9341_YELLOW);

  // Draw Barrier (Level 2+)
  if (level >= 2) {
    tft.setTextSize(4);
    tft.setTextColor(ILI9341_MAGENTA);
    tft.setCursor(barrierX - 10, barrierY - 15);
    tft.print(BARRIER_DIGIT);
  }
  
  drawScoreAndLevel();
  drawCountdown();

  // Food disappear after 5 seconds (Level 3+)
  if (level >= 3 && millis() - foodSpawnTime > 5000) {
    tft.fillRect(foodX, foodY, BLOCK, BLOCK, ILI9341_BLACK);
    generateFood();
  }
}

void drawScoreAndLevel() {
  tft.fillRect(0, 0, 160, 30, ILI9341_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(ILI9341_WHITE);
  tft.setCursor(5, 5);
  tft.print("Score: "); tft.print(score);
  tft.setCursor(5, 16);
  tft.print("Level: "); tft.print(level);
}

void drawCountdown() {
  if (level < 3) return;
  
  int timeLeft = 5 - ((millis() - foodSpawnTime) / 1000);
  if (timeLeft < 0) timeLeft = 0;

  tft.fillRect(200, 5, 60, 20, ILI9341_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(ILI9341_ORANGE);
  tft.setCursor(205, 8);
  tft.print(timeLeft);
  tft.print("s");
}

// ====================== GAME OVER ======================
void endGame() {
  gameRunning = false;
  tone(BUZZER, 250, 600);

  if (score > highScore) {
    highScore = score;
    EEPROM.put(0, highScore);
  }

  tft.fillScreen(ILI9341_BLACK);
  tft.setTextSize(3);
  tft.setTextColor(ILI9341_RED);
  tft.setCursor(65, 80);
  tft.print("GAME OVER");

  tft.setTextSize(2);
  tft.setTextColor(ILI9341_WHITE);
  tft.setCursor(70, 130);
  tft.print("Score: "); tft.print(score);
  tft.setCursor(70, 160);
  tft.print("High: "); tft.print(highScore);

  delay(3000);
  showMainMenu();
}