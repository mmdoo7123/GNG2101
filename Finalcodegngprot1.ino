#include <Wire.h>
#include <Adafruit_DRV2605.h>
#include <LiquidCrystal_I2C.h>

#define TCA_ADDR 0x70
LiquidCrystal_I2C lcd(0x27, 16, 2);

Adafruit_DRV2605 drv1;
Adafruit_DRV2605 drv2;

const int buttonPin = 2;     // main hold button
const int touchPin = 3;      // touch sensor input
const int buzzerSignal = 9;  // passive buzzer signal pin
const int xPin = A0;         // joystick X-axis
const int yPin = A1;         // joystick Y-axis
const int swPin = 8;         // joystick push button (optional)
const int ledPin = 13;       // built-in LED

enum Mode { NONE, MOTORS, BUZZER, BOTH };
Mode currentMode = NONE;

unsigned long pressStartTime = 0;
bool actionActive = false;

// ---------- Helper: select TCA9548A channel ----------
void tcaSelect(uint8_t channel) {
  Wire.beginTransmission(TCA_ADDR);
  Wire.write(1 << channel);
  Wire.endTransmission();
  delay(2);
}

// ---------- Helper: update LCD ----------
void updateLCDMode() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Selected Mode:");
  lcd.setCursor(0, 1);
  switch (currentMode) {
    case MOTORS: lcd.print("VIBRATION"); break;
    case BUZZER: lcd.print("BUZZER"); break;
    case BOTH:   lcd.print("ALL"); break;
    default:     lcd.print("NONE"); break;
  }
  Serial.print("LCD Updated -> ");
  Serial.println((int)currentMode);
}

void setup() {
  Serial.begin(115200);
  Wire.begin();

  // LCD setup
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("System Ready");
  lcd.setCursor(0, 1);
  lcd.print("Mode: NONE");

  pinMode(buttonPin, INPUT_PULLUP);
  pinMode(swPin, INPUT_PULLUP);
  pinMode(touchPin, INPUT);
  pinMode(ledPin, OUTPUT);
  pinMode(buzzerSignal, OUTPUT);
  noTone(buzzerSignal);

  // Initialize DRV boards
  Serial.println("Initializing DRV2605L boards...");
  tcaSelect(0);
  drv1.begin();
  drv1.selectLibrary(1);
  drv1.useLRA();
  drv1.setMode(DRV2605_MODE_REALTIME);

  tcaSelect(1);
  drv2.begin();
  drv2.selectLibrary(1);
  drv2.useLRA();
  drv2.setMode(DRV2605_MODE_REALTIME);

  Serial.println("Ready! Move joystick once to set mode, then hold button 3s.");
}

void loop() {
  int buttonState = digitalRead(buttonPin);
  int touchState = digitalRead(touchPin); // HIGH when touched (usually)
  int xVal = analogRead(xPin);
  int yVal = analogRead(yPin);

  // --- Touch Sensor LED control ---
  // If not pressed → LED ON; if pressed → LED OFF
  if (touchState == HIGH) {
    digitalWrite(ledPin, LOW);  // touched
  } else {
    digitalWrite(ledPin, HIGH); // not touched
  }

  // --- Joystick Mode Selection ---
  Mode newMode = currentMode;

  if (xVal > 700) newMode = MOTORS;      // Right → motors
  else if (xVal < 300) newMode = BOTH;   // Left → both
  else if (yVal > 700) newMode = BUZZER; // Down → buzzer
  else if (yVal < 300) newMode = NONE;   // Up → none

  if (newMode != currentMode) {
    currentMode = newMode;
    switch (currentMode) {
      case MOTORS: Serial.println("Mode selected: MOTORS"); break;
      case BUZZER: Serial.println("Mode selected: BUZZER"); break;
      case BOTH:   Serial.println("Mode selected: BOTH (motors + buzzer)"); break;
      case NONE:   Serial.println("Mode selected: NONE"); break;
    }
    updateLCDMode();
  }

  // --- 3-second button hold logic ---
  if (buttonState == LOW) {
    if (pressStartTime == 0) pressStartTime = millis();

    if ((millis() - pressStartTime >= 3000) && !actionActive) {
      actionActive = true;
      Serial.println("Button held 3s — activating current mode...");

      switch (currentMode) {
        case MOTORS:
          Serial.println("Activating motors...");
          tcaSelect(0); drv1.setRealtimeValue(127);
          tcaSelect(1); drv2.setRealtimeValue(127);
          break;
        case BUZZER:
          Serial.println("Activating passive buzzer...");
          tone(buzzerSignal, 2000);
          break;
        case BOTH:
          Serial.println("Activating motors + buzzer...");
          tcaSelect(0); drv1.setRealtimeValue(127);
          tcaSelect(1); drv2.setRealtimeValue(127);
          tone(buzzerSignal, 2000);
          break;
        case NONE:
        default:
          Serial.println("No mode selected.");
          break;
      }
    }
  } else {
    if (actionActive) {
      Serial.println("Button released — stopping all outputs.");
      tcaSelect(0); drv1.setRealtimeValue(0);
      tcaSelect(1); drv2.setRealtimeValue(0);
      noTone(buzzerSignal);
    }
    pressStartTime = 0;
    actionActive = false;
  }

  delay(20);
}
