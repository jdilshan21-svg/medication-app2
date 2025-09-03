// Define stepper motor pins
#define IN1 12
#define IN2 13
#define IN3 14
#define IN4 15

// 8-step half-stepping sequence
const int steps[8][4] = {
  {1, 0, 0, 0},
  {1, 1, 0, 0},
  {0, 1, 0, 0},
  {0, 1, 1, 0},
  {0, 0, 1, 0},
  {0, 0, 1, 1},
  {0, 0, 0, 1},
  {1, 0, 0, 1}
};

void setup() {
  // Set stepper motor pins as output
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
}

void loop() {
  rotateStepper(1000, true);   // Rotate CW 1 full turn (512 steps)
  delay(1000);
  rotateStepper(512, false);  // Rotate CCW 1 full turn (512 steps)
  delay(1000);
}

// Rotate stepper motor
void rotateStepper(int stepsCount, bool clockwise) {
  for (int i = 0; i < stepsCount; i++) {
    for (int step = 0; step < 8; step++) {
      int idx = clockwise ? step : 7 - step;
      digitalWrite(IN1, steps[idx][0]);
      digitalWrite(IN2, steps[idx][1]);
      digitalWrite(IN3, steps[idx][2]);
      digitalWrite(IN4, steps[idx][3]);
      delay(2);  // Adjust speed
    }
  }
}
