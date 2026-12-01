
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver(0x40);

// PCA9685 settings
#define SERVOMIN 120
#define SERVOMAX 550
#define SERVO_FREQ 50

#define NUM_SERVOS 8

// Global smooth movement settings
#define MOVE_STEPS 70

int SERVO_MOVE_DELAY = 50;  // Global speed control (ms)

#define WALK_DELAY 200

// Servo channels
#define FL_HIP 0
#define FL_KNEE 1
#define FR_HIP 2
#define FR_KNEE 3
#define BL_HIP 4
#define BL_KNEE 5
#define BR_HIP 6
#define BR_KNEE 7

// Current servo angles
int currentAngle[8] = {
  90, 90, 90, 90,
  90, 90, 90, 90
};

// =================================
// ANGLE TO PULSE
// =================================
int angleToPulse(int angle) {

  angle = constrain(angle, 0, 180);

  return map(angle, 0, 180, SERVOMIN, SERVOMAX);
}

// =================================
// SYNCHRONIZED SMOOTH MOVEMENT
// =================================
void moveAll(int target[]) {

  int start[8];
  int maxDistance = 0;

  for (int i = 0; i < NUM_SERVOS; i++) {

    target[i] = constrain(target[i], 0, 180);

    start[i] = currentAngle[i];

    int distance = abs(target[i] - start[i]);

    if (distance > maxDistance) {
      maxDistance = distance;
    }
  }

  if (maxDistance == 0) return;

  for (int step = 1; step <= MOVE_STEPS; step++) {

    float t = (float)step / MOVE_STEPS;

    // Smooth acceleration and deceleration
    float smooth = t * t * (3.0 - 2.0 * t);

    for (int i = 0; i < NUM_SERVOS; i++) {

      int angle = round(
        start[i] + (target[i] - start[i]) * smooth);

      pwm.setPWM(i, 0, angleToPulse(angle));

      currentAngle[i] = angle;
    }

    delay(SERVO_MOVE_DELAY);
  }

  for (int i = 0; i < NUM_SERVOS; i++) {

    currentAngle[i] = target[i];

    pwm.setPWM(i, 0, angleToPulse(target[i]));
  }
}

// =================================
// STANDING POSITION
// =================================
void Stand() {

  int target[8] = {
    90, 90,  // Front Left
    90, 90,  // Front Right
    80, 90,  // Back Left
    90, 90   // Back Right
  };

  moveAll(target);
}

// =================================
// WALK PHASE 1
// FL + BR
// =================================
void WalkPhase1() {

  int target[8] = {
    100, 100,  // Front Right
    100, 100,  // Front Left
    80, 80,    // Back Right
    80, 70     // Back Left

  };

  moveAll(target);

  delay(WALK_DELAY);
}

// =================================
// WALK PHASE 2
// FR + BL
// =================================
void WalkPhase2() {

  int target[8] = {

    80, 80,  // Front Right
    80, 80,  // Front Left

    100, 100,  // Back Right
    100, 90    // Back Left
  };

  moveAll(target);

  delay(WALK_DELAY);
}

// =================================
// CONTINUOUS DOG WALKING
// =================================
void Walk() {
  WalkPhase2();
  WalkPhase1();
}

// =================================
// SIT POSITION
// =================================
void Sit() {

  int target[8] = {
    130, 20,
    50, 150,
    130, 20,
    50, 150
  };

  moveAll(target);
}

// =================================
// SETUP
// =================================
void setup() {

  Serial.begin(115200);

  Wire.begin();

  pwm.begin();

  pwm.setOscillatorFrequency(27000000);

  pwm.setPWMFreq(SERVO_FREQ);

  delay(500);

  Stand();

  Serial.println("DOG ROBOT READY");
  Serial.println("W = WALK");
  Serial.println("S = SIT");
  Serial.println("T = STAND");
}

// =================================
// LOOP
// =================================
void loop() {
  /*
  if (Serial.available()) {
    char command = Serial.read();
    switch (command) {
      case 'W':
      case 'w':
        Serial.println("DOG WALKING");
        Walk();
        break;
      case 'S':
      case 's':
        Serial.println("DOG SITTING");
        Sit();
        break;
      case 'T':
      case 't':
        Serial.println("DOG STANDING");
        Stand();
        break;
    }
  }
  */

  for (int i = 0; i <= 10; i++) {
    Walk();
  }

  delay(3000);
  Sit();
  delay(3000);
  Stand();
  delay(3000);
  Sit();
  delay(3000);
  Stand();
  delay(3000);
}
