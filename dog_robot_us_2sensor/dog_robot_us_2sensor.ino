
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// =====================================
// PCA9685
// =====================================
Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver(0x40);

// =====================================
// OLED SETTINGS
// =====================================
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDRESS 0x3C

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  OLED_RESET
);

// =====================================
// PCA9685 SETTINGS
// =====================================
#define SERVOMIN 120
#define SERVOMAX 550
#define SERVO_FREQ 50
#define NUM_SERVOS 8

// =====================================
// TWO ULTRASONIC SENSORS
// =====================================

// Sensor 1 - LEFT
#define TRIG1 9
#define ECHO1 10

// Sensor 2 - RIGHT
#define TRIG2 6
#define ECHO2 7

#define NUM_SAMPLES 50

float averageDistance1 = 0;
float averageDistance2 = 0;

// =====================================
// GLOBAL VARIABLES
// =====================================
int currentAngle[NUM_SERVOS] = {
  90, 90, 90, 90, 90, 90, 90, 90
};

int SERVO_DELAY = 40;
int MOVE_STEP = 1;
int WALK_DELAY = 300;

// =====================================
// OLED UPDATE
// =====================================
void updateOLED(float distance, const char* action) {

  display.clearDisplay();

  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("GOODBOY ROBOT");

  display.drawLine(0, 12, 127, 12, SSD1306_WHITE);

  display.setCursor(0, 18);
  display.print("LEFT: ");
  display.print(averageDistance1, 1);
  display.println(" cm");

  display.setCursor(0, 29);
  display.print("RIGHT: ");
  display.print(averageDistance2, 1);
  display.println(" cm");

  display.setCursor(0, 43);
  display.print("ACTION:");

  display.setCursor(0, 55);
  display.print(action);

  display.display();
}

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

  for (int step = 1; step <= maxDifference; step++) {

    for (int channel = 0; channel < NUM_SERVOS; channel++) {

      int difference = target[channel] - startAngle[channel];

      currentAngle[channel] =
        startAngle[channel] +
        (difference * step) / maxDifference;
    }

    for (int channel = 0; channel < NUM_SERVOS; channel++) {

      pwm.setPWM(
        channel,
        0,
        angleToPulse(currentAngle[channel])
      );
    }

    delay(SERVO_DELAY);
  }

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
// MOVEMENT FUNCTIONS
// =====================================
void fwdmoveAll(int target[]) {
  moveServosSmooth(target);
}

void bwdmoveAll(int target[]) {
  moveServosSmooth(target);
}

void fwdrightmoveAll(int target[]) {
  moveServosSmooth(target);
}

void fwdleftmoveAll(int target[]) {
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
    80, 80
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
    100, 100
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
// FORWARD RIGHT WALK PHASE 1
// =====================================
void fwdrightWalkPhase1() {

  int target[8] = {
    100, 100,
    90, 90,
    80, 80,
    90, 90
  };

  fwdrightmoveAll(target);

  delay(WALK_DELAY);
}

// =====================================
// FORWARD RIGHT WALK PHASE 2
// =====================================
void fwdrightWalkPhase2() {

  int target[8] = {
    80, 80,
    90, 90,
    100, 100,
    90, 90
  };

  fwdrightmoveAll(target);

  delay(WALK_DELAY);
}

// =====================================
// CONTINUOUS RIGHT WALKING
// =====================================
void fwdrightWalk() {

  fwdrightWalkPhase2();
  fwdrightWalkPhase1();
}

// =====================================
// FORWARD LEFT WALK PHASE 1
// =====================================
void fwdleftWalkPhase1() {

  int target[8] = {
    90, 90,
    100, 100,
    90, 90,
    80, 80
  };

  fwdleftmoveAll(target);

  delay(WALK_DELAY);
}

// =====================================
// FORWARD LEFT WALK PHASE 2
// =====================================
void fwdleftWalkPhase2() {

  int target[8] = {
    90, 90,
    80, 80,
    90, 90,
    100, 100
  };

  fwdleftmoveAll(target);

  delay(WALK_DELAY);
}

// =====================================
// CONTINUOUS LEFT WALKING
// =====================================
void fwdleftWalk() {

  fwdleftWalkPhase2();
  fwdleftWalkPhase1();
}

// =====================================
// ULTRASONIC SINGLE READING
// =====================================
float getSingleDistance(int trigPin, int echoPin) {

  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 25000);

  if (duration == 0) {
    return -1;
  }

  return duration * 0.0343 / 2.0;
}

// =====================================
// ULTRASONIC AVERAGE READING
// =====================================
float getAverageDistance(int trigPin, int echoPin) {

  float totalDistance = 0;
  int validSamples = 0;

  for (int i = 0; i < NUM_SAMPLES; i++) {

    float distance = getSingleDistance(trigPin, echoPin);

    if (distance > 0) {
      totalDistance += distance;
      validSamples++;
    }

    delay(20);
  }

  if (validSamples == 0) {
    return -1;
  }

  return totalDistance / validSamples;
}

