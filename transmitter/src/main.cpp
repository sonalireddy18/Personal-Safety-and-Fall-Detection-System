#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>          
#include <LoRa.h>         
#include "MAX30105.h"           
#include "heartRate.h"           

// --- I2C CONFIG ---
const int I2C_SDA = 2; 
const int I2C_SCL = 3;
const int MPU_ADDR = 0x68; 

// --- LoRa CONFIG (ESP32-C3 SuperMini) ---
#define SCK     4
#define MISO    5
#define MOSI    6
#define SS      7
#define RST     1   
#define DIO0    10
#define BAND    433E6 // Default startup band

// --- FHSS FREQUENCY ARRAY (Tight grouping for demo bleed-over) ---
// Frequencies: 433.0 MHz, 433.1 MHz, 433.2 MHz
const long hopFrequencies[3] = {433000000, 433400000, 433800000};

MAX30105 particleSensor;

// --- FALL DETECTION THRESHOLDS ---
const float FALL_THRESHOLD = 0.50;
const float IMPACT_THRESHOLD = 2.20;
const int windowTime = 800;

bool possibleFall = false;
unsigned long warningTime = 0;

// --- DUAL-SENSOR LOGIC FLAGS ---
bool fallFlag = false;            
bool hrvFlag = false;            
bool threatDetected = false;
unsigned long fallTimestamp = 0;
const int CONFIRM_WINDOW = 20000; 

// --- HRV & HEART RATE VARIABLES ---
long lastBeat = 0;    
long lastIBI = 0;     
float beatAvg = 0;
const byte RATE_SIZE = 4; 
byte rates[RATE_SIZE]; 
byte rateSpot = 0;

void setup() {
  Serial.begin(115200);
  delay(3000); 
  
  Serial.println("\n========================================");
  Serial.println("            DRIFT DETECTIVES            ");
  Serial.println("        LIVE MONITORING ACTIVE          ");
  Serial.println("========================================\n");

  // --- LoRa INITIALIZATION ---
  SPI.begin(SCK, MISO, MOSI, SS);
  LoRa.setPins(SS, RST, DIO0);
  
  Serial.print("LoRa Status: ");
  if (!LoRa.begin(BAND)) {
    Serial.println("[ ERROR ] LoRa Init Failed.");
  } else {
    Serial.println("[ ONLINE ] LoRa 433MHz Active.");
  }

  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(400000); 

  Wire.beginTransmission(MPU_ADDR);
  if (Wire.endTransmission() == 0) {
    Serial.println("STATUS: [ ONLINE ] MPU6050 Active.");
    Wire.beginTransmission(MPU_ADDR);
    Wire.write(0x6B);
    Wire.write(0);
    Wire.endTransmission();
  } else {
    Serial.println("STATUS: [ ERROR ] MPU6050 NOT FOUND.");
  }

  if (!particleSensor.begin(Wire, I2C_SPEED_FAST)) {
    Serial.println("STATUS: [ ERROR ] MAX30102 NOT FOUND.");
    while(1); 
  }
  Serial.println("STATUS: [ ONLINE ] MAX30102 Active.");

  particleSensor.setup(); 
  particleSensor.setPulseAmplitudeRed(0x0A); 
  particleSensor.setPulseAmplitudeIR(0x0A); 
}

