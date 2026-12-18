
/*
  FOUR SENSOR OBSTACLE AVOIDING CAR

  Based on the earlier working autonomous code.

  UPDATED:
  - Front stop: 25 cm
  - Front-left stop: 25 cm
  - Front-right stop: 25 cm
  - Slow down below 40 cm on all three
  - Correct motor mapping preserved

  MOTOR CONNECTIONS:
  M1 = Front Right
  M2 = Front Left
  M3 = Rear Left
  M4 = Rear Right

  SERIAL MONITOR: 9600 baud
*/

// ========== MOTOR SHIELD PINS ==========

const byte DIR_CLK = 4;
const byte DIR_EN = 7;
const byte DIR_SER = 8;
const byte DIR_LATCH = 12;

const byte PWM_PINS[4] = {11, 3, 6, 5};

const byte BIT_A[4] = {2, 1, 5, 0};
const byte BIT_B[4] = {3, 4, 7, 6};

// Verified motor direction corrections
const bool INVERT[4] = {
  false,  // M1 Front Right
  false,  // M2 Front Left
  true,   // M3 Rear Left
  true    // M4 Rear Right
};

// Correct motor groups
const byte LEFT_MOTORS[2] = {1, 2};
const byte RIGHT_MOTORS[2] = {0, 3};

// ========== MOTOR SPEED SETTINGS ==========

// PWM values: 0 to 255
const int FORWARD_SPEED = 100;
const int SLOW_SPEED = 80;
const int REVERSE_SPEED = 100;
const int TURN_SPEED = 100;

// Small steering adjustment when slowing
const int STEERING_AMOUNT = 10;

// ========== DISTANCE SETTINGS ==========

// ALL THREE FRONT-FACING SENSORS:
// Slow below 40 cm
// Stop at 25 cm

const int FRONT_SLOW_CM = 40;
const int FRONT_STOP_CM = 25;

const int SIDE_SLOW_CM = 40;
const int SIDE_STOP_CM = 25;

// Rear sensor used for reversing
const int REAR_STOP_CM = 25;

// Clearance required to finish turning
const int CLEAR_CM = 55;

const int MAX_DISTANCE_CM = 200;

// ========== TIMING SETTINGS ==========

const unsigned long REVERSE_TIME = 350;
const unsigned long MIN_TURN_TIME = 350;
const unsigned long MAX_TURN_TIME = 1500;

const byte MAX_TURN_ATTEMPTS = 3;

// ========== ULTRASONIC SENSOR PINS ==========

enum Sensor {
  FRONT = 0,
  LEFT = 1,
  RIGHT = 2,
  REAR = 3
};

const byte TRIG[4] = {
  A0, A2, A4, 9
};

const byte ECHO[4] = {
  A1, A3, A5, 10
};

int distanceCM[4] = {
  MAX_DISTANCE_CM,
  MAX_DISTANCE_CM,
  MAX_DISTANCE_CM,
  MAX_DISTANCE_CM
};

// ========== CAR STATES ==========

enum CarState {
  MOVING,
  REVERSING,
  TURNING,
  STUCK
};

CarState state = MOVING;

unsigned long stateStart = 0;

int turnDirection = 1;
byte turnAttempts = 0;

byte latchState = 0;

int currentLeft = 999;
int currentRight = 999;

// ========== MOTOR CONTROL ==========

void sendLatch() {

  digitalWrite(DIR_LATCH, LOW);

  shiftOut(
    DIR_SER,
    DIR_CLK,
    MSBFIRST,
    latchState
  );

  digitalWrite(DIR_LATCH, HIGH);
}

void drive(int leftSpeed, int rightSpeed) {

  leftSpeed = constrain(
    leftSpeed, -255, 255
  );

  rightSpeed = constrain(
    rightSpeed, -255, 255
  );

  // Avoid unnecessary updates
  if (leftSpeed == currentLeft &&
      rightSpeed == currentRight) {
    return;
  }

  int motorSpeed[4] = {0, 0, 0, 0};

  // LEFT SIDE: M2 and M3
  motorSpeed[LEFT_MOTORS[0]] = leftSpeed;
  motorSpeed[LEFT_MOTORS[1]] = leftSpeed;

  // RIGHT SIDE: M1 and M4
  motorSpeed[RIGHT_MOTORS[0]] = rightSpeed;
  motorSpeed[RIGHT_MOTORS[1]] = rightSpeed;

  // Disable outputs while changing
  // motor direction signals
  digitalWrite(DIR_EN, HIGH);

  for (byte i = 0; i < 4; i++) {
    analogWrite(PWM_PINS[i], 0);
  }

  latchState = 0;

  for (byte i = 0; i < 4; i++) {

    int s = motorSpeed[i];

    if (INVERT[i]) {
      s = -s;
    }

    if (s > 0) {
      bitSet(latchState, BIT_A[i]);
    }
    else if (s < 0) {
      bitSet(latchState, BIT_B[i]);
    }
  }

  sendLatch();

  for (byte i = 0; i < 4; i++) {

    int pwm = abs(motorSpeed[i]);

    analogWrite(
      PWM_PINS[i],
      constrain(pwm, 0, 255)
    );
  }

  digitalWrite(DIR_EN, LOW);

  currentLeft = leftSpeed;
  currentRight = rightSpeed;
}

