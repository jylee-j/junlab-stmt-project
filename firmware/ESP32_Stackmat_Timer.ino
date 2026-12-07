#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <WiFi.h>

// LCD Configuration (Change 0x27 to 0x3F if no text appears on screen)
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Pin Definitions (GPIO 32 = T9, GPIO 33 = T8 built-in touch pins)
const int PIN_TOUCH_LEFT  = 32; // Left hand capacitive touch pad
const int PIN_TOUCH_RIGHT = 33; // Right hand capacitive touch pad
const int PIN_RESET       = 25; // Physical reset push button
const int PIN_RED         = 26; // Red status LED
const int PIN_GREEN       = 27; // Green status LED (underglow)

// Touch Sensitivity Threshold (Triggers when reading drops at or below this value)
// Adjust based on pad size and insulation thickness via Serial Monitor (115200 baud)
const int TOUCH_THRESHOLD = 180;

// LED Brightness Settings (0 - 255)
const int RED_BRIGHTNESS   = 150;
const int GREEN_BRIGHTNESS = 200;

enum TimerState {
  IDLE,    // Waiting state (00:00.000)
  HOLDING, // Both hands on pads (waiting 0.55s - Red LED)
  READY,   // Ready to start (Green LED)
  RUNNING, // Timer running
  STOPPED  // Timer stopped (solve finished)
};

TimerState currentState = IDLE;

unsigned long holdStartTime  = 0;
unsigned long timerStartTime = 0;
unsigned long elapsedTime    = 0;
unsigned long lastLcdUpdate  = 0;

const unsigned long REQUIRED_HOLD_MS = 550; // Required 0.55s hold time

void setup() {
  Serial.begin(115200); // Serial monitor for touch calibration

  // Disable Wi-Fi and Bluetooth to save power and reduce noise
  WiFi.mode(WIFI_OFF);
  btStop();

  // Configure reset button with internal pull-up (touch pins do not need pinMode)
  pinMode(PIN_RESET, INPUT_PULLUP);

  // Configure LED output pins
  pinMode(PIN_RED, OUTPUT);
  pinMode(PIN_GREEN, OUTPUT);
  setLeds(0, 0);

  // Initialize I2C at 50kHz to prevent LCD character corruption from static noise
  Wire.begin(21, 22);
  Wire.setClock(50000);

  // Initialize LCD
  lcd.init();
  lcd.backlight();
  showIdleScreen();
}

// Reads the touch pin 3 times and averages the result to filter noise
bool isTouched(int pin) {
  int sum = 0;
  for (int i = 0; i < 3; i++) {
    sum += touchRead(pin);
  }
  int avg = sum / 3;
  return avg <= TOUCH_THRESHOLD;
}

void loop() {
  bool leftTouched  = isTouched(PIN_TOUCH_LEFT);
  bool rightTouched = isTouched(PIN_TOUCH_RIGHT);
  bool resetPressed = (digitalRead(PIN_RESET) == LOW);

  bool bothHandsOn  = leftTouched && rightTouched;
  bool bothHandsOff = !leftTouched && !rightTouched;

  // Handle physical reset button (disabled while timer is running)
  if (resetPressed && currentState != RUNNING) {
    delay(20); // Debounce delay
    if (digitalRead(PIN_RESET) == LOW) {
      currentState = IDLE;
      elapsedTime = 0;
      setLeds(0, 0);
      showIdleScreen();
      while (digitalRead(PIN_RESET) == LOW); // Wait until button is released
    }
  }

  switch (currentState) {
    case IDLE:
      // Print raw touch values to Serial Monitor for threshold calibration
      if (millis() - lastLcdUpdate >= 200) {
        Serial.print("Left: ");
        Serial.print(touchRead(PIN_TOUCH_LEFT));
        Serial.print(" | Right: ");
        Serial.println(touchRead(PIN_TOUCH_RIGHT));
        lastLcdUpdate = millis();
      }

      if (bothHandsOn) {
        currentState = HOLDING;
        holdStartTime = millis();
        setLeds(RED_BRIGHTNESS, 0);
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("HOLD...");
        displayTime(0);
      }
      break;

    case HOLDING:
      if (!bothHandsOn) {
        // Cancel if hands are lifted before 0.55s
        currentState = IDLE;
        setLeds(0, 0);
        showIdleScreen();
      } else if (millis() - holdStartTime >= REQUIRED_HOLD_MS) {
        currentState = READY;
        setLeds(0, GREEN_BRIGHTNESS); // Turn on green underglow LED
        lcd.setCursor(0, 0);
        lcd.print("READY!          ");
      }
      break;

    case READY:
      // Start timer as soon as both hands leave the pads
      if (bothHandsOff) {
        currentState = RUNNING;
        timerStartTime = millis();
        setLeds(0, 0);
        lcd.setCursor(0, 0);
        lcd.print("SOLVING...      ");
      }
      break;

    case RUNNING:
      elapsedTime = millis() - timerStartTime;
      if (millis() - lastLcdUpdate >= 50) {
        displayTime(elapsedTime);
        lastLcdUpdate = millis();
      }

      // Stop timer when both hands touch the pads simultaneously
      if (bothHandsOn) {
        elapsedTime = millis() - timerStartTime;
        currentState = STOPPED;
        displayTime(elapsedTime);
        lcd.setCursor(0, 0);
        lcd.print("FINISH! (RESET) ");
        setLeds(RED_BRIGHTNESS, GREEN_BRIGHTNESS);
        delay(300); // Prevent accidental double trigger
      }
      break;

    case STOPPED:
      if (bothHandsOff) {
        while (true) {
          bool l   = isTouched(PIN_TOUCH_LEFT);
          bool r   = isTouched(PIN_TOUCH_RIGHT);
          bool rst = (digitalRead(PIN_RESET) == LOW);

          if (rst) {
            currentState = IDLE;
            elapsedTime = 0;
            setLeds(0, 0);
            showIdleScreen();
            break;
          }

          // Start a new hold sequence directly from stopped state
          if (l && r) {
            currentState = HOLDING;
            holdStartTime = millis();
            elapsedTime = 0;
            setLeds(RED_BRIGHTNESS, 0);
            lcd.clear();
            lcd.setCursor(0, 0);
            lcd.print("HOLD...");
            displayTime(0);
            break;
          }
          delay(5);
        }
      }
      break;
  }
}

void setLeds(int redVal, int greenVal) {
  analogWrite(PIN_RED, redVal);
  analogWrite(PIN_GREEN, greenVal);
}

void showIdleScreen() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("STACKMAT READY");
  displayTime(0);
}

void displayTime(unsigned long ms) {
  unsigned long minutes  = ms / 60000;
  unsigned long seconds  = (ms % 60000) / 1000;
  unsigned long millisec = ms % 1000;

  String timeStr = "";
  if (minutes < 10) timeStr += "0";
  timeStr += String(minutes) + ":";

  if (seconds < 10) timeStr += "0";
  timeStr += String(seconds) + ".";

  if (millisec < 100) timeStr += "0";
  if (millisec < 10) timeStr += "0";
  timeStr += String(millisec) + "      ";

  lcd.setCursor(0, 1);
  lcd.print(timeStr);
}
