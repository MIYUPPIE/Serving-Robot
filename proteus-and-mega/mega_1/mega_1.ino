#include <Arduino.h>
#include <SoftwareSerial.h>
#include "RedMP3.h"
#include <DFRobot_HX711.h>
#include <Servo.h>
#include <NewPing.h>
int8_t english  = 0x01;//the first song in the TF card
int8_t yoruba  = 0x02;//the 2nd song in the TF card
int8_t igbo  = 0x03;//the 3rd song in the TF card
int8_t hausa = 0x04;//the 4th song in the TF card
int8_t volume = 0x1e;//0~0x1e (30 adjustable level)

#define IN1 2
#define IN2 3
#define IN3 4
#define IN4 5

#define ECHO 6
#define TRIG 7

#define MP3_RX 16//RX
#define MP3_TX 17//TX 
MP3 mp3(MP3_RX, MP3_TX);
DFRobot_HX711 MyScale(A0, A1);
const int buzzerPin = 9; // Pin connected to the buzzer
Servo myservo;
int pos = 0; 
void setup() {
  Serial.begin(9600);      // Initialize Serial Monitor for debugging
  Serial1.begin(115200);   // Initialize Serial1 for communication with ESP32

  pinMode(buzzerPin, OUTPUT); // Set the buzzer pin as an OUTPUT
  digitalWrite(buzzerPin, LOW); // Turn off the buzzer initially

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  
  // Initialize the ultrasonic sensor pins
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  NewPing sonar(TRIG, ECHO);
  myservo.attach(8);
}

void loop() {
  Serial.print(MyScale.readWeight(), 1);
  Serial.println(" g");
  delay(2000);


  static String receivedData;

  while (Serial1.available() > 0) {
    char incomingChar = Serial1.read();
    if (incomingChar == '\n') {
      // End of line received, process the data
      processData(receivedData);
      receivedData = ""; // Reset receivedData for the next line
    } else {
      // Append incoming character to receivedData
      receivedData += incomingChar;
    }
  }
}

void processData(String data) {
  static int dataIndex = 0;
  static String dataList[5];

  // Store data into the dataList array
  dataList[dataIndex++] = data;

  // When all data elements are received, print them separately and check for table_2a
  if (dataIndex >= 5) {
    Serial.print("Name: ");
    Serial.println(dataList[0]);
    Serial.print("Number: ");
    Serial.println(dataList[1]);
    Serial.print("Language: ");
    Serial.println(dataList[2]);
    Serial.print("Table: ");
    Serial.println(dataList[3]);
    Serial.print("Food: ");
    Serial.println(dataList[4]);

    // Trim the "Table" value and store it in a separate variable
    String language = dataList[2];
    language.trim();
    String table = dataList[3];
    table.trim();   

    

    // Reset the dataIndex for the next set of data
    dataIndex = 0;
  }
}


// Function to make the robot move forward
void forward() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

// Function to make the robot move backward
void backward() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

// Function to stop the robot
void stop() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

void turnLeft() {
  int turnDuration = 900; // Adjust this value to make a 90-degree turn (in milliseconds)

  // Set the motor configurations for turning left
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  // Apply the left-turn configuration for the specified duration
  delay(turnDuration);

  // Stop the motors
  stop();
}

void turnRight() {
  int turnDuration = 900; // Adjust this value to make a 90-degree turn (in milliseconds)

  // Set the motor configurations for turning right
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  // Apply the right-turn configuration for the specified duration
  delay(turnDuration);

  // Stop the motors
  stop();
}


void Table1a() {
  forward(); // Move forward
  delay(2000); // Delay for 2 seconds (adjust as needed)
  turnRight(); // Turn right (90 degrees)
  forward(); // Move forward
  delay(2000); // Delay for 2 seconds (adjust as needed)
  turnLeft(); // Turn left (90 degrees)
  stop(); // Stop the robot
}

