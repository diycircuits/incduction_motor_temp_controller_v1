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
char ssid[] = "Airtel_Zerotouch";
char pass[] = "Airtel@123";

// Pin Definitions
#define RELAY_PIN 27         // AC Motor Relay
#define FAN_IN1 18           // L298N IN1
#define FAN_IN2 19           // L298N IN2
#define FAN_EN 5            // L298N Speed Control (PWM)
#define TEMP_SENSOR_PIN 4    // DS18B20 Data Pin
#define MANUAL_SWITCH 15     // Manual Switch
#define BUZZER_PIN 2         // Buzzer

// LCD Setup
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Temperature Sensor Setup
OneWire oneWire(TEMP_SENSOR_PIN);
DallasTemperature sensors(&oneWire);

// Global Variables
bool motorState = false;
float currentTemp = 0;

// Function to Control Fan Speed Based on Temperature
void controlFan(float temp) {
    int speed = 0;
    if (temp > 20 && temp <= 40) {
        speed = map(temp, 20, 40, 50, 255);  // Increase speed gradually
    } else if (temp > 40) {
        speed = 255;  // Full speed if temp > 40
    }
    analogWrite(FAN_EN, speed);
    digitalWrite(FAN_IN1, speed > 0);
    digitalWrite(FAN_IN2, LOW);
}

// Blynk Button to Toggle Motor
BLYNK_WRITE(V0) {
    motorState = param.asInt();
    digitalWrite(RELAY_PIN, motorState);
    Serial.print("Motor State: ");
    Serial.println(motorState);
}

void setup() {
    Serial.begin(115200);
    
    // Pin Modes
    pinMode(RELAY_PIN, OUTPUT);
    pinMode(FAN_IN1, OUTPUT);
    pinMode(FAN_IN2, OUTPUT);
    pinMode(FAN_EN, OUTPUT);
    pinMode(MANUAL_SWITCH, INPUT_PULLUP);
    pinMode(BUZZER_PIN, OUTPUT);
    
    // LCD Initialization
    lcd.init();
    lcd.backlight();
    lcd.setCursor(0, 0);
    lcd.print("Induction Motor");
    lcd.setCursor(0, 1);
    lcd.print("Controller");
    delay(2000);
    lcd.clear();
    
    // WiFi & Blynk Connection
    WiFi.begin(ssid, pass);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
    
    lcd.setCursor(0, 0);
    lcd.print("WiFi Connected");
    delay(1000);
    lcd.clear();
    
    sensors.begin();
}

void loop() {
    Blynk.run();
    sensors.requestTemperatures();
    currentTemp = sensors.getTempCByIndex(0);
    Blynk.virtualWrite(V1, currentTemp);
    
    Serial.print("Temperature: ");
    Serial.print(currentTemp);
    Serial.println(" C");
    
    lcd.setCursor(0, 0);
    lcd.print("Temp: ");
    lcd.print(currentTemp);
    lcd.print(" C");
    
    bool manualState = !digitalRead(MANUAL_SWITCH);
    if (manualState) motorState = !motorState;
    digitalWrite(RELAY_PIN, motorState);
    Blynk.virtualWrite(V0, motorState);
    
    if (motorState) {
        controlFan(currentTemp);
    } else {
        analogWrite(FAN_EN, 0);
        digitalWrite(FAN_IN1, LOW);
        digitalWrite(FAN_IN2, LOW);
    }
    
    if (currentTemp > 40) {
        digitalWrite(RELAY_PIN, LOW);
        analogWrite(FAN_EN, 255);
        digitalWrite(BUZZER_PIN, HIGH);
        lcd.setCursor(0, 1);
        lcd.print("Alert: High Temp");
        Serial.println("ALERT: High Temperature!");
    } else {
        digitalWrite(BUZZER_PIN, LOW);
        lcd.setCursor(0, 1);
        lcd.print("Motor Running ");
    }
    delay(1000);
}