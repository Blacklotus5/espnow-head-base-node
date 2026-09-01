#include <esp_now.h>
#include <WiFi.h>

// --- Wi-Fi Credentials ---
const char* ssid = "espnow";
const char* password = "architwifi7";

typedef struct struct_message {
    float pitch;
} struct_message;

struct_message myData;

// A volatile flag to let the main loop know new data arrived safely
volatile bool newDataReceived = false; 

// --- FIX 1: Updated Callback Signature for ESP32 Core 3.x ---
void OnDataRecv(const esp_now_recv_info_t *esp_now_info, const uint8_t *incomingData, int len) {
  // Quickly copy the memory and get out of the callback
  memcpy(&myData, incomingData, sizeof(myData));
  
  // Flag that new data is ready to be printed
  newDataReceived = true; 
}

void setup() {
  Serial.begin(115200); // USB Debug
  
  // Serial2: RX=16, TX=17 for communicating with STM32
  Serial2.begin(115200, SERIAL_8N1, 16, 17);
  
  // --- 1. Initialize Wi-Fi ---
  WiFi.mode(WIFI_STA);
  Serial.print("Connecting to Wi-Fi");
  WiFi.begin(ssid, password);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi Connected!");
  Serial.print("My MAC Address: ");
  Serial.println(WiFi.macAddress()); 

  // --- 2. Initialize ESP-NOW ---
  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }
  
  // --- 3. Register Receive Callback ---
  esp_now_register_recv_cb(OnDataRecv);
}

void loop() {
  // --- FIX 2: Safely handle Serial printing outside the Wi-Fi callback ---
  if (newDataReceived) {
    // Forward to STM32 over Hardware Serial 2
    Serial2.print(myData.pitch);
    Serial2.print('\n');
    
    // Reset the flag until the next packet arrives
    newDataReceived = false; 
  }
  
  // Keep the loop running fast so it can catch flags instantly
  delay(1); 
}