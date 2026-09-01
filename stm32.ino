#include <Servo.h>

// --- FIX: Explicitly define Serial1 pins for the STM32duino core ---
HardwareSerial Serial1(PA10, PA9); // RX = PA10 (D2), TX = PA9 (D8)

// Initialize the servo object
Servo headTrackingServo;

// Define pins based on the Nucleo-G491RE pinout
const int servoPin = PA0; 

// The ESP32 is transmitting on 115200 baud
const long baudRate = 115200;

void setup() {
  // Initialize the main USB serial for debugging (view in Serial Monitor)
  Serial.begin(baudRate);
  
  // Initialize Hardware Serial 1 for ESP32 communication
  Serial1.begin(baudRate);
  
  // Attach the servo to PA0
  headTrackingServo.attach(servoPin);
  
  // Set servo to the center position (90 degrees) initially
  headTrackingServo.write(90); 
  
  Serial.println("STM32 Receiver Initialized. Waiting for ESP32 data...");
}

void loop() {
  // Check if data is arriving from the ESP32 via UART (Serial1)
  if (Serial1.available() > 0) {
    
    // Read the incoming string until the newline character ('\n')
    String incomingData = Serial1.readStringUntil('\n');
    
    // Convert the string to a floating-point number
    float pitchAngle = incomingData.toFloat();
    
    // The MPU6050 pitch generally ranges from -90 to +90 degrees.
    // The SG90 servo expects an angle between 0 and 180 degrees.
    // We map the raw pitch to the servo's physical range.
    int servoAngle = map(pitchAngle, -90, 90, 0, 180);
    
    // Constrain the values to prevent the servo from grinding against its physical limits
    servoAngle = constrain(servoAngle, 0, 180);
    
    // Command the servo to move
    headTrackingServo.write(servoAngle);
    
    // Print debug data to the computer's Serial Monitor
    Serial.print("Raw Pitch: ");
    Serial.print(pitchAngle);
    Serial.print(" | Mapped Servo Angle: ");
    Serial.println(servoAngle);
  }
}