// ========== BASIC MOVEMENTS ==========

void stopCar() {
  drive(0, 0);
}

void moveForward(int speedValue) {
  drive(speedValue, speedValue);
}

void moveBackward() {
  drive(-REVERSE_SPEED, -REVERSE_SPEED);
}

void turnRight() {

  // Left wheels forward
  // Right wheels backward
  drive(TURN_SPEED, -TURN_SPEED);
}

void turnLeft() {

  // Left wheels backward
  // Right wheels forward
  drive(-TURN_SPEED, TURN_SPEED);
}

// ========== ULTRASONIC SENSORS ==========

int readDistance(byte sensor) {

  digitalWrite(TRIG[sensor], LOW);
  delayMicroseconds(3);

  digitalWrite(TRIG[sensor], HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG[sensor], LOW);

  unsigned long duration = pulseIn(
    ECHO[sensor],
    HIGH,
    16000UL
  );

  // Keep earlier working behavior.
  // Missing echoes are treated as
  // out of range, NOT verified clear.
  if (duration == 0) {
    return MAX_DISTANCE_CM;
  }

  int cm = duration / 58;

  if (cm < 2) {
    cm = 2;
  }

  if (cm > MAX_DISTANCE_CM) {
    cm = MAX_DISTANCE_CM;
  }

  return cm;
}

void updateSensors() {

  // Read sensors one at a time
  // to reduce interference
  for (byte i = 0; i < 4; i++) {

    distanceCM[i] = readDistance(i);

    delay(30);
  }
}

// ========== CHOOSE TURN DIRECTION ==========

void chooseTurnDirection() {

  int leftSpace = distanceCM[LEFT];
  int rightSpace = distanceCM[RIGHT];

  if (leftSpace > rightSpace + 10) {

    turnDirection = -1;
    Serial.println("MORE SPACE ON LEFT");
  }

  else if (rightSpace > leftSpace + 10) {

    turnDirection = 1;
    Serial.println("MORE SPACE ON RIGHT");
  }

  else {

    turnDirection = -turnDirection;
    Serial.println("SIDES SIMILAR");
  }
}

// ========== START AVOIDANCE ==========

void startAvoidance() {

  stopCar();

  chooseTurnDirection();

  turnAttempts = 0;
  stateStart = millis();

  if (distanceCM[REAR] > REAR_STOP_CM) {

    state = REVERSING;

    Serial.println("OBSTACLE - REVERSING");
  }

  else {

    state = TURNING;

    Serial.println("REAR BLOCKED - TURNING");
  }
}

// ========== AUTONOMOUS DRIVING ==========

