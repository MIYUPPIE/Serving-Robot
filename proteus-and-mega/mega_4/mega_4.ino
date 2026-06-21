#include <Arduino.h>
#include <SoftwareSerial.h>
#include "RedMP3.h"
#include <DFRobot_HX711.h>
#include <Servo.h>
#include <NewPing.h>

// Define MP3 control commands
const int8_t english = 0x01; // the first song in the TF card
const int8_t yoruba = 0x02; // the 2nd song in the TF card
const int8_t igbo = 0x03; // the 3rd song in the TF card
const int8_t hausa = 0x04; // the 4th song in the TF card
const int8_t volume = 0x1e;

const int irSensorPin = 10; // IR sensor connected to pin 10

// Define motor control pins
#define IN1 2
#define IN2 3
#define IN3 4
#define IN4 5

// Define ultrasonic sensor pins
#define ECHO 6
#define TRIG 7

// Define MP3 module pins
#define MP3_RX 16 // RX
#define MP3_TX 17 // TX

MP3 mp3(MP3_RX, MP3_TX);
DFRobot_HX711 MyScale(A0, A1);
const int buzzerPin = 9; // Pin connected to the buzzer
Servo myservo;
int pos = 90; // Initialize the servo position to face forward

bool obstacleDetected = false;
int bestDirection = 90; // Initialize the servo position to face forward
int bestDistance = 0;
NewPing sonar(TRIG, ECHO);

String dataList[5];
int dataIndex = 0;
int irValue = 0; // Variable to store IR sensor value

void setup() {
  Serial.begin(9600); // Initialize Serial Monitor for debugging
  Serial1.begin(115200); // Initialize Serial1 for communication with ESP32

  pinMode(buzzerPin, OUTPUT); // Set the buzzer pin as an OUTPUT
  digitalWrite(buzzerPin, LOW); // Turn off the buzzer initially
  pinMode(irSensorPin, INPUT); // Set IR sensor pin as input

  // Initialize the motor control pins
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  // Initialize the ultrasonic sensor pins
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  myservo.attach(8);

  // Move the servo to the initial position (forward)
  myservo.write(pos);
  delay(500);
}

void forward() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void backward() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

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

void scanArea() {
  bestDirection = 90; // Initialize the servo position to face forward
  bestDistance = 0;

  for (int angle = 0; angle <= 180; angle += 15) {
    myservo.write(angle);
    delay(100);

    int distance = sonar.ping_cm();

    if (distance > bestDistance) {
      bestDirection = angle;
      bestDistance = distance;
    }
  }

  myservo.write(bestDirection);
  delay(500);
  obstacleDetected = false;
}

void checkObstacle(){
  int distance = sonar.ping_cm();
  if (distance > 0 && distance <= 20) {
    obstacleDetected = true;
    digitalWrite(buzzerPin, HIGH);
    delay(500);
    digitalWrite(buzzerPin, LOW);
    scanArea();
  }
}

void navigateAroundObstacle() {
  // Assuming you want to turn right by default to avoid the obstacle
  turnRight();
  delay(1000);
  forward();
  delay(500);
  turnLeft();
  delay(900);
  forward();
  delay(500);
  turnLeft();
  delay(900);
  forward();
  delay(500);
  turnLeft();
  delay(900);
  turnRight();
}

void moveToTable1a() {
  forward();
  delay(2000);
  turnRight();
  delay(900);
  forward();
  delay(2000);
  turnLeft();
  delay(900);
  stop();
}

void moveToTable1b() {
  forward();
  delay(2000);
  turnRight();
  delay(900);
  forward();
  delay(8000);
  turnLeft();
  delay(900);
  stop();
}

void moveToTable2a() {
  forward();
  delay(2000);
  turnLeft();
  delay(900);
  forward();
  delay(2000);
  turnRight();
  delay(900);
  stop();
}

void moveToTable2b() {
  forward();
  delay(2000);
  turnLeft();
  delay(900);
  forward();
  delay(8000);
  turnRight();
  delay(900);
  stop();
}

void returnToBase() {
  // Based on each table, reverse the actions to return to the base.
  // Make sure to handle obstacles on the return path as well.
  
  String table = dataList[3];
  table.trim();

  if (table == "table_1a") {
    turnRight();
    delay(900);
    backward();
    delay(2000);
    turnLeft();
    delay(900);
    backward();
    delay(2000);
    stop();
  } else if (table == "table_1b") {
    turnRight();
    delay(900);
    backward();
    delay(8000);
    turnLeft();
    delay(900);
    backward();
    delay(2000);
    stop();
  } else if (table == "table_2a") {
    turnLeft();
    delay(900);
    backward();
    delay(2000);
    turnRight();
    delay(900);
    backward();
    delay(2000);
    stop();
  } else if (table == "table_2b") {
    turnLeft();
    delay(900);
    backward();
    delay(8000);
    turnRight();
    delay(900);
    backward();
    delay(2000);
    stop();
  }

  // Once the robot is back at the base, it can either continue processing data or wait for new data to be received.
}




void loop() {
  irValue = digitalRead(irSensorPin);
  Serial.print("IR SENSOR = ");
  Serial.println(irValue);

  static String receivedData;
  while (Serial1.available() > 0) {
    char incomingChar = Serial1.read();
    if (incomingChar == '\n') {
      processData(receivedData);
      receivedData = "";
    } else {
      receivedData += incomingChar;
    }
  }
}

void processData(String data) {
  dataList[dataIndex++] = data;

  if (dataIndex >= 5) {
    Serial.print("Name: ");
    Serial.println(dataList[0]);
    Serial.print("Number: ");
    Serial.println(dataList[1]);
    Serial.print("Language: ");
    Serial.println(dataList[2]);t
    Serial.print("Table: ");
    Serial.println(dataList[3]);
    Serial.print("Food: ");
    Serial.println(dataList[4]);

    String language = dataList[2];
    language.trim();
    String table = dataList[3];
    table.trim();

    float weight = MyScale.readWeight();
    Serial.print("Weight: ");
    Serial.print(weight, 1);
    Serial.println(" g");

    if (irValue == LOW) {
      int tableNum = table[table.length() - 1] - '0'; // Extract the table number from the string

      // Move to the corresponding table
      moveToTable(tableNum);

      // Play the selected language
      if (language == "english") {
        mp3.playWithVolume(english, volume);
      } else if (language == "yoruba") {
        mp3.playWithVolume(yoruba, volume);
      } else if (language == "igbo") {
        mp3.playWithVolume(igbo, volume);
      } else if (language == "hausa") {
        mp3.playWithVolume(hausa, volume);
      }

      // Return to base after serving
      returnToBase();
    } else {
      // Obstacle detected or weight not sufficient, navigate around the obstacle
      navigateAroundObstacle();
    }

    dataIndex = 0;
  }
}
