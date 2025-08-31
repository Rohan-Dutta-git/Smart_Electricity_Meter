/*
  ESP32 Electricity Meter Monitor

  This sketch uses a Light-Dependent Resistor (LDR) to count blinks from an
  electricity meter's LED and sends the data to ThingSpeak for analysis.

  The data fields on ThingSpeak will be:
  - Field 1: Total Blinks (Pulses)
  - Field 2: Total Units Consumed (kWh)
  - Field 3: Estimated Electricity Bill

  Required Libraries:
  - WiFi.h
  - ThingSpeak.h

  Before uploading, please fill in your credentials and meter details below.
*/

#include <WiFi.h>
#include <ThingSpeak.h>

// --- USER CONFIGURATION ---
// Replace with your Wi-Fi network credentials
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Replace with your ThingSpeak channel and API key
unsigned long const CHANNEL_ID = 00000; // Your Channel ID
const char* WRITE_API_KEY = "YOUR_WRITE_API_KEY";

// Define the analog pin the LDR is connected to.
// Based on the diagram, this is GPIO 34.
const int LDR_PIN = 34;

// The threshold value to detect a "blink".
// You may need to adjust this based on your LDR and lighting conditions.
// A good way to find this is to use the Serial Monitor to find the
// readings when the LED is off and when it is blinking, then pick a value
// in between them.
const int LDR_THRESHOLD = 500;

// Meter-specific constants for calculation
// Find this value on your electricity meter (e.g., 6400 imp/kWh)
const float PULSES_PER_KWH = 6400.0;
// Your cost per unit (e.g., 5.50 for $5.50 per kWh)
const float COST_PER_UNIT = 5.50; 

// --- END OF USER CONFIGURATION ---

// Variables for counting blinks and calculating usage
volatile unsigned long blinkCount = 0;
float totalUnits = 0.0;
float estimatedBill = 0.0;
int lastLdrValue = 0;

// Variables for timing the updates to ThingSpeak
unsigned long lastUpdateTime = 0;
const unsigned long UPDATE_INTERVAL = 60000; // Update every 60 seconds

// Wi-Fi client object
WiFiClient client;

void setup() {
  Serial.begin(115200);

  // Set the LDR pin as an input
  pinMode(LDR_PIN, INPUT);

  Serial.println("Connecting to Wi-Fi...");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWi-Fi connected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  ThingSpeak.begin(client);
}

void loop() {
  // Read the current analog value from the LDR pin
  int currentLdrValue = analogRead(LDR_PIN);

  // Check for a rising edge (transition from below to above the threshold)
  if (currentLdrValue > LDR_THRESHOLD && lastLdrValue <= LDR_THRESHOLD) {
    blinkCount++;
    
    // Calculate units and bill with each blink
    totalUnits = (float)blinkCount / PULSES_PER_KWH;
    estimatedBill = totalUnits * COST_PER_UNIT;

    Serial.println("--------------------------------");
    Serial.println("Blink detected!");
    Serial.print("Total Blinks: ");
    Serial.println(blinkCount);
    Serial.print("Total Units (kWh): ");
    Serial.println(totalUnits, 4); // Print with 4 decimal places
    Serial.print("Estimated Bill: $");
    Serial.println(estimatedBill, 2); // Print with 2 decimal places
    Serial.println("--------------------------------");
  }

  // Update the last LDR value for the next loop
  lastLdrValue = currentLdrValue;

  // Check if it's time to send data to ThingSpeak
  if (millis() - lastUpdateTime >= UPDATE_INTERVAL) {
    Serial.println("Updating ThingSpeak...");

    // Write data to multiple fields
    ThingSpeak.setField(1, blinkCount);
    ThingSpeak.setField(2, totalUnits);
    ThingSpeak.setField(3, estimatedBill);
    
    int responseCode = ThingSpeak.writeFields(CHANNEL_ID, WRITE_API_KEY);

    if (responseCode == 200) {
      Serial.println("ThingSpeak update successful!");
    } else {
      Serial.print("ThingSpeak update failed. Error code: ");
      Serial.println(responseCode);
    }

    // Reset the timer
    lastUpdateTime = millis();
  }
}
