#include <Wire.h>
#include <MPU6050.h>
#include "HX711.h"

// ===== MPU =====
MPU6050 mpu;

// ===== HX711 =====
#define DT  19
#define SCK 18
HX711 scale;

// ===== BUZZER =====
#define BUZZER 13

// ===== CALIBRATION =====
float calibration_factor = -7050.0;  // ⚠️ adjust if needed

// ===== VARIABLES =====
float weight = 0;
float prevWeight = 0;

// Step tracking
float lastStepWeight = 0;

int16_t ax, ay, az;
int16_t prev_ax = 0, prev_ay = 0, prev_az = 0;

bool sitting = false;
unsigned long sitStartTime = 0;

unsigned long last30SecBeep = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);

  Wire.begin(21, 22);

  // ===== MPU INIT =====
  Serial.println("Initializing MPU...");
  mpu.initialize();

  Wire.beginTransmission(0x68);
  Wire.write(0x6B);
  Wire.write(0);
  Wire.endTransmission(true);

  if (mpu.testConnection()) {
    Serial.println("MPU OK ✅");
  } else {
    Serial.println("MPU FAIL ❌");
  }

  // ===== HX711 INIT =====
  Serial.println("Initializing HX711...");
  scale.begin(DT, SCK);

  if (scale.is_ready()) {
    Serial.println("HX711 OK ✅");
  } else {
    Serial.println("HX711 FAIL ❌");
  }

  scale.set_scale(calibration_factor);
  scale.tare();  // START FROM 0 KG

  pinMode(BUZZER, OUTPUT);

  Serial.println("System Ready 🚀");
}

void loop() {

  // ===== LOAD CELL =====
  if (scale.is_ready()) {
    weight = scale.get_units(5);  // average
    if (abs(weight) < 0.05) weight = 0; // noise remove
  } else {
    Serial.println("HX711 error");
    return;
  }

  // ===== INIT STEP TRACKER =====
  if (lastStepWeight == 0) {
    lastStepWeight = weight;
  }

  // ===== +0.5 KG STEP BEEP =====
  while (weight >= lastStepWeight + 0.5) {
    Serial.println("🔼 +0.5 KG Increase!");
    beep(1);
    lastStepWeight += 0.5;
  }

  // ===== PERSON LEFT ALERT =====
  if (weight < 0.5 && prevWeight >= 0.5) {
    Serial.println("🔻 Person Left!");
    beep(1);
  }

  // ===== SITTING DETECTION =====
  if (weight > 1.0) {  // person sitting
    if (!sitting) {
      sitting = true;
      sitStartTime = millis();
    }
  } else {
    sitting = false;
  }

  // ===== MPU READ =====
  mpu.getAcceleration(&ax, &ay, &az);

  // ===== MOVEMENT DETECTION =====
  if (abs(ax - prev_ax) > 3000 ||
      abs(ay - prev_ay) > 3000 ||
      abs(az - prev_az) > 3000) {

    Serial.println("🔄 Movement Detected!");
    beep(2);
  }

  // ===== BAD POSTURE =====
  if (abs(ax) > 8000 || abs(ay) > 8000) {
    Serial.println("⚠ Bad Posture!");
    beep(2);
  }

  // ===== 30 SEC TIMER =====
  if (millis() - last30SecBeep >= 30000) {
    Serial.println("⏱ 30 Seconds Passed");
    beep(1);
    last30SecBeep = millis();
  }

  // ===== LONG SITTING =====
  unsigned long sittingTime = (millis() - sitStartTime) / 1000;

  if (sitting && sittingTime > 120) {
    Serial.println("⏳ Sitting Too Long!");
    beep(3);
  }

  // ===== SERIAL OUTPUT (ONLY CHANGE HERE) =====
  Serial.print("Weight (kg): ");
  Serial.print(weight);

  Serial.print(" | Accel X: ");
  Serial.print(ax);

  Serial.print(" Y: ");
  Serial.print(ay);

  Serial.print(" Z: ");
  Serial.print(az);

  Serial.print(" | Time: ");
  Serial.println(sittingTime);

  // ===== SAVE PREVIOUS =====
  prevWeight = weight;
  prev_ax = ax;
  prev_ay = ay;
  prev_az = az;

  delay(500);
}

// ===== BUZZER FUNCTION (UNCHANGED) =====
void beep(int times) {
  for (int i = 0; i < times; i++) {
    digitalWrite(BUZZER, HIGH);
    delay(150);
    digitalWrite(BUZZER, LOW);
    delay(150);
  }
}