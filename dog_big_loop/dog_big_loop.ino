
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver(0x40);

// =====================================
// PCA9685 SETTINGS
// =====================================
#define SERVOMIN 120
#define SERVOMAX 550
#define SERVO_FREQ 50
#define NUM_SERVOS 8


// =====================================
// GLOBAL VARIABLES
// =====================================
int currentAngle[NUM_SERVOS] = {
  90, 90, 90, 90, 90, 90, 90, 90
};

int SERVO_DELAY = 40;  // Smooth movement delay
int MOVE_STEP = 1;     // Angle increment per step
int WALK_DELAY = 200;  // Walking phase delay

// =====================================
// ANGLE TO PWM PULSE
// =====================================
int angleToPulse(int angle) {
  return map(angle, 0, 180, SERVOMIN, SERVOMAX);
}

// =====================================
// SMOOTH SERVO MOVEMENT
// =====================================

void moveServosSmooth(int target[]) {

  int startAngle[NUM_SERVOS];
  int maxDifference = 0;

  // Find the maximum angle difference
  for (int channel = 0; channel < NUM_SERVOS; channel++) {

    startAngle[channel] = currentAngle[channel];

    int difference = abs(target[channel] - currentAngle[channel]);

    if (difference > maxDifference) {
      maxDifference = difference;
    }
  }

  if (maxDifference == 0) {
    return;
  }

  // All servos move through the same number of steps
  for (int step = 1; step <= maxDifference; step++) {

    for (int channel = 0; channel < NUM_SERVOS; channel++) {

      int difference = target[channel] - startAngle[channel];

      currentAngle[channel] =
        startAngle[channel] +
        (difference * step) / maxDifference;
    }

    // Update all 8 channels
    for (int channel = 0; channel < NUM_SERVOS; channel++) {

      pwm.setPWM(
        channel,
        0,
        angleToPulse(currentAngle[channel])
      );
    }

    delay(SERVO_DELAY);
  }

  // Ensure exact final positions
  for (int channel = 0; channel < NUM_SERVOS; channel++) {

    currentAngle[channel] = target[channel];

    pwm.setPWM(
      channel,
      0,
      angleToPulse(target[channel])
    );
  }
}

// =====================================
// FORWARD MOVEMENT
// =====================================
void fwdmoveAll(int target[]) {
  moveServosSmooth(target);
}

// =====================================
// BACKWARD MOVEMENT
// =====================================
void bwdmoveAll(int target[]) {
  moveServosSmooth(target);
}

// =====================================
// STAND FUNCTION
// =====================================
void Stand() {

  int target[8] = {
    90, 90,
    90, 90,
    90, 90,
    90, 90
  };

  moveServosSmooth(target);

  Serial.println("STAND POSITION");
}

// =====================================
// SIT FUNCTION
// =====================================
void Sit() {

  int target[8] = {
    130, 20,
    50, 150,
    130, 20,
    50, 150
  };

  moveServosSmooth(target);

  Serial.println("SIT POSITION");
}

// =====================================
// FORWARD WALK PHASE 1
// FL + BR
// =====================================
void fwdWalkPhase1() {

  int target[8] = {
    100, 100,
    100, 100,
    80, 80,
    80, 70
  };

  fwdmoveAll(target);

  delay(WALK_DELAY);
}

// =====================================
// FORWARD WALK PHASE 2
// FR + BL
// =====================================
void fwdWalkPhase2() {

  int target[8] = {
    80, 80,
    80, 80,
    100, 100,
    100, 90
  };

  fwdmoveAll(target);

  delay(WALK_DELAY);
}

// =====================================
// CONTINUOUS FORWARD WALKING
// =====================================
void fwdWalk() {

  fwdWalkPhase2();
  fwdWalkPhase1();
}

// =====================================
// BACKWARD WALK PHASE 1
// FL + BR
// =====================================
void bwdWalkPhase1() {

  int target[8] = {
    110, 100,
    100, 90,
    80, 85,
    70, 90
  };

  bwdmoveAll(target);

  delay(WALK_DELAY);
}

// =====================================
// BACKWARD WALK PHASE 2
// FR + BL
// =====================================
void bwdWalkPhase2() {

  int target[8] = {
    90, 80,
    80, 70,
    100, 100,
    100, 80
  };

  bwdmoveAll(target);

  delay(WALK_DELAY);
}

// =====================================
// CONTINUOUS BACKWARD WALKING
// =====================================
void bwdWalk() {

  bwdWalkPhase1();
  bwdWalkPhase2();
}

// =====================================
// SETUP
// =====================================
void setup() {

  Serial.begin(115200);

  Wire.begin();

  pwm.begin();
  pwm.setPWMFreq(SERVO_FREQ);

  delay(500);

  // Initialize all 8 servos at 90 degrees
  for (int channel = 0; channel < NUM_SERVOS; channel++) {
    pwm.setPWM(channel, 0, angleToPulse(90));
  }

  delay(500);

  Stand();
}

// =====================================
// LOOP
// =====================================
void loop() {

  // Forward walking test
  for (int i = 0; i <= 5; i++) {
    fwdWalk();
  }
  delay(500);
    // Standing test
  Stand();
  delay(500);
  // Sitting test
  Sit();
  delay(500);
  // Standing test
  Stand();
  delay(500);
  // Backward walking test
  for (int i = 0; i <= 5; i++) {
    bwdWalk();
  }
  delay(500);
  // Sitting test
  Sit();
  delay(500);
  // Standing test
  Stand();
  delay(500);
}
