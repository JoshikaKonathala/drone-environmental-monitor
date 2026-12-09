#include <WiFi.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <SPI.h>
#include <SD_MMC.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>
#include <TinyGPS++.h>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
const char* serverUrl = "http://your-telemetry-endpoint.com";

#define I2C_SDA 14
#define I2C_SCL 15
#define GPS_RX 13
#define GPS_TX 12

Adafruit_BME280 bme;
TinyGPSPlus gps;
HardwareSerial gpsSerial(1);

void setup() {
  Serial.begin(115200);
  Wire.begin(I2C_SDA, I2C_SCL);
  bme.begin(0x76, &Wire);
  gpsSerial.begin(9600, SERIAL_8N1, GPS_RX, GPS_TX);
  SD_MMC.begin();

  WiFi.begin(ssid, password);
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    attempts++;
  }
}

void loop() {
  while (gpsSerial.available() > 0) {
    gps.encode(gpsSerial.read());
  }

  float temperature = bme.readTemperature();
  float humidity = bme.readHumidity();
  float pressure = bme.readPressure() / 100.0F;
  double latitude = gps.location.isValid() ? gps.location.lat() : 0.0;
  double longitude = gps.location.isValid() ? gps.location.lng() : 0.0;
  double altitude = gps.altitude.isValid() ? gps.altitude.meters() : 0.0;

  String payload = "{\"temp_c\":" + String(temperature, 2) +
                   ",\"humidity_pct\":" + String(humidity, 2) +
                   ",\"pressure_hpa\":" + String(pressure, 2) +
                   ",\"lat\":" + String(latitude, 6) +
                   ",\"lon\":" + String(longitude, 6) +
                   ",\"alt_m\":" + String(altitude, 2) + "}";

  logToSD(payload);

  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(serverUrl);
    http.addHeader("Content-Type", "application/json");
    http.POST(payload);
    http.end();
  }

  delay(2000);
}

void logToSD(String data) {
  File file = SD_MMC.open("/flight_log.txt", FILE_APPEND);
  if (file) {
    file.println(data);
    file.close();
  }
}