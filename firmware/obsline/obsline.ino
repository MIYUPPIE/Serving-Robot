#include <Servo.h>

// Motor driver pins
const int motor1Pin1 = 8;
const int motor1Pin2 = 9;
const int motor2Pin1 = 10;
const int motor2Pin2 = 11;

// IR sensor pins
const int leftIRPin = 2;
const int rightIRPin = 3;

// Ultrasonic sensor pins
const int trigPin = 6;
const int echoPin = 5;

// IR sensor threshold values for line detection
const int irThreshold = 500;

// Ultrasonic sensor threshold distance (in cm)
const int obstacleDistanceThreshold = 15;

// Servo motor pin
const int servoPin = 4;

// Servo motor angles for left, right, and neutral positions
const int servoLeftAngle = 60;
const int servoRightAngle = 120;
const int servoNeutralAngle = 90;

// Servo motor object
Servo servoMotor;

void setup() {
  // Configure pin modes for motor driver
  pinMode(motor1Pin1, OUTPUT);
  pinMode(motor1Pin2, OUTPUT);
  pinMode(motor2Pin1, OUTPUT);
  pinMode(motor2Pin2, OUTPUT);

  // Configure pin modes for IR sensors
  pinMode(leftIRPin, INPUT);
  pinMode(rightIRPin, INPUT);

  // Configure pin modes for ultrasonic sensor
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  // Attach the servo motor to the corresponding pin
  servoMotor.attach(servoPin);

  // Initialize the servo motor position to the neutral angle
  servoMotor.write(servoNeutralAngle);
}

void loop() {
  // Check for obstacle and line detection
  bool obstacleDetected = checkObstacle();
  bool lineDetected = checkLine();

  if (obstacleDetected) {
    // Obstacle detected, avoid it
    avoidObstacle();
  } else if (lineDetected) {
    // Line detected, follow it
    followLine();
  } else {
    // No obstacle or line detected, stop the robot
    motorControl(LOW, LOW, LOW, LOW);
  }
}

// Helper function to control the motor driver
void motorControl(int in1, int in2, int in3, int in4) {
  digitalWrite(motor1Pin1, in1);
  digitalWrite(motor1Pin2, in2);
  digitalWrite(motor2Pin1, in3);
  digitalWrite(motor2Pin2, in4);
}

// Helper function to measure the distance using the ultrasonic sensor
int getUltrasonicDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH);
  int distance = duration * 0.034 / 2;
  return distance;
}

// Helper function to check for obstacle detection
bool checkObstacle() {
  int distance = getUltrasonicDistance();
  return (distance <= obstacleDistanceThreshold);
}

// Helper function to check for line detection
bool checkLine() {
  int leftIRValue = analogRead(leftIRPin);
  int rightIRValue = analogRead(rightIRPin);
  return (leftIRValue < irThreshold || rightIRValue < irThreshold);
}

// Helper function to avoid obstacle
void avoidObstacle() {
  // Stop the robot
  motorControl(LOW, LOW, LOW, LOW);
  
  // Look for a clear path by turning the servo
  servoMotor.write(servoLeftAngle);
  delay(500);
  int leftDistance = getUltrasonicDistance();

  servoMotor.write(servoRightAngle);
  delay(1000);
  int rightDistance = getUltrasonicDistance();

  // Determine the direction to avoid the obstacle
  if (leftDistance > rightDistance) {
    // Turn right
    motorControl(HIGH, LOW, LOW, HIGH);
    delay(500);
  } else {
    // Turn left
    motorControl(LOW, HIGH, HIGH, LOW);
    delay(500);
  }

  // Resume moving forward
  motorControl(HIGH, LOW, HIGH, LOW);
}

// Helper function to follow the line
void followLine() {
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
