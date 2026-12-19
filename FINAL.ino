// PS07 - run each motor by hand from Serial Monitor (115200, "Newline")
//   send 1 = stepper turns 360 degrees
//   send 2 = swing servo turns 0 -> 180 (send again: 180 -> 0)
//   send 3 = gripper servo turns 0 -> GRIP_ANGLE very slowly (send again: back to 0)
//   send + or - = gripper 1 degree more / less (use it to find the right angle)
// Tools > USB CDC On Boot = Enabled
#include <Arduino.h>

// ---- pins (from the circuit diagram) ----
#define IN1 0     // D0
#define IN2 1     // D1
#define IN3 3     // D3
#define IN4 4     // SDA
#define SWING_PIN 5   // SCL  -> SV1 Swing
#define GRIP_PIN  6   // MO   -> SV2 Gripper

// ---- edit these ----
int STEPPER_STEPS = 2048;   // steps for 360 degrees
int STEPPER_MS    = 3;      // wait per step (bigger = slower)

int SWING_ANGLE   = 180;    // swing turns this far
int SWING_MS      = 15;     // wait per degree (bigger = slower)

int GRIP_ANGLE    = 45;     // gripper turns this far (30 was too wide)
int GRIP_MS       = 150;    // wait per degree (bigger = slower)

// ---------------------------------------
int swingNow = 0, gripNow = 0;
const int seq[4][4] = {{1,1,0,0}, {0,1,1,0}, {0,0,1,1}, {1,0,0,1}};

void stepperTurn()
{
  Serial.println("stepper: 360 degrees...");
  for (int i = 0; i < STEPPER_STEPS; i++) {
    int s = i % 4;
    digitalWrite(IN1, seq[s][0]);
    digitalWrite(IN2, seq[s][1]);
    digitalWrite(IN3, seq[s][2]);
    digitalWrite(IN4, seq[s][3]);
    delay(STEPPER_MS);
  }
  digitalWrite(IN1, 0); digitalWrite(IN2, 0); digitalWrite(IN3, 0); digitalWrite(IN4, 0);
  Serial.println("stepper done");
}

void servoWrite(int pin, int deg)
{
  int us = 500 + deg * 2000 / 180;           // 0 deg = 500 us, 180 deg = 2500 us
  ledcWrite(pin, us * 16384 / 20000);        // 50 Hz, 14-bit
}

void servoMove(int pin, int &now, int target, int msPerDeg, const char *name)
{
  Serial.printf("%s: %d -> %d degrees...\n", name, now, target);
  while (now != target) {
    now += (target > now) ? 1 : -1;
    servoWrite(pin, now);
    delay(msPerDeg);
  }
  Serial.printf("%s done (at %d)\n", name, now);
}

void setup()
{
  Serial.begin(115200);
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT); pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  ledcAttach(SWING_PIN, 50, 14);
  ledcAttach(GRIP_PIN, 50, 14);
  servoWrite(SWING_PIN, 0);
  servoWrite(GRIP_PIN, 0);
  delay(2000);
  Serial.println("ready: send 1 = stepper, 2 = swing, 3 = gripper, + - = gripper 1 degree");
}

void loop()
{
  if (!Serial.available()) return;
  char c = Serial.read();
  if (c == '1') stepperTurn();
  if (c == '2') servoMove(SWING_PIN, swingNow, swingNow == 0 ? SWING_ANGLE : 0, SWING_MS, "swing");
  if (c == '3') servoMove(GRIP_PIN, gripNow, gripNow == 0 ? GRIP_ANGLE : 0, GRIP_MS, "gripper");
  if (c == '+') servoMove(GRIP_PIN, gripNow, min(gripNow + 1, 180), GRIP_MS, "gripper");  // nudge 1 degree
  if (c == '-') servoMove(GRIP_PIN, gripNow, max(gripNow - 1, 0), GRIP_MS, "gripper");
}