//connect VCC Pin of 20x4 I2C LCD to Lo-Ra ESP32 V2 to 5V
//connect GND Pin of 20x4 I2C LCD to Lo-Ra ESP32 V2 to 5V
//connect SDA Pin of 20x4 I2C LCD to Lo-Ra ESP32 Pin 21
//connect SCL Pin of 20x4 I2C LCD to Lo-Ra ESP32 Pin 22


#include <Wire.h> 
#include <LiquidCrystal_I2C.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <time.h>

// --- WiFi Credentials ---
const char* ssid = "Your SSID";
const char* password = "Your Password";

// --- OpenWeatherMap Configuration ---
const String openWeatherMapApiKey = "Your API Key"; 
const String city = "City Name"; // Example city in the Netherlands, Amsterdam
const String countryCode = "Country Code"; // Example country Netherlands, NL
const char* weatherApiUrl = "http://api.openweathermap.org/data/2.5/weather?q=";
const String units = "metric"; // Use "imperial" for Fahrenheit

// --- Time Configuration (UTC+1 for Netherlands) ---
const char* ntpServer = "pool.ntp.org";
const long  gmtOffset_sec = 3600; // GMT+1 hour
const int   daylightOffset_sec = 0; // Set to 3600 for DST if applicable

// --- LCD Configuration ---
// Check your LCD's I2C address, often 0x27 or 0x3F
LiquidCrystal_I2C lcd(0x27, 20, 4); 

// --- Timers ---
unsigned long lastWeatherUpdateTime = 0;
const unsigned long weatherUpdateInterval = 600000; // Update weather every 10 minutes

// --- Weather Data Variables ---
String weatherDescription = "Fetching...";
float temperature = 0;
int humidity = 0;

// Function prototypes
void connectToWifi();
void updateTime();
void updateWeather();
void displayData();
String httpGETRequest(const char* serverName);

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22); // Initialize I2C with SDA on 21 and SCL on 22 for Heltec ESP32
  lcd.begin();
  lcd.backlight();
  lcd.clear();

  connectToWifi();
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer); // Configure time via NTP
  updateTime();
}

void loop() {
  // Update weather every 10 minutes
  if ((millis() - lastWeatherUpdateTime) >= weatherUpdateInterval || lastWeatherUpdateTime == 0) {
    updateWeather();
    lastWeatherUpdateTime = millis();
  }

  updateTime();
  displayData();
  delay(1000); // Update the display every second
}

void connectToWifi() {
  Serial.printf("Connecting to %s ", ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println(" CONNECTED");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

void updateTime() {
  time_t now;
  struct tm timeinfo;
  time(&now);
  localtime_r(&now, &timeinfo);
}

void updateWeather() {
  if (WiFi.status() == WL_CONNECTED) {
    String serverPath = String(weatherApiUrl) + city + "," + countryCode + "&APPID=" + openWeatherMapApiKey + "&units=" + units;
    String jsonBuffer = httpGETRequest(serverPath.c_str());

    if (jsonBuffer.length() > 0) {
      // Use DynamicJsonDocument for ArduinoJson V6
      DynamicJsonDocument doc(2048); // Allocate a buffer, size adjusted for typical weather data
      DeserializationError error = deserializeJson(doc, jsonBuffer);

      if (!error) {
        temperature = doc["main"]["temp"];
        humidity = doc["main"]["humidity"];
        weatherDescription = doc["weather"][0]["description"].as<String>(); // Weather data is an array
        Serial.println("Weather updated successfully.");
      } else {
        Serial.print(F("deserializeJson() failed: "));
        Serial.println(error.f_str());
      }
    }
  } else {
    Serial.println("WiFi not connected for weather update.");
  }
}

String httpGETRequest(const char* serverName) {
  HTTPClient http;
  http.begin(serverName);
  int httpResponseCode = http.GET();
  String payload = "";
  if (httpResponseCode > 0) {
    payload = http.getString();
  } else {
    Serial.printf("[HTTP] GET failed, error: %s\n", http.errorToString(httpResponseCode).c_str());
  }
  http.end();
  return payload;
}

void displayData() {
  time_t now;
  struct tm timeinfo;
  time(&now);
  localtime_r(&now, &timeinfo);

  char timeStr[9]; // HH:MM:SS + null terminator
  strftime(timeStr, sizeof(timeStr), "%H:%M:%S", &timeinfo);

  char dateStr[11]; // DD/MM/YYYY + null terminator
  strftime(dateStr, sizeof(dateStr), "%d/%m/%Y", &timeinfo);

  char dayStr[15]; // Weekday name + null terminator
  strftime(dayStr, sizeof(dayStr), "%A", &timeinfo);

  lcd.clear();

  // Line 1: Clock (HH:MM:SS) and Day
  lcd.setCursor(0, 0);
  lcd.print("Time: ");
  lcd.print(timeStr);
  lcd.setCursor(11, 0); // Position to fit on 20x4
  lcd.print(dayStr);

  // Line 2: Date and Location Name
  lcd.setCursor(0, 1);
  lcd.print("Date: ");
  lcd.print(dateStr);
  lcd.setCursor(11, 1);
  lcd.print(city);

  // Line 3: Temperature
  lcd.setCursor(0, 2);
  lcd.print("Temp: ");
  lcd.print(temperature);
  lcd.print((char)223); // Print degree symbol
  lcd.print("C");

  // Line 4: Humidity and Weather Description
  lcd.setCursor(0, 3);
  lcd.print("Hum: ");
  lcd.print(humidity);
  lcd.print("%");
  lcd.setCursor(8, 3);
  // Truncate description if too long for the remaining characters
  if (weatherDescription.length() > 12) {
    lcd.print(weatherDescription.substring(0, 12));
  } else {
    lcd.print(weatherDescription);
  }
}
