#include <math.h>

// Quaternion
float q0=1, q1=0, q2=0, q3=0;

unsigned long lastTime = 0;
float smoothYaw = 0;

// ===== SETTINGS =====
float maxYaw = 90;   // expected head rotation

void setup() {
  Serial.begin(115200);
  Serial2.begin(115200, SERIAL_8N1, 16, 17);

  lastTime = millis();
}

void loop() {

  // ===== SIMULATED SENSOR (HEAD-LIKE MOTION) =====
  static float t = 0;
  t += 0.05;

  float ax = 0;
  float ay = 0;
  float az = 1;

  float gx = 0;
  float gy = 0;
  float gz = sin(t) * 30 * PI/180.0;  // smooth rotation

  float mx = cos(t);
  float my = sin(t);
  float mz = 0;

  // ===== TIME =====
  float dt = (millis() - lastTime)/1000.0;
  lastTime = millis();

  // ===== MADGWICK =====
  MadgwickUpdate(gx, gy, gz, ax, ay, az, mx, my, mz, dt);

  // ===== QUATERNION → YAW =====
  float yaw = atan2(2*(q0*q3 + q1*q2), 1 - 2*(q2*q2 + q3*q3));
  yaw *= 180/PI;

  // ===== SMOOTH =====
  smoothYaw = 0.7 * smoothYaw + 0.3 * yaw;

  // ===== LIMIT =====
  smoothYaw = constrain(smoothYaw, -maxYaw, maxYaw);

  // ===== SCALE → SERVO =====
  int servoAngle = (smoothYaw + maxYaw) * (180.0 / (2 * maxYaw));
  servoAngle = constrain(servoAngle, 0, 180);

  // ===== SEND =====
  Serial2.println(servoAngle);

  delay(20);
}

// ===== MADGWICK =====
void MadgwickUpdate(float gx, float gy, float gz,
                    float ax, float ay, float az,
                    float mx, float my, float mz,
                    float dt)
{
  float norm;

  norm = sqrt(ax*ax + ay*ay + az*az);
  if (norm == 0) return;
  ax/=norm; ay/=norm; az/=norm;

  norm = sqrt(mx*mx + my*my + mz*mz);
  if (norm == 0) return;
  mx/=norm; my/=norm; mz/=norm;

  float qDot1 = 0.5f * (-q1*gx - q2*gy - q3*gz);
  float qDot2 = 0.5f * ( q0*gx + q2*gz - q3*gy);
  float qDot3 = 0.5f * ( q0*gy - q1*gz + q3*gx);
  float qDot4 = 0.5f * ( q0*gz + q1*gy - q2*gx);

  q0 += qDot1 * dt;
  q1 += qDot2 * dt;
  q2 += qDot3 * dt;
  q3 += qDot4 * dt;

  norm = sqrt(q0*q0 + q1*q1 + q2*q2 + q3*q3);
  q0/=norm; q1/=norm; q2/=norm; q3/=norm;
}