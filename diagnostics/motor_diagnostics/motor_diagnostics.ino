
/*
  REPEATING FOUR MOTOR TEST - CORRECTED
  Arduino UNO + L293D Motor Shield

  M1 = Front Right (Normal)
  M2 = Front Left  (Normal)
  M3 = Rear Left   (Reversed)
  M4 = Rear Right  (Reversed)

  Each motor runs for 2 seconds.
  2-second pause between motors.
  Entire test repeats continuously.
*/

// ---------- MOTOR SHIELD PINS ----------

const byte DIR_CLK   = 4;
const byte DIR_EN    = 7;
const byte DIR_SER   = 8;
const byte DIR_LATCH = 12;

// Motor speed pins
const byte PWM_PINS[4] = {11, 3, 6, 5};

// Motor direction bits
const byte BIT_A[4] = {2, 1, 5, 0};
const byte BIT_B[4] = {3, 4, 7, 6};

// ---------- MOTOR DIRECTION CORRECTION ----------

// false = normal direction
// true  = reverse direction

bool INVERT[4] = {
  false,  // M1 Front Right
  false,  // M2 Front Left
  true,   // M3 Rear Left
  true    // M4 Rear Right
};

// ---------- MOTOR NAMES ----------

const char* names[4] = {
  "M1 FRONT RIGHT",
  "M2 FRONT LEFT",
  "M3 REAR LEFT",
  "M4 REAR RIGHT"
};

// ---------- TEST SETTINGS ----------

const byte TEST_SPEED = 100;

const unsigned long RUN_TIME = 2000;
const unsigned long PAUSE_TIME = 2000;

byte latchState = 0;

// ---------- SEND MOTOR DIRECTION ----------

void sendLatch() {

  digitalWrite(DIR_LATCH, LOW);

  shiftOut(DIR_SER, DIR_CLK, MSBFIRST, latchState);

  digitalWrite(DIR_LATCH, HIGH);
}

// ---------- STOP ALL MOTORS ----------

void stopAll() {

  for (byte i = 0; i < 4; i++) {
    analogWrite(PWM_PINS[i], 0);
  }

  latchState = 0;

  sendLatch();
}

// ---------- RUN ONE MOTOR ----------

void runMotor(byte motor, bool forward) {

  stopAll();

  // Correct rear motor direction
  if (INVERT[motor]) {
    forward = !forward;
  }

  if (forward) {
    bitSet(latchState, BIT_A[motor]);
  }
  else {
    bitSet(latchState, BIT_B[motor]);
  }

  sendLatch();

  analogWrite(PWM_PINS[motor], TEST_SPEED);
}

// ---------- SETUP ----------

void setup() {

  Serial.begin(9600);

  pinMode(DIR_CLK, OUTPUT);
  pinMode(DIR_EN, OUTPUT);
  pinMode(DIR_SER, OUTPUT);
  pinMode(DIR_LATCH, OUTPUT);

  // Disable motors during setup
  digitalWrite(DIR_EN, HIGH);

  for (byte i = 0; i < 4; i++) {
    pinMode(PWM_PINS[i], OUTPUT);
  }

  stopAll();

  // Enable motor driver
  digitalWrite(DIR_EN, LOW);

  Serial.println("================================");
  Serial.println("CORRECTED MOTOR TEST READY");
  Serial.println("Front motors = Normal");
  Serial.println("Rear motors = Reversed");
  Serial.println("================================");

  Serial.println("Starting in 5 seconds...");

  delay(5000);
}

// ---------- REPEATING MOTOR TEST ----------

void loop() {

  for (byte i = 0; i < 4; i++) {

    Serial.println("-------------------------");

    Serial.print("TESTING: ");
    Serial.println(names[i]);

    Serial.println("Direction: FORWARD");

    // Run motor with corrected direction
    runMotor(i, true);

    delay(RUN_TIME);

    // Stop motor
    stopAll();

    Serial.println("Motor stopped");

    delay(PAUSE_TIME);
  }

  Serial.println("=========================");
  Serial.println("ALL FOUR MOTORS TESTED");
  Serial.println("RESTARTING IN 5 SECONDS");
  Serial.println("=========================");

  delay(5000);
}
