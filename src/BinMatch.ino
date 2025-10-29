#include <Keypad.h>
#include <LiquidCrystal_I2C.h>

#define POT A0
#define BUZZ A1
#define ST A2
#define RS A3
#define WIN 13
#define LOSE 12

int BIT[4] = {0, 1, 2, 3};

// Keypad setup
const byte ROWS = 4;
const byte COLS = 4;
char keys[ROWS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};
byte rowPins[ROWS] = {11, 10, 9, 8};
byte colPins[COLS] = {4, 5, 6, 7};
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

// LCD setup (at 0x27)
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Variables
int displayedValue = 0;
bool gamePhase = false;
bool inputReceived = false;
unsigned long startTime = 0;
unsigned long LastBeep = 0;
unsigned long beepInterval = 500;
int totalTime = 10;
unsigned long lastDisplayUpdate = 0;

void setup() {
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Press Start");
  pinMode(BIT[0], OUTPUT);
  digitalWrite(BIT[0], LOW);
  pinMode(BIT[1], OUTPUT);
  digitalWrite(BIT[1], LOW);
  pinMode(BIT[2], OUTPUT);
  digitalWrite(BIT[2], LOW);
  pinMode(BIT[3], OUTPUT);
  digitalWrite(BIT[3], LOW);
  pinMode(BUZZ, OUTPUT);
  pinMode(WIN, OUTPUT);
  pinMode(LOSE, OUTPUT);
  pinMode(ST, INPUT);
  pinMode(RS, INPUT);
}

void loop() {
  if (!gamePhase) { // idle phase
    int pot = analogRead(POT);
    displayedValue = map(pot, 0, 1023, 1, 15);
    for (int i=0; i<4; i++) {
      digitalWrite(BIT[i], LOW);
    }
    // setup phase
    if (digitalRead(ST) == LOW) { 
      tone(BUZZ, 2000, 100);
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Set time:");
      String timeInput = "";
      while (true) {
        char key = keypad.getKey();
        if (key) {
          tone(BUZZ, 2000, 100);
          if (key >= '0' && key <= '9') {
            timeInput += key;
            lcd.setCursor(0, 1);
            lcd.print(timeInput + " sec  ");
          } 
          else if (key == 'A') {
            timeInput = "";
            lcd.setCursor(0, 1);
            lcd.print("              ");
          } 
          else if (key == 'D') {
            totalTime = timeInput.toInt();
            if (totalTime <= 0) totalTime = 10;
            break;
          }
        }
      }
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Game Starts!");
      delay(1000);
      gamePhase = true;
      inputReceived = false;
      startTime = millis();
      lastDisplayUpdate = millis();
      for (int i=0; i<4; i++) {
        digitalWrite(BIT[i], bitRead(displayedValue, 3 - i));
      }
    }
  }
  
  // game phase
  if (gamePhase) { 
    unsigned long elapsed = millis() - startTime;
    int remaining = totalTime - (elapsed / 1000);

    // timer setting
    if (millis() - lastDisplayUpdate >= 1000) {
      lastDisplayUpdate = millis();
      lcd.setCursor(0, 0);
      lcd.print("Time: ");
      lcd.print(remaining);
      lcd.print("s     ");
    }

    // beeping faster by the time
    beepInterval = map(remaining, totalTime, 0, 500, 50);
    if (millis() - LastBeep >= beepInterval && !inputReceived) {
      tone(BUZZ, 1000, 50);
      LastBeep = millis();
    }

    // Get input
    if (remaining>0 && !inputReceived) {
      static String input = "";
      char key = keypad.getKey();
      if (key) {
        tone(BUZZ, 2000, 100);
        if (key >= '0' && key <= '9') {
          input += key;
          lcd.setCursor(0, 1);
          lcd.print("Ans: " + input + "     ");
        } 
        else if (key == 'A') {
          input = "";
          lcd.setCursor(0, 1);
          lcd.print("Ans:           ");
        } 
        else if (key == 'D') {
          int entered = input.toInt();
          inputReceived = true;
          if (entered == displayedValue) {
            Win();
          } else {
            Lose();
          }
          gamePhase = false;
          input = "";
        }
      }
    }
    if (!inputReceived && remaining <= 0) {
      Lose();
      gamePhase = false;
    }
  }
}

void Win() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("* * YOU WIN! * *");
  digitalWrite(WIN, HIGH);
  for (int i=0; i<4; i++) {
    tone(BUZZ, 1500, 100);
    delay(150);
    tone(BUZZ, 1800, 100);
    delay(150);
  }
  lcd.setCursor(0, 1);
  lcd.print(" CONGRATS! :) ");
  for (int i=0; i<4; i++) {
    for (int j=0; j<4; j++) {
      if (i%2 == 1){
        lcd.setCursor(0, 0);
        lcd.print(" * *YOU WIN!* * ");
      }
      else{
        lcd.setCursor(0, 0);
        lcd.print("* * YOU WIN! * *");
      }
      digitalWrite(BIT[j], HIGH);
      delay(100);
      digitalWrite(BIT[j], LOW);
    }
  }
  WaitforReset();
  digitalWrite(WIN, LOW);
}

void Lose() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Lose!");
  digitalWrite(LOSE, HIGH);
  lcd.setCursor(0, 0);
  lcd.print("    YOU LOSE    ");
  lcd.setCursor(0, 1);
  lcd.print("TRY AGAIN LATER!");
  for (int i=0; i<4; i++) {
    tone(BUZZ, 250, 200);
    for (int j=0; j<4; j++) digitalWrite(BIT[j], HIGH);
    lcd.setCursor(0, 0);
    lcd.print("****YOU LOSE****");
    delay(250);
    for (int j=0; j<4; j++) digitalWrite(BIT[j], LOW);
    lcd.setCursor(0, 0);
    lcd.print("    YOU LOSE    ");
    delay(100);
  }
  WaitforReset();
  digitalWrite(LOSE, LOW);
}

void WaitforReset() {
  lcd.setCursor(0, 1);
  lcd.print("Press Reset     ");
  while (digitalRead(RS) == HIGH) {
    delay(100);
  }
  tone(BUZZ, 2000, 100);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Press Start     ");
}
