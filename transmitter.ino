#include <esp_now.h>
#include <WiFi.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

// --- Wi-Fi Credentials ---
const char* ssid = "espnow";
const char* password = "architwifi7";

// --- ESP-NOW Settings ---
// UPDATED: Added your Base Node MAC address here
uint8_t broadcastAddress[] = {0x68, 0x25, 0xDD, 0x33, 0xBF, 0x1C}; 

typedef struct struct_message {
    float pitch;
} struct_message;

struct_message myData;
esp_now_peer_info_t peerInfo;

Adafruit_MPU6050 mpu;

void setup() {
  Serial.begin(115200);

  // --- 1. Initialize MPU6050 ---
  if (!mpu.begin()) {
    Serial.println("Failed to find MPU6050 chip! Check wiring.");
    while (1) { delay(10); } 
  }
  Serial.println("MPU6050 Found!");
  
  mpu.setAccelerometerRange(MPU6050_RANGE_2_G);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  // --- 2. Initialize Wi-Fi ---
  WiFi.mode(WIFI_STA);
  Serial.print("Connecting to Wi-Fi");
  WiFi.begin(ssid, password);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi Connected!");
  
  // --- 3. Get Router's Wi-Fi Channel to sync ESP-NOW ---
  int32_t wifiChannel = WiFi.channel();

  // --- 4. Initialize ESP-NOW ---
  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }

  // --- 5. Register Peer on the SAME Channel ---
  memcpy(peerInfo.peer_addr, broadcastAddress, 6);
  peerInfo.channel = wifiChannel; 
  peerInfo.encrypt = false;
  
  if (esp_now_add_peer(&peerInfo) != ESP_OK){
    Serial.println("Failed to add peer");
    return;
  }
}

void loop() {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  // Simple Pitch Calculation
  myData.pitch = atan2(-a.acceleration.x, sqrt(a.acceleration.y * a.acceleration.y + a.acceleration.z * a.acceleration.z)) * 180.0 / PI;

  // Send the data via ESP-NOW to the Base Node
  esp_err_t result = esp_now_send(broadcastAddress, (uint8_t *) &myData, sizeof(myData));
  
  // Print for local debugging
  Serial.print("Sending Pitch: ");
  Serial.println(myData.pitch);
  
  delay(50); 
}