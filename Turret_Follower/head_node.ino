#include <esp_now.h>
#include <WiFi.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_MPU6050.h>
#include <QMC5883LCompass.h>

// --- CREDENTIALS & MAC ---
const char* ssid = "espnow";
const char* password = "architwifi7";
uint8_t broadcastAddress[] = {0x68, 0x25, 0xDD, 0x33, 0xBF, 0x1C}; // Receiver MAC updated

// Send only the calculated angles
typedef struct struct_message {
    float pitch;
    float yaw;
} struct_message;

struct_message myData;
esp_now_peer_info_t peerInfo;

Adafruit_MPU6050 mpu;
QMC5883LCompass compass;

unsigned long lastTime = 0;
float filteredPitch = 0;
float filteredYaw = 0;

void setup() {
  Serial.begin(115200);

  // Lock the I2C bus to pins 21 (SDA) and 22 (SCL)
  Wire.begin(21, 22);

  // Initialize MPU6050
  if (!mpu.begin()) {
    Serial.println("Failed to find MPU6050!");
    while (1) { delay(10); } 
  }
  mpu.setAccelerometerRange(MPU6050_RANGE_2_G);
  mpu.setGyroRange(MPU6050_RANGE_250_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  // Initialize QMC5883L
  compass.init();
  Serial.println("QMC5883L Initialized");

  // Wi-Fi Setup
  WiFi.mode(WIFI_STA);
  Serial.print("Connecting to Wi-Fi");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500); Serial.print(".");
  }
  Serial.println("\nWi-Fi Connected!");

  int32_t wifiChannel = WiFi.channel();

  // ESP-NOW Setup
  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }

  memcpy(peerInfo.peer_addr, broadcastAddress, 6);
  peerInfo.channel = wifiChannel;  
  peerInfo.encrypt = false;
  esp_now_add_peer(&peerInfo);

  lastTime = millis();
}

void loop() {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);
  
  // Read the QMC5883L compass
  compass.read();

  float dt = (millis() - lastTime) / 1000.0;
  lastTime = millis();

  // 1. Calculate raw angles
  // Pitch from Accelerometer
  float accelPitch = atan2(-a.acceleration.x, sqrt(a.acceleration.y * a.acceleration.y + a.acceleration.z * a.acceleration.z)) * 180.0 / PI;
  
  // Yaw from Magnetometer (Raw X and Y data)
  float magX = compass.getX();
  float magY = compass.getY();
  float magYaw = atan2(magY, magX) * 180.0 / PI;

  // Gyro rates
  float gyroPitchRate = g.gyro.y * 180.0 / PI;
  float gyroYawRate = g.gyro.z * 180.0 / PI;

  // 2. Apply Complementary Filter
  filteredPitch = 0.98 * (filteredPitch + gyroPitchRate * dt) + 0.02 * accelPitch;
  filteredYaw = 0.98 * (filteredYaw + gyroYawRate * dt) + 0.02 * magYaw;

  // Package the data
  myData.pitch = filteredPitch;
  myData.yaw = filteredYaw;

  // Send the data via ESP-NOW
  esp_now_send(broadcastAddress, (uint8_t *) &myData, sizeof(myData));
  
  // --- PRINT TO SERIAL MONITOR ---
  Serial.print("Sending Pitch: ");
  Serial.print(myData.pitch);
  Serial.print(" | Sending Yaw: ");
  Serial.println(myData.yaw);

  delay(20); 
}