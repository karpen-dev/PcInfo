#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

#define DHTPIN 7
#define DHTTYPE DHT11

LiquidCrystal_I2C lcd(0x27, 16, 2);
DHT dht(DHTPIN, DHTTYPE);

const long modeDisplayTime = 5000;
const long dataRefreshTime = 2000;
const long noDataTimeout = 10000;

unsigned long previousModeChangeTime = 0;
unsigned long previousDataUpdateTime = 0;
unsigned long lastDataReceivedTime = 0;

int currentMode = 0;
const int totalModes = 4;

bool dataReceived = false;
bool backlightOn = true;

float cpuTemp = 0;
float cpuLoad = 0;
float intTemp = 0;
float intHumidity = 0;
float extTemp = 0;
float extHumidity = 0;
String weatherDescription = "";
float windSpeed = 0;

void setup() {
  Serial.begin(9600);
  lcd.init();
  lcd.backlight();
  dht.begin();
  lcd.print("Loading...");
  lastDataReceivedTime = millis();
}

void loop() {
  unsigned long currentTime = millis();

  if (Serial.available() > 0) {
    String data = Serial.readStringUntil('\n');
    int mode = data.substring(0, data.indexOf(';')).toInt();
    data = data.substring(data.indexOf(';') + 1);

    switch (mode) {
      case 0:
        cpuTemp = data.substring(0, data.indexOf(';')).toFloat();
        cpuLoad = data.substring(data.indexOf(';') + 1).toFloat();
        break;
      case 1:
        extTemp = data.substring(0, data.indexOf(';')).toFloat();
        extHumidity = data.substring(data.indexOf(';') + 1).toFloat();
        break;
      case 2:
        weatherDescription = data.substring(0, data.indexOf(';'));
        windSpeed = data.substring(data.indexOf(';') + 1).toFloat();
        break;
    }
    
    dataReceived = true;
    lastDataReceivedTime = currentTime;

    if (!backlightOn) {
      lcd.backlight();
      backlightOn = true;
    }
  }

  if (currentTime - previousDataUpdateTime >= dataRefreshTime) {
    previousDataUpdateTime = currentTime;
    
    intTemp = dht.readTemperature();
    intHumidity = dht.readHumidity();
    
    if (currentTime - lastDataReceivedTime > noDataTimeout) {
      dataReceived = false;
      if (backlightOn) {
        lcd.noBacklight();
        backlightOn = false;
      }

      currentMode = 1;
    }
  }

  if (dataReceived && currentTime - previousModeChangeTime >= modeDisplayTime) {
    previousModeChangeTime = currentTime;
    currentMode = (currentMode + 1) % totalModes;
    updateDisplay();
  }
  
  if (!dataReceived && currentTime - previousModeChangeTime >= modeDisplayTime) {
    previousModeChangeTime = currentTime;
    updateDisplay();
  }
}

void updateDisplay() {
  lcd.clear();
  switch (currentMode) {
    case 0:
      lcd.setCursor(0, 0);
      lcd.print("CPU: ");
      lcd.print(cpuTemp, 1);
      lcd.print((char)223);
      lcd.print("C");
      lcd.setCursor(0, 1);
      lcd.print("Load: ");
      lcd.print(cpuLoad, 1);
      lcd.print("%");
      break;
      
    case 1:
      lcd.setCursor(0, 0);
      lcd.print("Temp: ");
      lcd.print(intTemp, 1);
      lcd.print((char)223);
      lcd.print("C");
      lcd.setCursor(0, 1);
      lcd.print("Hum: ");
      lcd.print(intHumidity, 1);
      lcd.print("%");
      break;
      
    case 2:
      lcd.setCursor(0, 0);
      lcd.print("Ext Temp: ");
      lcd.print(extTemp, 1);
      lcd.print((char)223);
      lcd.print("C");
      lcd.setCursor(0, 1);
      lcd.print("Ext Hum: ");
      lcd.print(extHumidity, 1);
      lcd.print("%");
      break;
      
    case 3:
      lcd.setCursor(0, 0);
      lcd.print(weatherDescription);
      lcd.setCursor(0, 1);
      lcd.print("Wind: ");
      lcd.print(windSpeed, 1);
      lcd.print(" m/s");
      break;
  }
}