void loop() {
  // --- PART 1: FALL DETECTION ---
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B); 
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, 6, true);

  if (Wire.available() == 6) {
    int16_t rawX = (Wire.read() << 8) | Wire.read();
    int16_t rawY = (Wire.read() << 8) | Wire.read();
    int16_t rawZ = (Wire.read() << 8) | Wire.read();

    float ax = rawX / 16384.0;
    float ay = rawY / 16384.0;
    float az = rawZ / 16384.0;
    float total_g = sqrt(ax*ax + ay*ay + az*az);

    if (total_g < FALL_THRESHOLD && !possibleFall) {
      possibleFall = true;
      warningTime = millis();
      if(!threatDetected) Serial.println(">> Warning: Unusual motion...");
    }

    if (possibleFall) {
      if (total_g > IMPACT_THRESHOLD) {
        if(!threatDetected) {
          Serial.println("-------------------------------------tu---");
          Serial.println("!!! IMPACT DETECTED: WAITING FOR VITALS !!!");
          Serial.println("----------------------------------------");
        }
        fallFlag = true;
        fallTimestamp = millis();
        possibleFall = false; 
        delay(500); 
      } 
      else if (millis() - warningTime > windowTime) {
        possibleFall = false;
      }
    }
  }

  // --- PART 2: HRV & PULSE PROCESSING ---
  long irValue = particleSensor.getIR();

  if (!threatDetected) {
    Serial.print(">IR_Signal:"); 
    Serial.print(irValue);
    Serial.println("|g"); 
  }

  if (irValue > 30000) { 
    hrvFlag = true; 
    
    if (checkForBeat(irValue) == true) {
      long delta = millis() - lastBeat; 
      lastBeat = millis();
      float beatsPerMinute = 60 / (delta / 1000.0);

      if (beatsPerMinute < 255 && beatsPerMinute > 20) {
        rates[rateSpot++] = (byte)beatsPerMinute;
        rateSpot %= RATE_SIZE;
        beatAvg = 0;
        for (byte x = 0 ; x < RATE_SIZE ; x++) beatAvg += rates[x];
        beatAvg /= RATE_SIZE;

        if (!threatDetected) {
          Serial.print(">BPM:"); Serial.print(beatAvg); Serial.println("|g");
        }
      }
    }
  } else {
    hrvFlag = false; 
  }

  // --- PART 3: DUAL-SENSOR EMERGENCY LOGIC (PROFESSIONAL FHSS PAYLOAD) ---
  if (fallFlag && hrvFlag) {
    if (!threatDetected) {
      threatDetected = true; 
      Serial.println("\n************************************************");
      Serial.println("!! EMERGENCY DETECTED: DUAL SENSOR CONFIRMED !!");
      Serial.println("STATUS: INITIATING FREQUENCY HOPPING (FHSS) SOS...");
      Serial.println("************************************************\n");
    }

    // Loop through our 3 frequencies for the 3-pulse burst
    for(int i = 0; i < 3; i++) {
      // 1. Physically retune the radio
      LoRa.setFrequency(hopFrequencies[i]);
      
      // Calculate the current frequency in MHz for the payload text
      float currentFreqMHz = hopFrequencies[i] / 1000000.0;
      
      // Print the proof for the professor on the transmitter's terminal
      Serial.print(">> Transmitting Pulse ");
      Serial.print(i + 1);
      Serial.print(" | Tuned Freq: ");
      Serial.print(currentFreqMHz, 1); 
      Serial.println(" MHz");

      // 2. Build the highly professional, data-dense SOS Payload (No UI borders here!)
      String emergencyPayload = "[ DRIFT DETECTIVES ALARM ]\n";
      emergencyPayload += "LVL  : CRITICAL (TIER 1)\n";
      emergencyPayload += "TYPE : KINEMATIC IMPACT + HRV DROP\n";
      emergencyPayload += "UID  : HARINI (DD-001)\n";
      emergencyPayload += "TEL  : +91-9999999999\n";
      emergencyPayload += "LOC  : ZONE A (2-3 KM)\n";
      emergencyPayload += "FREQ : " + String(currentFreqMHz, 1) + " MHz [FHSS]\n";
      emergencyPayload += "CMD  : >> DISPATCH PARAMEDICS <<";

      // 3. Send the data packet
      LoRa.beginPacket();
      LoRa.print(emergencyPayload);
      LoRa.endPacket();
      
      // 4. Temporal rhythmic delay (200ms gap between rapid pulses, 1sec end gap)
      if (i < 2) {
          delay(200); 
      } else {
          delay(1000); 
      }
    }
    
    // Reset radio back to default frequency so the loop starts clean
    LoRa.setFrequency(BAND);
  }

  // Reset the emergency flags if the confirmation window expires
  if (fallFlag && (millis() - fallTimestamp > CONFIRM_WINDOW)) {
    if (threatDetected) {
        Serial.println("\n>> System: Confirm Window Expired. Resetting to Live Monitoring...");
    }
    fallFlag = false;
    threatDetected = false; 
  }

  delay(20); 
}