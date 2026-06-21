#include <Servo.h>

// Ultrasonic sensor pins
const int trigPin = 6;
const int echoPin = 5;

// Servo motor pin
const int servoPin = 4;

// Motor driver pins
const int motor1Pin1 = 8;
const int motor1Pin2 = 9;
const int motor2Pin1 = 10;
const int motor2Pin2 = 11;

// Servo motor object
Servo servoMotor;

// Distance threshold for obstacle detection (in cm)
const int obstacleDistanceThreshold = 15;

// Servo motor angles for left and right positions
const int servoLeftAngle = 60;
const int servoRightAngle = 120;
const int servoNeutralAngle = 90;

void setup() {
  // Configure pin modes for ultrasonic sensor
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  // Configure pin modes for motor driver
  pinMode(motor1Pin1, OUTPUT);
  pinMode(motor1Pin2, OUTPUT);
  pinMode(motor2Pin1, OUTPUT);
  pinMode(motor2Pin2, OUTPUT);

  // Attach the servo motor to the corresponding pin and set it to the neutral position
  servoMotor.attach(servoPin);
  servoMotor.write(servoNeutralAngle);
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

  if (distance > obstacleDistanceThreshold) {
    // No obstacle, move forward
    motorControl(HIGH, LOW, HIGH, LOW); // Adjust these values based on your motor driver configuration
    servoMotor.write(servoNeutralAngle);
  } else {
    // Obstacle detected
    motorControl(LOW, LOW, LOW, LOW); // Stop the car

    // Rotate the servo motor left and right to find the path with a larger distance
    int leftDistance = scanDistance(servoLeftAngle);
    int rightDistance = scanDistance(servoRightAngle);

    if (leftDistance > rightDistance) {
      // Path on the left has a larger distance, turn left
      motorControl(LOW, HIGH, HIGH, LOW); // Adjust these values based on your motor driver configuration
      delay(1000); // Adjust the delay based on your motor's turning speed
    } else {
      // Path on the right has a larger distance, turn right
      motorControl(HIGH, LOW, LOW, HIGH); // Adjust these values based on your motor driver configuration
      delay(1000); // Adjust the delay based on your motor's turning speed
    }
  }
}

// Helper function to control the motor driver
void motorControl(int in1, int in2, int in3, int in4) {
  digitalWrite(motor1Pin1, in1);
  digitalWrite(motor1Pin2, in2);
  digitalWrite(motor2Pin1, in3);
  digitalWrite(motor2Pin2, in4);
}

// Helper function to measure the distance using the ultrasonic sensor at a specific angle
int scanDistance(int angle) {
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