void Table1b() {
  forward(); // Move forward
  delay(2000); // Delay for 2 seconds (adjust as needed)
  turnRight(); // Turn right (90 degrees)
  forward(); // Move forward
  delay(8000); // Delay for 8 seconds (adjust as needed)
  turnLeft(); // Turn left (90 degrees)
}

void Table2a() {
  forward(); // Move forward
  delay(2000); // Delay for 2 seconds (adjust as needed)
  turnLeft(); // Turn left (90 degrees)
  forward(); // Move forward
  delay(2000); // Delay for 2 seconds (adjust as needed)
  turnRight(); // Turn right (90 degrees)
}

void Table2b() {
  forward(); // Move forward
  delay(2000); // Delay for 2 seconds (adjust as needed)
  turnLeft(); // Turn left (90 degrees)
  forward(); // Move forward
  delay(8000); // Delay for 8 seconds (adjust as needed)
  turnRight(); // Turn right (90 degrees)
  stop(); // Stop the robot
}

void checkObstacle() {
  int distance = sonar.ping_cm();
  if (distance > 0 && distance <= 20) { // Adjust the distance value according to your robot's setup
    obstacleDetected = true;
    digitalWrite(buzzerPin, HIGH);
    delay(500); // Sound the buzzer for 500 milliseconds
    digitalWrite(buzzerPin, LOW);
    scanArea();
  }
}

void scanArea() {
  int bestDirection = 90; // Initialize the servo position to straight ahead
  int bestDistance = 0;

  for (int angle = 0; angle <= 180; angle += 15) { // Rotate the servo from 0 to 180 degrees in steps of 15 degrees
    myservo.write(angle); // Set the servo position
    delay(100); // Allow the servo time to reach the position

    // Measure the distance from the ultrasonic sensor
    int distance = sonar.ping_cm();

    // Check if the measured distance is greater than the best distance found so far
    if (distance > bestDistance) {
      bestDirection = angle; // Update the best direction
      bestDistance = distance; // Update the best distance
    }
  }

  // Return the servo to the best turning direction
  myservo.write(bestDirection);
  delay(500); // Wait for the servo to reach the position

  obstacleDetected = false; // Reset the obstacle detection flag
}


void alternative() {
  checkObstacle();
  int currentHeading = myservo.read(); // Get the current heading of the robot (servo position)
  int safeDistanceThreshold = 30; // Adjust this threshold based on your robot's capabilities

  if (bestDistance > safeDistanceThreshold) {
    // Continue moving forward in the same direction
    forward();
    return; // Exit the function as there's no need to change direction
  }

  // Determine whether to turn left or right based on bestDirection and currentHeading
  if (bestDirection > currentHeading) {
    // Turn right
    turnRight();
    forward();
    delay(500); // Adjust the delay based on your robot's moving speed
    turnLeft();
    forward();
    delay(500); // Adjust the delay based on your robot's moving speed
    turnLeft();
    turnRight();
  } else if (bestDirection < currentHeading) {
    // Turn left
    turnLeft();
    forward();
    delay(500); // Adjust the delay based on your robot's moving speed
    turnRight();
    forward();
    delay(500); // Adjust the delay based on your robot's moving speed
    turnRight();
    forward();
    delay(500); // Adjust the delay based on your robot's moving speed
    turnRight();
    turnLeft();
  } else {
    // No need to turn (already facing the obstacle), so we can't determine the best direction.
    // For example, you can choose to turn right by default:
    turnRight();
    delay(1000); // Adjust the delay based on your robot's turning capability
    forward();
    delay(500); // Adjust the delay based on your robot's moving speed
    turnLeft();
    forward();
    delay(500); // Adjust the delay based on your robot's moving speed
    turnLeft();
    turnRight();
  }

  // Move forward and then turn to navigate around the obstacle
  forward();
  delay(1000); // Adjust the delay based on your robot's moving speed
  turnRight(); // Assuming you want to turn back to face the original direction
  delay(1000); // Adjust the delay based on your robot's turning capability
}
