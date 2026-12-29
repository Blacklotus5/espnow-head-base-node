#include <esp_now.h>
#include <WiFi.h>

// --- CREDENTIALS ---
const char* ssid = "espnow";
const char* password = "architwifi7";

// --- DATA STRUCTURE ---
// This MUST match the headset's structure exactly
typedef struct struct_message {
    float pitch;
    float yaw;
} struct_message;

struct_message myData;
volatile bool newDataReceived = false;

// --- ESP-NOW CALLBACK ---
void OnDataRecv(const esp_now_recv_info_t *esp_now_info, const uint8_t *incomingData, int len) {
  // Quickly copy the incoming memory into our struct
  memcpy(&myData, incomingData, sizeof(myData));
  newDataReceived = true;
}

void setup() {
  // USB Debugging (Monitor)
  Serial.begin(115200);
  
  // Hardware UART to STM32 (TX=17, RX=16)
  Serial2.begin(115200, SERIAL_8N1, 16, 17); 

  // Connect to Wi-Fi to lock onto the correct radio channel
  WiFi.mode(WIFI_STA);
  Serial.print("Connecting to Wi-Fi");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500); 
    Serial.print(".");
  }
  Serial.println("\nWi-Fi Connected!");
  Serial.print("Base Station MAC: ");
  Serial.println(WiFi.macAddress());

  // Initialize ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }
  
  // Register the receive function
  esp_now_register_recv_cb(OnDataRecv);
  
  Serial.println("Base Station Ready. Forwarding data to STM32...");
}

void loop() {
  if (newDataReceived) {
    // Send the two angles separated by a comma.
    // The .println adds the '\n' newline character that tells the STM32 to stop reading and move the servos.
    Serial2.print(myData.pitch, 2); 
    Serial2.print(",");
    Serial2.println(myData.yaw, 2); 
    
    // Reset flag until next packet
    newDataReceived = false;
  }
}