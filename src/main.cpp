#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <LoRa.h>
#include "MAX30105.h" // Required: SparkFun MAX3010x library

// --- HARDWARE CONFIGURATION ---
const int MPU_ADDR = 0x68; 
const int I2C_SDA = 21; // GPIO 21 as per your hardware update
const int I2C_SCL = 9;

const int LORA_SCK = 4;
const int LORA_MISO = 5;
const int LORA_MOSI = 6;
const int LORA_SS = 7;
const int LORA_RST = 10;
const int LORA_DIO0 = 2;

// --- SENSOR OBJECTS ---
MAX30105 pulseSensor;

// --- DETECTION LOGIC ---
const float FALL_THRESHOLD = 0.35;   
const float IMPACT_THRESHOLD = 2.8;  
bool possible_fall = false;
bool hrv_threat = false; // Multi-sensor decision flag 

// --- COMMUNICATION LOGIC ---
long hopping_channels[] = {433100000, 433500000, 434000000}; 
int current_channel = 0;

/**
 * Function: Rhythmic RF-Beacon SOS [cite: 25]
 */
void triggerRhythmicSOS() {
  Serial.println("--- ACTIVATING RHYTHMIC SOS BEACON ---");
  for (int i = 0; i < 3; i++) {
    long freq = hopping_channels[current_channel];
    LoRa.setFrequency(freq);
    
    LoRa.beginPacket();
    LoRa.print("TEAM7_SOS_ALERT_CRITICAL"); // SOS Signal [cite: 9]
    LoRa.endPacket();

    current_channel = (current_channel + 1) % 3;
    delay(300); // Temporal-Patterned Signaling [cite: 25, 28]
  }
}

void setup() {
  Serial.begin(115200);
  delay(5000); 
  Serial.println("\n--- DRIFT DETECTIVES: Integrated Safety Device --- ");

  // 1. I2C Initialization (GPIO 21 & 9)
  pinMode(I2C_SDA, INPUT_PULLUP); 
  pinMode(I2C_SCL, INPUT_PULLUP); 
  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(100000); 
  delay(500);

  // 2. MPU6050 Setup
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B); 
  Wire.write(0);    
  if (Wire.endTransmission() != 0) {
    Serial.println("CRITICAL: MPU6050 Missing!");
    while(1);
  }
  Serial.println("MPU6050: ONLINE.");

  // 3. MAX30102 HRV Setup [cite: 16, 41]
  if (!pulseSensor.begin(Wire, I2C_SPEED_FAST)) {
    Serial.println("CRITICAL: MAX30102 Missing!");
    while(1);
  }
  pulseSensor.setup(); // Configures sensor for heart rate/HRV monitoring [cite: 18]
  Serial.println("MAX30102: ONLINE.");

  // 4. LoRa Initialization
  LoRa.setPins(LORA_SS, LORA_RST, LORA_DIO0);
  if (!LoRa.begin(433E6)) {
    Serial.println("CRITICAL: LoRa Module failed!");
    while (1);
  }
  LoRa.setSyncWord(0x12); 
  LoRa.setTxPower(17); 
  Serial.println("LoRa: ONLINE.");
}

void loop() {
  // --- PART A: Motion & Fall Detection [cite: 20, 52] ---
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

    if (total_g < FALL_THRESHOLD) {
      possible_fall = true;
    }
  }

  // --- PART B: HRV & Heart Rate Monitoring [cite: 41, 42] ---
  long irValue = pulseSensor.getIR();
  
  // Logic: Detect if heart rate is extremely low/abnormal (possible unconsciousness) [cite: 45, 50]
  // or sudden spikes indicating fear/panic.
  if (irValue > 50000) { // Finger detected
      // For testing: simulate threat if IR value deviates from stable range
      // In production, use HRV algorithm here.
      if (irValue < 70000 || irValue > 120000) { 
          hrv_threat = true; 
      } else {
          hrv_threat = false;
      }
  }

  // --- PART C: Multi-Sensor Decision Loop [cite: 65, 68] ---
  // SOS triggers ONLY if motion impact occurs AND HRV signals danger
  if (possible_fall && hrv_threat) {
    Serial.println("!!! MULTI-SENSOR THREAT CONFIRMED !!!");
    triggerRhythmicSOS(); 
    
    // Reset flags and enter cooldown
    possible_fall = false; 
    hrv_threat = false;
    delay(10000); 
  }

  delay(150); // Feedback loop frequency [cite: 40, 58]
}