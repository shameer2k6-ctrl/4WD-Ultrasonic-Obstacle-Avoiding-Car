/*
SENSOR DIAGNOSTIC - Arduino Uno + 4x HC-SR04
Open Serial Monitor at 115200 and follow the prompts.
For each sensor you hold your hand 10-20 cm in front of it; the sketch measures 20 times
and tells you PASS or what is wrong. At the end it prints a line to paste into the car code.
Sensors: Front TRIG A0 ECHO A1 | Left TRIG A2 ECHO A3 | Right TRIG A4 ECHO A5 | Rear TRIG D9 ECHO D10
*/
const uint8_t TRIG_PINS[4] = {A0, A2, A4, 9};
const uint8_t ECHO_PINS[4] = {A1, A3, A5, 10};
const char* NAMES[4] = {"FRONT", "LEFT", "RIGHT", "REAR"};
const char* WIRES[4] = {"A0 / A1", "A2 / A3", "A4 / A5", "D9 / D10"};
#define SAMPLES 20
struct Res { uint8_t valid; int minCm; int maxCm; long sumCm; };
unsigned long pingUs(uint8_t trig, uint8_t echo) {
pinMode(trig, OUTPUT);
pinMode(echo, INPUT);
digitalWrite(trig, LOW); delayMicroseconds(3);
digitalWrite(trig, HIGH); delayMicroseconds(10);
digitalWrite(trig, LOW);
return pulseIn(echo, HIGH, 25000);
}
Res sampleSensor(uint8_t trig, uint8_t echo, uint8_t n) {
Res r = {0, 999, 0, 0};
for (uint8_t k = 0; k < n; k++) {
unsigned long us = pingUs(trig, echo);
if (us > 0) {
int cm = (int)(us / 58);
if (cm >= 2 && cm <= 100) {
r.valid++;
r.sumCm += cm;
if (cm < r.minCm) r.minCm = cm;
if (cm > r.maxCm) r.maxCm = cm;
}
}
delay(45);
}
return r;
}
bool okFlag[4];
void setup() {
Serial.begin(115200);
delay(1500);
Serial.println(F("=== SENSOR DIAGNOSTIC ==="));
Serial.println(F("You will test 4 sensors, one at a time."));
Serial.println(F("Starting in 5 seconds..."));
delay(5000);
for (uint8_t i = 0; i < 4; i++) {
Serial.println();
Serial.print(F("--- Step ")); Serial.print(i + 1); Serial.print(F(" of 4: "));
Serial.print(NAMES[i]); Serial.print(F(" sensor (wires ")); Serial.print(WIRES[i]); Serial.println(F(") ---"));
Serial.println(F("Hold your hand 10-20 cm in front of THIS sensor and keep it still."));
for (int s = 5; s > 0; s--) { Serial.print(s); Serial.print(F("... ")); delay(1000); }
Serial.println(F("Measuring, keep your hand there..."));
Res r = sampleSensor(TRIG_PINS[i], ECHO_PINS[i], SAMPLES);
if (r.valid >= 14) {
okFlag[i] = true;
Serial.print(NAMES[i]); Serial.print(F(": PASS ("));
Serial.print(r.valid); Serial.print(F("/20 good readings, average "));
Serial.print(r.sumCm / r.valid); Serial.print(F(" cm, range "));
Serial.print(r.minCm); Serial.print(F("-")); Serial.print(r.maxCm); Serial.println(F(" cm)"));
} else if (r.valid >= 1) {
okFlag[i] = false;
Serial.print(NAMES[i]); Serial.print(F(": UNSTABLE (only "));
Serial.print(r.valid); Serial.println(F("/20 good readings)"));
Serial.println(F(" Likely: loose wire, weak 5V, hand not in front for the whole test, or a faulty sensor."));
Serial.println(F(" Re-seat its 4 wires and run the test again."));
} else {
okFlag[i] = false;
Serial.print(NAMES[i]); Serial.println(F(": NO RESPONSE. Checking if TRIG and ECHO are swapped..."));
Res s = sampleSensor(ECHO_PINS[i], TRIG_PINS[i], 10);
if (s.valid >= 7) {
Serial.println(F(" FOUND IT: TRIG and ECHO wires are SWAPPED on this sensor. Swap those two wires."));
} else {
Serial.println(F(" Not swapped. Check, in this order:"));
Serial.println(F(" 1) VCC wire goes to the 5V rail (not VIN, not GND)"));
Serial.println(F(" 2) GND wire goes to the GND rail"));
Serial.println(F(" 3) TRIG and ECHO wires are in the right Uno pins (see wires above)"));
Serial.println(F(" 4) Try this sensor on a known-good sensor's pins. If it still fails, the sensor is dead."));
}
}
}
Serial.println();
Serial.println(F("=============== SUMMARY ==============="));
for (uint8_t i = 0; i < 4; i++) {
Serial.print(NAMES[i]); Serial.print(F(": ")); Serial.println(okFlag[i] ? F("PASS") : F("FAIL"));
}
Serial.println();
Serial.println(F("Paste this line into the car code (replace the SENSOR_OK line):"));
Serial.print(F("bool SENSOR_OK[4] = {"));
for (uint8_t i = 0; i < 4; i++) {
Serial.print(okFlag[i] ? F("true") : F("false"));
if (i < 3) Serial.print(F(", "));
}
Serial.println(F("};"));
Serial.println(F("(order: Front, Left, Right, Rear)"));
Serial.println();
Serial.println(F("Live readings below. Wave your hand at each sensor to double check."));
}
void loop() {
for (uint8_t i = 0; i < 4; i++) {
unsigned long us = pingUs(TRIG_PINS[i], ECHO_PINS[i]);
Serial.print(NAMES[i]); Serial.print(F(": "));
if (us == 0) Serial.print(F("--")); else Serial.print((int)(us / 58));
Serial.print(F(" cm "));
delay(40);
}
Serial.println();
delay(200);
}