// =====================================
// READ BOTH SENSORS
// =====================================
void readUltrasonicSensors() {

  // LEFT SENSOR
  averageDistance1 = getAverageDistance(TRIG1, ECHO1);

  // GAP TO REDUCE ULTRASONIC INTERFERENCE
  delay(60);

  // RIGHT SENSOR
  averageDistance2 = getAverageDistance(TRIG2, ECHO2);

  Serial.print("LEFT: ");
  Serial.print(averageDistance1);

  Serial.print(" cm | RIGHT: ");
  Serial.print(averageDistance2);

  Serial.println(" cm");
}

// =====================================
// SETUP
// =====================================
void setup() {

  Serial.begin(115200);

  Wire.begin();

  // OLED INITIALIZATION
  if (!display.begin(
        SSD1306_SWITCHCAPVCC,
        OLED_ADDRESS)) {

    Serial.println("OLED INITIALIZATION FAILED");

    while (1);
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("GOODBOY ROBOT");
  display.println("Initializing...");
  display.display();

  // PCA9685 INITIALIZATION
  pwm.begin();
  pwm.setPWMFreq(SERVO_FREQ);

  // ULTRASONIC INITIALIZATION
  pinMode(TRIG1, OUTPUT);
  pinMode(ECHO1, INPUT);

  pinMode(TRIG2, OUTPUT);
  pinMode(ECHO2, INPUT);

  digitalWrite(TRIG1, LOW);
  digitalWrite(TRIG2, LOW);

  delay(500);

  // INITIALIZE ALL 8 SERVOS AT 90 DEGREES
  for (int channel = 0; channel < NUM_SERVOS; channel++) {

    pwm.setPWM(channel, 0, angleToPulse(90));
  }

  delay(500);

  Stand();

  updateOLED(0, "READY");

  Serial.println("DOG ROBOT READY");
}

// =====================================
// MAIN LOOP
// =====================================
void loop() {

  // READ BOTH ULTRASONIC SENSORS
  readUltrasonicSensors();

  // =================================
  // SENSOR ERROR PROTECTION
  // =================================
  if (averageDistance1 < 0 || averageDistance2 < 0) {

    Serial.println("ULTRASONIC SENSOR ERROR");

    updateOLED(0, "SENSOR ERROR");

    Stand();

    return;
  }

  // =================================
  // BOTH SENSORS BELOW 30 CM
  // BACKWARD WALK
  // =================================
  if (averageDistance1 < 30.0 &&
      averageDistance2 < 30.0) {

    Serial.println("BACKWARD WALK");

    updateOLED(averageDistance1, "BACKWARD WALK");

    for (int i = 0; i < 6; i++) {
      bwdWalk();
    }
  }

  // =================================
  // BOTH SENSORS 30 TO 50 CM
  // SIT
  // =================================
  else if (averageDistance1 >= 30.0 &&
           averageDistance1 <= 50.0 &&
           averageDistance2 >= 30.0 &&
           averageDistance2 <= 50.0) {

    Serial.println("SIT");

    updateOLED(averageDistance1, "SIT");

    Sit();
  }

  // =================================
  // BOTH SENSORS 50 TO 100 CM
  // STAND
  // =================================
  else if (averageDistance1 > 50.0 &&
           averageDistance1 <= 100.0 &&
           averageDistance2 > 50.0 &&
           averageDistance2 <= 100.0) {

    Serial.println("STAND");

    updateOLED(averageDistance1, "STAND");

    Stand();
  }

  // =================================
  // BOTH SENSORS ABOVE 100 CM
  // FORWARD WALK
  // =================================
  else if (averageDistance1 > 100.0 &&
           averageDistance2 > 100.0) {

    Serial.println("FORWARD WALK");

    updateOLED(averageDistance1, "FORWARD WALK");

    for (int i = 0; i < 6; i++) {
      fwdWalk();
    }
  }

  // =================================
  // SENSOR 1 FAR, SENSOR 2 NEAR
  // FORWARD RIGHT WALK
  // =================================
  else if (averageDistance1 > 100.0 &&
           averageDistance2 < 100.0) {

    Serial.println("FORWARD RIGHT WALK");

    updateOLED(averageDistance1, "RIGHT WALK");

    for (int i = 0; i < 3; i++) {
      fwdrightWalk();
    }
  }

  // =================================
  // SENSOR 1 NEAR, SENSOR 2 FAR
  // FORWARD LEFT WALK
  // =================================
  else if (averageDistance1 < 100.0 &&
           averageDistance2 > 100.0) {

    Serial.println("FORWARD LEFT WALK");

    updateOLED(averageDistance2, "LEFT WALK");

    for (int i = 0; i < 3; i++) {
      fwdleftWalk();
    }
  }

  // =================================
  // OTHER DISTANCE CONDITIONS
  // STAND
  // =================================
  else {

    Serial.println("STAND");

    updateOLED(averageDistance1, "STAND");

    Stand();
  }
}
