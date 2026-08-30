#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

#define MQ_SENSOR A3
#define FLAME_SENSOR 2
#define DHT_SENSOR 4
#define BUZZER 3

DHT dht(DHT_SENSOR, DHT11);

void setup() {
    Serial.begin(9600);
    pinMode(MQ_SENSOR, INPUT);
    pinMode(FLAME_SENSOR, INPUT);
    pinMode(BUZZER, OUTPUT);
    
    dht.begin();
    display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
    
    display.clearDisplay();
    display.setTextSize(2);
    display.setTextColor(WHITE, BLACK);
    display.setCursor(5, 25);
    display.print("Fire Detection");
    display.display();
    delay(2000);
}

void loop() {
    float temp = dht.readTemperature();
    float humidity = dht.readHumidity();
    int mq_value = analogRead(MQ_SENSOR);
    int flame_status = digitalRead(FLAME_SENSOR);

    // *Serial Monitor Output*
    Serial.print("Temperature: "); Serial.print(temp); Serial.print(" °C  |  ");
    Serial.print("Humidity: "); Serial.print(humidity); Serial.print(" %  |  ");
    Serial.print("LPG Gas: "); Serial.print(mq_value); Serial.print("  |  ");
    Serial.print("Flame: "); Serial.println(flame_status ? "NO" : "YES");

    // *OLED Display Update*
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(WHITE, BLACK);
    
    display.setCursor(0, 0);
    display.print("Temp: "); display.print(temp); display.print("C");
    
    display.setCursor(0, 10);
    display.print("Humidity: "); display.print(humidity); display.print("%");
    
    display.setCursor(0, 20);
    display.print("LPG Gas: "); display.print(mq_value);
    
    display.setCursor(0, 30);
    display.print("Flame: "); display.print(flame_status ? "NO" : "YES");
    
    // *Real-Time Alerts & Highlight on OLED*
    if (flame_status == 0) {
        Serial.println("🔥 FIRE ALERT! 🔥");
        display.setTextSize(2);
        display.setTextColor(WHITE, BLACK);
        display.setCursor(10, 45);
        display.print("FIRE ALERT!");
        buzzAlert(100, 300);
    }
    if (mq_value > 500) {
        Serial.println("🚨 LPG GAS ALERT! 🚨");
        display.setTextSize(2);
        display.setTextColor(WHITE, BLACK);
        display.setCursor(10, 45);
        display.print("GAS ALERT!");
        buzzAlert(200, 100);
    }
    if (temp > 40) {
        Serial.println("⚠ HIGH TEMPERATURE ALERT! ⚠");
        display.setTextSize(2);
        display.setTextColor(WHITE, BLACK);
        display.setCursor(10, 45);
        display.print("HEAT ALERT!");
        buzzAlert(500, 500);
    }
    
    display.display();
    delay(500);
}

// *Buzzer Alert Function*
void buzzAlert(int beepOn, int beepOff) {
    digitalWrite(BUZZER, HIGH);
    delay(beepOn);
    digitalWrite(BUZZER, LOW);
    delay(beepOff);
}