void autonomousDrive() {

  int front = distanceCM[FRONT];
  int left = distanceCM[LEFT];
  int right = distanceCM[RIGHT];
  int rear = distanceCM[REAR];

  unsigned long now = millis();

  // =====================================
  // STATE 1: MOVING FORWARD
  // =====================================

  if (state == MOVING) {

    // STOP when ANY front-facing
    // sensor detects 25 cm or less

    if (front <= FRONT_STOP_CM ||
        left <= SIDE_STOP_CM ||
        right <= SIDE_STOP_CM) {

      startAvoidance();
      return;
    }

    int speedValue = FORWARD_SPEED;

    // SLOW when ANY front-facing
    // sensor detects less than 40 cm

    if (front < FRONT_SLOW_CM ||
        left < SIDE_SLOW_CM ||
        right < SIDE_SLOW_CM) {

      speedValue = SLOW_SPEED;
    }

    int leftSpeed = speedValue;
    int rightSpeed = speedValue;

    // Obstacle on LEFT:
    // steer slightly RIGHT

    if (left < SIDE_SLOW_CM &&
        right >= SIDE_SLOW_CM) {

      rightSpeed = max(
        0,
        speedValue - STEERING_AMOUNT
      );
    }

    // Obstacle on RIGHT:
    // steer slightly LEFT

    else if (right < SIDE_SLOW_CM &&
             left >= SIDE_SLOW_CM) {

      leftSpeed = max(
        0,
        speedValue - STEERING_AMOUNT
      );
    }

    drive(leftSpeed, rightSpeed);

    return;
  }

  // =====================================
  // STATE 2: REVERSING
  // =====================================

  else if (state == REVERSING) {

    // Stop reversing if rear
    // obstacle is within 25 cm

    if (rear <= REAR_STOP_CM) {

      stopCar();

      state = TURNING;
      stateStart = now;

      Serial.println("REAR BLOCKED - TURNING");
      return;
    }

    if (now - stateStart < REVERSE_TIME) {

      moveBackward();
    }

    else {

      stopCar();

      state = TURNING;
      stateStart = now;

      Serial.println("REVERSE COMPLETE");
    }

    return;
  }

  // =====================================
  // STATE 3: TURNING
  // =====================================

  else if (state == TURNING) {

    unsigned long elapsed = now - stateStart;

    if (turnDirection == 1) {

      turnRight();
    }

    else {

      turnLeft();
    }

    // Check whether front
    // and sides are clear

    bool pathClear =
      front > CLEAR_CM &&
      left > SIDE_STOP_CM + 5 &&
      right > SIDE_STOP_CM + 5;

    if (elapsed >= MIN_TURN_TIME &&
        pathClear) {

      stopCar();

      state = MOVING;
      turnAttempts = 0;

      Serial.println("PATH CLEAR - FORWARD");
      return;
    }

    if (elapsed >= MAX_TURN_TIME) {

      stopCar();

      turnAttempts++;

      if (turnAttempts >= MAX_TURN_ATTEMPTS) {

        state = STUCK;

        Serial.println("NO CLEAR PATH - STOPPED");
        return;
      }

      // Try turning the other way
      turnDirection = -turnDirection;
      stateStart = now;

      Serial.println("TRYING OPPOSITE TURN");
    }

    return;
  }

  // =====================================
  // STATE 4: STUCK
  // =====================================

  else if (state == STUCK) {

    stopCar();

    if (front > CLEAR_CM &&
        left > SIDE_STOP_CM + 5 &&
        right > SIDE_STOP_CM + 5) {

      turnAttempts = 0;
      state = MOVING;

      Serial.println("PATH CLEAR - RESUMING");
    }
  }
}

// ========== SERIAL MONITOR ==========

void printDistances() {

  static unsigned long lastPrint = 0;

  if (millis() - lastPrint < 500) {
    return;
  }

  lastPrint = millis();

  Serial.print("FRONT: ");
  Serial.print(distanceCM[FRONT]);

  Serial.print(" cm | LEFT: ");
  Serial.print(distanceCM[LEFT]);

  Serial.print(" cm | RIGHT: ");
  Serial.print(distanceCM[RIGHT]);

  Serial.print(" cm | REAR: ");
  Serial.print(distanceCM[REAR]);

  Serial.print(" cm | STATE: ");

  switch (state) {

    case MOVING:
      Serial.println("MOVING");
      break;

    case REVERSING:
      Serial.println("REVERSING");
      break;

    case TURNING:
      Serial.println("TURNING");
      break;

    case STUCK:
      Serial.println("STOPPED");
      break;
  }
}

// ========== SETUP ==========

void setup() {

  Serial.begin(9600);

  pinMode(DIR_CLK, OUTPUT);
  pinMode(DIR_EN, OUTPUT);
  pinMode(DIR_SER, OUTPUT);
  pinMode(DIR_LATCH, OUTPUT);

  digitalWrite(DIR_EN, HIGH);

  for (byte i = 0; i < 4; i++) {

    pinMode(PWM_PINS[i], OUTPUT);
    analogWrite(PWM_PINS[i], 0);
  }

  for (byte i = 0; i < 4; i++) {

    pinMode(TRIG[i], OUTPUT);
    pinMode(ECHO[i], INPUT);

    digitalWrite(TRIG[i], LOW);
  }

  latchState = 0;
  sendLatch();

  currentLeft = 999;
  currentRight = 999;

  stopCar();

  Serial.println("-----------------------");
  Serial.println("OBSTACLE AVOIDING CAR");
  Serial.println("CORRECT MOTOR MAPPING");
  Serial.println("FRONT STOP = 25 CM");
  Serial.println("SIDE STOP = 25 CM");
  Serial.println("SLOW BELOW = 40 CM");
  Serial.println("-----------------------");

  Serial.println("Starting in 5 seconds...");

  delay(5000);
}

// ========== MAIN LOOP ==========

void loop() {

  updateSensors();

  printDistances();

  autonomousDrive();
}
