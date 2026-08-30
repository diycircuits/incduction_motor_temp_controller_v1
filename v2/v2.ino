#define BLYNK_PRINT Serial

// Blynk Credentials
#define BLYNK_TEMPLATE_ID "TMPL3HzG_ksLU"
#define BLYNK_TEMPLATE_NAME "Induction Motor"
#define BLYNK_AUTH_TOKEN "018BX5Ou5pKpGPpfPPMOjaSfwhdMqGwT"
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// WiFi Credentials
char ssid[] = "A";
char pass[] = "123456789";

// Hardware Configuration
#define RELAY_ACTIVE LOW  // Change to HIGH if your relay needs HIGH to activate

// Pin Definitions
#define PIN_IN1 18
#define PIN_IN2 19
#define PIN_ENA 5
#define RELAY_PIN 27
#define MANUAL_SWITCH_PIN 15
#define BUZZER_PIN 2
#define ONE_WIRE_BUS 4

// LCD setup
LiquidCrystal_I2C lcd(0x27, 16, 2);

// System variables
float currentTemp = 0;
bool motorState = false;
bool highTempAlert = false;
bool lastButtonState = HIGH;
bool buttonPressed = false;
unsigned long lastDebounceTime = 0;
unsigned long debounceDelay = 50;
unsigned long lastTempUpdate = 0;
const long tempUpdateInterval = 1000;

OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);
BlynkTimer timer;

void printToSerial(String message) {
  Serial.println(message);
}

void controlRelay(bool state) {
  digitalWrite(RELAY_PIN, state ? RELAY_ACTIVE : !RELAY_ACTIVE);
  motorState = state;
  Serial.print("Relay set to: ");
  Serial.println(state ? "ON" : "OFF");
  
  // Update Blynk and LCD
  Blynk.virtualWrite(V0, state);
  lcd.setCursor(0, 0);
  lcd.print(state ? "Motor ON       " : "Motor OFF      ");
}

void controlFanSpeed(int speed) {
  speed = constrain(speed, 0, 255);
  analogWrite(PIN_ENA, speed);
  digitalWrite(PIN_IN1, HIGH);
  digitalWrite(PIN_IN2, LOW);
  Serial.print("Fan speed: ");
  Serial.println(speed);
}

void activateBuzzer() {
  printToSerial("High temp alert! Buzzer activated");
  for (int i = 0; i < 5; i++) {
    tone(BUZZER_PIN, 1000);
    delay(500);
    noTone(BUZZER_PIN);
    delay(500);
  }
}

void checkTemperature() {
  if (millis() - lastTempUpdate >= tempUpdateInterval) {
    lastTempUpdate = millis();
    
    sensors.requestTemperatures();
    currentTemp = sensors.getTempCByIndex(0);
    
    // Update display
    lcd.setCursor(0, 1);
    lcd.print("Temp: ");
    lcd.print(currentTemp);
    lcd.print("C   ");
    
    Serial.print("Temperature: ");
    Serial.print(currentTemp);
    Serial.println("°C");
    
    Blynk.virtualWrite(V1, currentTemp);
    
    // Safety shutdown
    if (currentTemp > 50 && motorState) {
      controlRelay(false);
      highTempAlert = true;
      lcd.setCursor(0, 0);
      lcd.print("ALERT HIGH TEMP!");
      activateBuzzer();
    }
    // Fan control
    if (currentTemp > 40) {
      int fanSpeed = map(constrain(currentTemp, 40, 50), 40, 50, 100, 255);
      controlFanSpeed(fanSpeed);
    } else {
      controlFanSpeed(0);
    }
    // Clear alert
    if (currentTemp <= 40 && highTempAlert) {
      highTempAlert = false;
      lcd.setCursor(0, 0);
      lcd.print("Temp Down      ");
      noTone(BUZZER_PIN);
    }
  }
}

BLYNK_WRITE(V0) {
  if (!highTempAlert) {
    controlRelay(param.asInt());
    printToSerial(param.asInt() ? "Blynk: Motor ON" : "Blynk: Motor OFF");
  } else {
    printToSerial("Blynk command ignored - High temp alert!");
  }
}

void checkManualSwitch() {
  bool buttonState = digitalRead(MANUAL_SWITCH_PIN);
  
  // Check for button state change
  if (buttonState != lastButtonState) {
    lastDebounceTime = millis();
  }
  
  if ((millis() - lastDebounceTime) > debounceDelay) {
    // If button state changed to LOW (pressed)
    if (buttonState == LOW && lastButtonState == HIGH) {
      buttonPressed = true;
    }
    // If button was pressed and now released
    else if (buttonState == HIGH && lastButtonState == LOW && buttonPressed) {
      if (!highTempAlert) {
        controlRelay(!motorState);
        printToSerial(motorState ? "Button: Motor ON" : "Button: Motor OFF");
      } else {
        printToSerial("Button ignored - High temp alert!");
      }
      buttonPressed = false;
    }
  }
  
  lastButtonState = buttonState;
}

void setup() {
  Serial.begin(115200);
  printToSerial("System starting...");
  
  // Initialize hardware
  pinMode(PIN_IN1, OUTPUT);
  pinMode(PIN_IN2, OUTPUT);
  pinMode(PIN_ENA, OUTPUT);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(MANUAL_SWITCH_PIN, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
  
  // Set initial states
  controlRelay(false);
  controlFanSpeed(0);
  
  // Initialize sensors
  sensors.begin();
  
  // Initialize LCD
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Induction Motor");
  lcd.setCursor(0, 1);
  lcd.print("Controller     ");
  delay(2000);
  
  // Connect to WiFi and Blynk
  lcd.clear();
  lcd.print("Connecting WiFi");
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
  
  lcd.clear();
  lcd.print("Connected to:");
  lcd.setCursor(0, 1);
  lcd.print(WiFi.SSID());
  delay(2000);
  
  lcd.clear();
  lcd.print("Blynk Connected");
  delay(1000);
  
  lcd.clear();
  lcd.print("System Ready   ");
  printToSerial("System ready");
  
  // Start temperature monitoring
  timer.setInterval(tempUpdateInterval, checkTemperature);
}

void loop() {
  Blynk.run();
  timer.run();
  checkManualSwitch();
}