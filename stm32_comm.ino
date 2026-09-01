#include <Servo.h>

HardwareSerial SerialDebug(PA3, PA2);
Servo myServo;

char buffer[20];
int bufIndex = 0;

void setup() {
  SerialDebug.begin(115200);
  Serial1.begin(115200);

  myServo.attach(PA8);

  SerialDebug.println("Servo Test Ready");
}

void loop() {
  while (Serial1.available()) {
    char c = Serial1.read();

    if (c == '\n') {
      buffer[bufIndex] = '\0';
      processData(buffer);
      bufIndex = 0;
    } else {
      if (bufIndex < 19) buffer[bufIndex++] = c;
    }
  }
}

// Simple number parser
float parseNumber(char *str) {
  float result = 0;
  float fraction = 0.1;
  int sign = 1;
  bool decimal = false;

  if (*str == '-') {
    sign = -1;
    str++;
  }

  while (*str) {
    if (*str == '.') decimal = true;
    else if (*str >= '0' && *str <= '9') {
      if (!decimal) result = result * 10 + (*str - '0');
      else {
        result += (*str - '0') * fraction;
        fraction *= 0.1;
      }
    }
    str++;
  }

  return result * sign;
}

void processData(char *msg) {

  float angle = parseNumber(msg);

  angle = constrain(angle, 0, 180);

  myServo.write((int)angle);

  SerialDebug.print("Servo Angle: ");
  SerialDebug.println(angle);
}