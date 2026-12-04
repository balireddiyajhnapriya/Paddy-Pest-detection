#include "secrets.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <LiquidCrystal.h>
#include "DHT.h"

// ---------- WIFI ----------
const char* ssid = "...";
const char* password = "...";

// ---------- ThingSpeak ----------
String apiKey = "...";
String server = "http://api.thingspeak.com/update";

// ---------- PINS ----------
#define TRIG_PIN 23
#define ECHO_PIN 22
#define DHTPIN 27
#define DHTTYPE DHT11
#define RAIN_PIN 26
#define MOI_PIN 25
#define BUZZER 18

// ---------- LCD ----------
LiquidCrystal lcd(15, 2, 4, 16, 17, 5);
DHT dht(DHTPIN, DHTTYPE);

// ---------- TIMING ----------
unsigned long lastLCD = 0;
unsigned long lastCloud = 0;

const long lcdInterval = 2000;
const long cloudInterval = 15000;

// ---------- VARIABLES ----------
float temperature, humidity;
int rainValue, moistureValue;
long duration;
float distance;
int lcdPage = 0;

void setup() {

Serial.begin(9600);

pinMode(TRIG_PIN, OUTPUT);
pinMode(ECHO_PIN, INPUT);
pinMode(BUZZER, OUTPUT);
pinMode(RAIN_PIN, INPUT);
pinMode(MOI_PIN, INPUT);

lcd.begin(16, 2);
lcd.print("ESP32 Sensor IoT");

dht.begin();

WiFi.begin(ssid, password);
lcd.setCursor(0, 1);
lcd.print("Connecting WiFi");

while (WiFi.status() != WL_CONNECTED) {
delay(500);
}

lcd.clear();
lcd.print("WiFi Connected");
delay(1500);
lcd.clear();
}

float readUltrasonic() {

digitalWrite(TRIG_PIN, LOW);
delayMicroseconds(2);

digitalWrite(TRIG_PIN, HIGH);
delayMicroseconds(10);
digitalWrite(TRIG_PIN, LOW);

duration = pulseIn(ECHO_PIN, HIGH, 30000);

if (duration == 0) return -1;

return (duration * 0.034) / 2;
}

void loop() {

unsigned long now = millis();

// -------- SENSOR + LCD UPDATE --------
if (now - lastLCD >= lcdInterval) {

lastLCD = now;

distance = readUltrasonic();
temperature = dht.readTemperature();
humidity = dht.readHumidity();

WiFi.mode(WIFI_OFF);        // Turn WiFi OFF to read ADC2 pins
delay(100);

rainValue = analogRead(RAIN_PIN);
moistureValue = analogRead(MOI_PIN);

WiFi.mode(WIFI_STA);        // Turn WiFi back ON
WiFi.begin(ssid, password);

delay(100);

Serial.print("Rain: ");
Serial.print(rainValue);
Serial.print("  Moisture: ");
Serial.println(moistureValue);

bool objectDetected = (distance > 0 && distance < 30);

digitalWrite(BUZZER, objectDetected ? HIGH : LOW);

lcd.clear();

// ---------- LCD PAGE 1 ----------
if (lcdPage == 0) {

  lcd.setCursor(0, 0);
  lcd.print("Dist:");
  lcd.print(distance);
  lcd.print("cm");

  lcd.setCursor(0, 1);
  lcd.print("Object:");
  lcd.print(objectDetected ? "YES" : "NO");
}

// ---------- LCD PAGE 2 ----------
else if (lcdPage == 1) {

  lcd.setCursor(0, 0);
  lcd.print("Temp:");
  lcd.print(temperature);
  lcd.print("C");

  lcd.setCursor(0, 1);
  lcd.print("Hum:");
  lcd.print(humidity);
  lcd.print("%");
}

// ---------- LCD PAGE 3 ----------
else if (lcdPage == 2) {

  lcd.setCursor(0, 0);
  lcd.print("Rain:");
  lcd.print(rainValue);

  lcd.setCursor(0, 1);
  lcd.print("Moist:");
  lcd.print(moistureValue);
}

lcdPage++;
if (lcdPage > 2) lcdPage = 0;

}

// -------- THINGSPEAK UPDATE --------
if (now - lastCloud >= cloudInterval) {

lastCloud = now;

if (WiFi.status() == WL_CONNECTED) {

  HTTPClient http;

  String url = server + "?api_key=" + apiKey +
               "&field1=" + String(distance) +
               "&field2=" + String(temperature) +
               "&field3=" + String(humidity) +
               "&field4=" + String(rainValue) +
               "&field5=" + String(moistureValue);

  http.begin(url);
  http.GET();
  http.end();

  Serial.println("Data Uploaded to ThingSpeak");
}

}
}