#define BLYNK_TEMPLATE_ID "TMPL3FLUxbyfd"
#define BLYNK_TEMPLATE_NAME "SmartTempMonitor"
#define BLYNK_AUTH_TOKEN "aQ51XiBCNC5CofQkw4C9BLFwwH92PrQV"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include "DHT.h"
#include <EEPROM.h> 
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// OLED Configuration
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64   
#define OLED_RESET    -1   
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Network Credentials
char auth[] = "aQ51XiBCNC5CofQkw4C9BLFwwH92PrQV";
char ssid[] = "iQOO Neo 10R"; 
char pass[] = "iqoo@7356";   

// Hardware pins
#define DHTPIN 4
#define DHTTYPE DHT22   
DHT dht(DHTPIN, DHTTYPE);

#define BUZZER_PIN 13 // New Hardware Assignment

#define EEPROM_SIZE 4 
#define uS_TO_S_FACTOR 1000000ULL  
#define TIME_TO_SLEEP  60         

void setup() {
  Serial.begin(9600);
  EEPROM.begin(EEPROM_SIZE); 
  
  Serial.println("\n--- ESP32 Production Booting ---");

  // Initialize Sensor & Alert Hardware
  pinMode(DHTPIN, INPUT_PULLUP);  
  dht.begin();                    
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW); // Keep quiet initially
  
  // Initialize OLED Display
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { 
    Serial.println(F("OLED allocation failed"));
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  Serial.println("Waiting for sensor acquisition window...");
  delay(2000); 

  float lastTransmittedTemp;
  EEPROM.get(0, lastTransmittedTemp);

  if (isnan(lastTransmittedTemp) || lastTransmittedTemp < -40.0 || lastTransmittedTemp > 80.0) {
    Serial.println("Status: Initializing Flash Memory Baseline to 17.0°C");
    lastTransmittedTemp = 17.0;
    EEPROM.put(0, lastTransmittedTemp);
    EEPROM.commit();
  } else {
    Serial.println("Status: Resumed (Retrieved Last Sent from Flash Memory)");
  }
  
  // Read Sensor Data
  float currentTemp = dht.readTemperature();

  if (!isnan(currentTemp)) {
    float deltaT = fabs(currentTemp - lastTransmittedTemp); 
    Serial.printf("Current Temp: %.1f°C | Last Sent: %.1f°C | Delta: %.1f°C\n", currentTemp, lastTransmittedTemp, deltaT);
    
    // Transceiver, Display, & Audible Alert Evaluation
    if (deltaT >= 1.0) {
      Serial.println("Action: Threshold breached! Activating Local UI, Buzzer, & Network...");
      

      // 1. Local OLED Alert Update
      display.clearDisplay();
      display.setTextSize(1);
      display.setCursor(0, 0);
      display.println("TEMP ALERT!");
      display.setTextSize(2);
      display.setCursor(0, 20);
      display.print(currentTemp, 1);
      display.println(" C");
      display.display(); 

      
      // 2. Universal Audible Alert Sequence (3 Seconds)
      digitalWrite(BUZZER_PIN, HIGH); // Turn the buzzer fully ON
      delay(3000);                    // Maintain power for 3 seconds
      digitalWrite(BUZZER_PIN, LOW);  // Turn the buzzer fully OFF     // Turn off buzzer

      // 3. Cloud Transmission Stack
      WiFi.begin(ssid, pass);
      int retries = 0;
      while (WiFi.status() != WL_CONNECTED && retries < 20) {
        delay(500);
        Serial.print(".");
        retries++;
      }
      Serial.println();

      if (WiFi.status() == WL_CONNECTED) {
        Serial.println("Connected to Wi-Fi. Establishing Blynk Session...");
        Blynk.config(auth);
        
        if (Blynk.connect(5000)) { 
          Blynk.virtualWrite(V1, currentTemp);
          Blynk.run(); 
          
          delay(1000); // Transmission buffer safety window
          
          lastTransmittedTemp = currentTemp; 
          EEPROM.put(0, lastTransmittedTemp);
          EEPROM.commit();
          
          Serial.println("SUCCESS: Cloud transmission complete.");
        }
        WiFi.disconnect(true);
      }
      
      // Keep alert visible on screen for an additional 2 seconds before sleep
      delay(2000);
      
    } else {
      Serial.println("Action: Temperature stable. UI and peripherals remain dormant.");
    }
  } else {
    Serial.println("Error: Sensor read failed.");
  }

  // Clear display screen to conserve battery during Deep Sleep
  display.clearDisplay();
  display.display();

  Serial.println("Entering deep sleep state...");
  Serial.flush(); 
  
  esp_sleep_enable_timer_wakeup(TIME_TO_SLEEP * uS_TO_S_FACTOR);
  esp_deep_sleep_start(); 
}

void loop() {
  // Unused. Loop context governed via Deep Sleep programmatic resets.
}
