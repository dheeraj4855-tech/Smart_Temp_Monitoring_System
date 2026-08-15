#define BLYNK_TEMPLATE_ID "TMPL3FLUxbyfd"
#define BLYNK_TEMPLATE_NAME "SmartTempMonitor"
#define BLYNK_AUTH_TOKEN "aQ51XiBCNC5CofQkw4C9BLFwwH92PrQV"

#include <Arduino.h>
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include "DHT.h"
#include <EEPROM.h> // New Library for permanent storage

char auth[] = "aQ51XiBCNC5CofQkw4C9BLFwwH92PrQV";
char ssid[] = "Wokwi-GUEST";
char pass[] = "";              

#define DHTPIN 4
#define DHTPWR 5
#define DHTTYPE DHT22   
DHT dht(DHTPIN, DHTTYPE);

#define EEPROM_SIZE 4 // Enough for one float
#define uS_TO_S_FACTOR 1000000ULL  
#define TIME_TO_SLEEP  60         

void setup() {
  Serial.begin(115200);
  EEPROM.begin(EEPROM_SIZE); // Initialize Flash memory
  
  Serial.println("\n--- ESP32 Booting ---");

  // Read the last saved temperature from Flash memory
  float lastTransmittedTemp;
  EEPROM.get(0, lastTransmittedTemp);

  // If memory is empty (NaN) or it's a fresh start, set baseline
  if (isnan(lastTransmittedTemp) || lastTransmittedTemp < -50 || lastTransmittedTemp > 100) {
    Serial.println("Status: Initializing Flash Memory Baseline to 17.0");
    lastTransmittedTemp = 17.0;
    EEPROM.put(0, lastTransmittedTemp);
    EEPROM.commit();
  } else {
    Serial.println("Status: Resumed (Retrieved Last Sent from Flash Memory)");
  }

  pinMode(DHTPWR, OUTPUT);
  digitalWrite(DHTPWR, HIGH);
  delay(2000); 
  
  float currentTemp = dht.readTemperature();
  digitalWrite(DHTPWR, LOW); 

  if (!isnan(currentTemp)) {
    float deltaT = fabs(currentTemp - lastTransmittedTemp); 
    Serial.printf("Current Temp: %.1f°C | Last Sent: %.1f°C | Delta: %.1f°C\n", currentTemp, lastTransmittedTemp, deltaT);
    
    if (deltaT >= 1.0) {
      Serial.println("Action: Significant change! Connecting to Wi-Fi...");
      
      WiFi.begin(ssid, pass);
      int retries = 0;
      while (WiFi.status() != WL_CONNECTED && retries < 20) {
        delay(500);
        Serial.print(".");
        retries++;
      }
      Serial.println();

      if (WiFi.status() == WL_CONNECTED) {
        Blynk.config(auth);
        if (Blynk.connect(5000)) { 
          Blynk.virtualWrite(V1, currentTemp);
          Blynk.run(); 
          
          // SAVE TO FLASH
          lastTransmittedTemp = currentTemp; 
          EEPROM.put(0, lastTransmittedTemp);
          EEPROM.commit();
          
          Serial.println("SUCCESS: Data sent and saved to Flash.");
        }
        WiFi.disconnect(true);
      }
    } else {
      Serial.println("Action: Temperature stable. Skipping Wi-Fi.");
    }
  }

  Serial.println("Entering sleep mode for 1 minute...");
  Serial.flush(); 
  
  esp_sleep_enable_timer_wakeup(TIME_TO_SLEEP * uS_TO_S_FACTOR);
  esp_deep_sleep_start(); 
}

void loop() {}