// Motor driver pins
const int motor1Pin1 = 8;
const int motor1Pin2 = 9;
const int motor2Pin1 = 10;
const int motor2Pin2 = 11;

// IR sensor pins
const int leftIRPin = 2;
const int rightIRPin = 3;

// Threshold values for line detection
const int irThreshold = 500;

void setup() {
  // Configure pin modes for motor driver
  pinMode(motor1Pin1, OUTPUT);
  pinMode(motor1Pin2, OUTPUT);
  pinMode(motor2Pin1, OUTPUT);
  pinMode(motor2Pin2, OUTPUT);

  // Configure pin modes for IR sensors
  pinMode(leftIRPin, INPUT);
  pinMode(rightIRPin, INPUT);
}

void loop() {
  // Read the values from the IR sensors
  int leftIRValue = analogRead(leftIRPin);
  int rightIRValue = analogRead(rightIRPin);

  // Check the left IR sensor
  if (leftIRValue < irThreshold) {
    // Left sensor detects the line
    motorControl(HIGH, LOW, LOW, HIGH); 
  }
  // Check the right IR sensor
  else if (rightIRValue < irThreshold) {
    // Right sensor detects the line
    motorControl(LOW, HIGH, HIGH, LOW);
  }
  // Both IR sensors are off the line
  else {
    // Move forward
    motorControl(HIGH, LOW, HIGH, LOW); 
  }
}

// Helper function to control the motor driver
void motorControl(int in1, int in2, int in3, int in4) {
  digitalWrite(motor1Pin1, in1);
  digitalWrite(motor1Pin2, in2);
  digitalWrite(motor2Pin1, in3);
  digitalWrite(motor2Pin2, in4);
}
