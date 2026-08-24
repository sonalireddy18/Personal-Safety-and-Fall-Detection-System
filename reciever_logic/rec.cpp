#include <Arduino.h>
#include <SPI.h>
#include <LoRa.h>

// --- PIN DEFINITIONS ---
#define SCK_PIN   4
#define MISO_PIN  5
#define MOSI_PIN  6
#define SS_PIN    7
#define RST_PIN   1
#define DIO0_PIN  10

#define INTERNAL_LED 8    
#define SWITCH_PIN   2    

// --- FHSS SETTINGS ---
const long hopFrequencies[3] = {433000000, 433400000, 433800000};
int currentHopIndex = 0;
unsigned long lastHopTime = 0;
const unsigned long scanInterval = 80; 

// --- STROBE SETTINGS ---
float currentStrobeFreq = 8.0;
unsigned long lastStrobeToggle = 0;
unsigned long lastFreqCycle = 0;
bool ledState = false;
bool lastStrobeState = false; 
bool receiveLock = false; // Prevents strobe noise during decoding

unsigned long lastPrintTime = 0;
const unsigned long printInterval = 2000; 

void handleOffensiveStrobe() {
  // If we are currently receiving a packet, keep the LED OFF to stop EMI
  if (receiveLock) {
    digitalWrite(INTERNAL_LED, LOW);
    return;
  }

  bool currentState = (digitalRead(SWITCH_PIN) == LOW);

  // Transition Detection: Reset when switch is flipped ON
  if (currentState == true && lastStrobeState == false) {
    currentStrobeFreq = 8.0;
    ledState = true;
    digitalWrite(INTERNAL_LED, HIGH);
    lastStrobeToggle = millis();
    lastFreqCycle = millis();
  }

  if (currentState) {
    unsigned long now = millis();
    if (now - lastFreqCycle > 500) {
      currentStrobeFreq += 0.5;
      if (currentStrobeFreq > 18.0) currentStrobeFreq = 8.0;
      lastFreqCycle = now;
    }

    unsigned long toggleInterval = (1000.0 / currentStrobeFreq) / 2;
    if (now - lastStrobeToggle >= toggleInterval) {
      ledState = !ledState;
      digitalWrite(INTERNAL_LED, ledState);
      lastStrobeToggle = now;
    }
  } else {
    digitalWrite(INTERNAL_LED, LOW);
  }
  lastStrobeState = currentState;
}

void setup() {
  Serial.begin(115200);
  delay(2000); 
  pinMode(INTERNAL_LED, OUTPUT);
  pinMode(SWITCH_PIN, INPUT_PULLUP);

  SPI.begin(SCK_PIN, MISO_PIN, MOSI_PIN, SS_PIN);
  LoRa.setSPI(SPI);
  LoRa.setPins(SS_PIN, RST_PIN, DIO0_PIN);

  if (!LoRa.begin(hopFrequencies[0])) {
    Serial.println("LoRa Failed");
    while (1);
  }
}

void loop() {
  handleOffensiveStrobe();

  int packetSize = LoRa.parsePacket();
  
  if (packetSize) {
    // 1. SET LOCK: Immediately stop LED to clean up the power rail
    receiveLock = true;
    digitalWrite(INTERNAL_LED, LOW); 

    int currentRSSI = LoRa.packetRssi();
    float frequencyMHz = hopFrequencies[currentHopIndex] / 1000000.0;

    Serial.println("\n/*****************************************/");
    Serial.print("  INCOMING SOS ON CHANNEL: "); 
    Serial.print(frequencyMHz, 1); Serial.println(" MHz");
    Serial.println("DECODED PAYLOAD:");
    
    // 2. Decode while electrical noise is at a minimum
    while (LoRa.available()) {
      Serial.print((char)LoRa.read());
    }
    
    Serial.println("\n-----------------------------------------");
    Serial.print("RSSI: "); Serial.print(currentRSSI); Serial.println(" dBm");
    Serial.println("/*****************************************/\n");
    
    // 3. RELEASE LOCK: Let the strobe resume
    receiveLock = false; 
    lastPrintTime = millis(); 

  } else {
    if (millis() - lastHopTime >= scanInterval) {
      currentHopIndex = (currentHopIndex + 1) % 3;
      LoRa.setFrequency(hopFrequencies[currentHopIndex]);
      lastHopTime = millis();
    }

    if (millis() - lastPrintTime >= printInterval) {
      Serial.print("Scanning... [");
      Serial.print(hopFrequencies[currentHopIndex] / 1000000.0, 1);
      Serial.print(" MHz] | Strobe: ");
      Serial.println((digitalRead(SWITCH_PIN) == LOW) ? "ON" : "OFF");
      lastPrintTime = millis();
    }
  }
}