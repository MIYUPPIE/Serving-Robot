#include <Servo.h>

// Servo motor pin
const int servoPin = 4;

// Motor driver pins
const int motor1Pin1 = 8;
const int motor1Pin2 = 9;
const int motor2Pin1 = 10;
const int motor2Pin2 = 11;

// Ultrasonic sensor pins
const int trigPin = 6;
const int echoPin = 5;

// Servo motor object
Servo servoMotor;

// Distance threshold for obstacle detection (in cm)
const int obstacleDistanceThreshold = 15;

// Servo angles for left and right positions
const int servoLeftAngle = 60;
const int servoRightAngle = 120;

void setup() {
  // Configure pin modes for motor driver
  pinMode(motor1Pin1, OUTPUT);
  pinMode(motor1Pin2, OUTPUT);
  pinMode(motor2Pin1, OUTPUT);
  pinMode(motor2Pin2, OUTPUT);

  // Configure pin modes for ultrasonic sensor
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  // Attach the servo motor to the corresponding pin
  servoMotor.attach(servoPin);
  servoMotor.write(90);
  delay(1000);
}

void loop() {
  // Measure the distance from the ultrasonic sensor
  long duration, distance;
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  duration = pulseIn(echoPin, HIGH);
  distance = duration * 0.034 / 2;

  // Check if an obstacle is detected
  if (distance < obstacleDistanceThreshold) {
    // Stop the robot
    motorControl(LOW, LOW, LOW, LOW);

    // Choose the path with the larger distance using the servo motor
    int leftDistance = getDistanceFromServo(servoLeftAngle);
    int rightDistance = getDistanceFromServo(servoRightAngle);

    if (leftDistance > rightDistance) {
      // Turn left
      motorControl(LOW, HIGH, HIGH, LOW);
    } else {
      // Turn right
      motorControl(HIGH, LOW, LOW, HIGH);
    }

    // Wait for the robot to complete the turn
    delay(1000); // Adjust the delay based on your motor's turning speed
  } else {
    // No obstacle detected, move forward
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

// Helper function to measure the distance using the servo motor and ultrasonic sensor
int getDistanceFromServo(int angle) {
  servoMotor.write(angle);
  delay(500);
  
  long duration, distance;
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  duration = pulseIn(echoPin, HIGH);
  distance = duration * 0.034 / 2;
  
  return distance;
}
