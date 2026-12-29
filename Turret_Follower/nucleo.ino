#include <Servo.h>

// Use a unique name to prevent conflicts with STM32's internal 'Serial1' macro
HardwareSerial ReceiverSerial(PA10, PA9); // RX = D2, TX = D8

Servo panServo;
Servo tiltServo;
const int panPin = PA0;  // Analog A0
const int tiltPin = PA1; // Analog A1

float smoothYaw = 90.0f;
float smoothPitch = 90.0f;

void setup() {
  Serial.begin(115200);         // To PC Serial Monitor
  ReceiverSerial.begin(115200); // From ESP32 Base Station
  
  panServo.attach(panPin);
  tiltServo.attach(tiltPin);
  
  panServo.write(90);
  tiltServo.write(90);
  
  Serial.println("STM32 Ready. Waiting for data from ESP32...");
  Serial.println("--------------------------------------------------");
}

void loop() {
  // Check if data is arriving on the RX pin (PA10/D2)
  if (ReceiverSerial.available() > 0) {
    
    // Read the data
    String incomingData = ReceiverSerial.readStringUntil('\n');
    
    // CRITICAL FIX: Trim whitespace and invisible '\r' carriage returns
    incomingData.trim(); 
    
    // --- DEBUG STEP 1: Print the raw string exactly as received ---
    Serial.print("Raw String Received: [");
    Serial.print(incomingData);
    Serial.println("]");
    
    float pitch = 0.0f;
    float yaw = 0.0f;
    
    // Extract the two incoming variables
    int parsed = sscanf(incomingData.c_str(), "%f,%f", &pitch, &yaw);

    // --- DEBUG STEP 2: Check if sscanf successfully found two numbers ---
    if (parsed != 2) {
      Serial.println("ERROR: Failed to parse two numbers from the string.");
      return; // Skip the rest of the loop and wait for the next packet
    }
    
    // If we reach here, parsing was successful!
    
    // Map angles (-90 to +90 degrees) to Servo range (0 to 180)
    // Using (long) cast to ensure the map function handles the floats properly
    int targetPan = map((long)yaw, -90, 90, 0, 180);
    int targetTilt = map((long)pitch, -90, 90, 0, 180);

    // Low-pass filter to make movements completely fluid
    smoothYaw = 0.8f * smoothYaw + 0.2f * targetPan;
    smoothPitch = 0.8f * smoothPitch + 0.2f * targetTilt;

    // Prevent servos from attempting to move past their mechanical stops
    int finalPan = constrain((int)smoothYaw, 0, 180);
    int finalTilt = constrain((int)smoothPitch, 0, 180);

    panServo.write(finalPan);
    tiltServo.write(finalTilt);
    
    // --- DEBUG STEP 3: Print the math and final servo commands ---
    Serial.print("Parsed Pitch: "); 
    Serial.print(pitch);
    Serial.print(" | Parsed Yaw: "); 
    Serial.print(yaw);
    Serial.print("  -->  Pan Servo: "); 
    Serial.print(finalPan);
    Serial.print(" | Tilt Servo: "); 
    Serial.println(finalTilt);
    Serial.println("-");
  }
}