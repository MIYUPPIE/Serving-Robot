#include <Wire.h>
#include <WiFi.h>
#include <NewPing.h>
#include <HX711.h>
#include <SoftwareSerial.h>
#include "RedMP3.h"

// Replace with your network credentials
const char* ssid = "robot";
const char* password = "12345678";

// Set web server port number to 80
WiFiServer server(80);

// Variable to store the HTTP request
String header;

// RedMP3 speaker pins
const int speakerRxPin = 16;  // Connect to the TX pin of the RedMP3 speaker
const int speakerTxPin = 17;  // Connect to the RX pin of the RedMP3 speaker

// Define table destinations
const int TABLE_1A = 1;
const int TABLE_1B = 2;
const int TABLE_2A = 3;
const int TABLE_2B = 4;

// Define movement instructions for each table
const int tableInstructions[][10] = {
  // Instructions for Table 1a
  {60, 90, 10, 270},

  // Instructions for Table 1b
  {50, 90, 30, 270, 10, 270, 10, 90},

  // Instructions for Table 2a
  {60, 270, 10, 90},

  // Instructions for Table 2b
  {50, 270, 30, 90, 10, 90, 10, 270}
};

// RedMP3 voice files
const int voiceFiles[] = {1, 2, 3, 4}; // Voice files corresponding to Table 1, 2, 3, 4

// Motor driver pins
// Define motor control pins (Replace with your actual pin numbers)
const int leftMotorPin1 = 0;
const int leftMotorPin2 = 2;
const int rightMotorPin1 = 4;
const int rightMotorPin2 = 5;

// Ultrasonic sensor pins
const int trigPin = 7;
const int echoPin = 8;

// Weight sensor pins
const int dataPin = 12;
const int clockPin = 13;
const float weightThreshold = 100.0;  // Weight threshold to trigger movement

// HX711 instance for weight sensor
HX711 scale;

// Global variables
int currentTable = -1;
int currentInstructionIndex = -1;
bool weightDetected = false;

// Ultrasonic sensor variables
NewPing sonar(trigPin, echoPin);
const int obstacleDistanceThreshold = 30;  // Distance in cm
const int obstacleDetectionDelay = 2000;   // Delay in milliseconds for obstacle detection
const int obstacleAvoidanceDelay = 20000;  // Delay in milliseconds for obstacle avoidance
bool obstacleDetected = false;

// RedMP3 instance
MP3 mp3(speakerRxPin, speakerTxPin);
int8_t volume = 0x1a; // 0~0x1e (30 adjustable level)

void setup() {
  Serial.begin(115200);

  // Initialize the RedMP3 speaker
  mp3.setVolume(volume); // Set volume level (0-30)

  // Initialize the motor driver pins
  pinMode(leftMotorPin1, OUTPUT);
  pinMode(leftMotorPin2, OUTPUT);
  pinMode(rightMotorPin1, OUTPUT);
  pinMode(rightMotorPin2, OUTPUT);
  digitalWrite(leftMotorPin1, LOW);
  digitalWrite(leftMotorPin2, LOW);
  digitalWrite(rightMotorPin1, LOW);
  digitalWrite(rightMotorPin2, LOW);

  // Initialize the ultrasonic sensor pins
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  // Initialize the weight sensor
  scale.begin(dataPin, clockPin);
  scale.set_scale();
  scale.tare();
  // Connect to Wi-Fi network with SSID and password
  Serial.print("Setting AP (Access Point)…");
  // Remove the password parameter, if you want the AP (Access Point) to be open
  WiFi.softAP(ssid, password);

  IPAddress IP = WiFi.softAPIP();
  Serial.print("AP IP address: ");
  Serial.println(IP);
  
  server.begin();

}

void handleDefaultView(WiFiClient& client) {
  client.println("HTTP/1.1 200 OK");
  client.println("Content-type:text/html");
  client.println("Connection: close");
  client.println();

  client.println("<!DOCTYPE html><html>");
  client.println("<head><meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">");
  client.println("<style>");
  client.println("body { font-family: Arial, Helvetica, sans-serif; margin: 0; padding: 20px; }");
  client.println("h1 { text-align: center; }");
  client.println("form { max-width: 400px; margin: 20px auto; padding: 20px; background-color: #f7f7f7; border-radius: 5px; }");
  client.println("label { display: block; margin-bottom: 10px; }");
  client.println("input[type=text], input[type=number] { width: 100%; padding: 10px; margin-bottom: 20px; }");
  client.println("select { width: 100%; padding: 10px; margin-bottom: 20px; }");
  client.println("input[type=submit] { background-color: #4CAF50; color: white; padding: 12px 20px; border: none; border-radius: 4px; cursor: pointer; }");
  client.println("</style>");
  client.println("</head><body>");

  client.println("<h1>Restaurant Order Form</h1>");

  client.println("<form action=\"/order\" method=\"get\">");
  client.println("<label for=\"language\">Select Language:</label>");
  client.println("<select id=\"language\" name=\"language\">");
  client.println("<option value=\"yoruba\">Yoruba</option>");
  client.println("<option value=\"english\">English</option>");
  client.println("<option value=\"igbo\">Igbo</option>");
  client.println("</select><br>");

  client.println("<label for=\"table_number\">Table Number:</label>");
  client.println("<select id=\"table_number\" name=\"table_number\">");
  client.println("<option value=\"1a\">Table 1a</option>");
  client.println("<option value=\"1b\">Table 1b</option>");
  client.println("<option value=\"1c\">Table 2a</option>");
  client.println("<option value=\"1d\">Table 2b</option>");
  client.println("</select><br>");

  client.println("<label for=\"food_type\">Food Type:</label>");
  client.println("<input type=\"text\" id=\"food_type\" name=\"food_type\"><br>");

  client.println("<input type=\"submit\" value=\"Submit\" onclick=\"submitForm()\">");
  client.println("</form>");

  client.println("<script>");
  client.println("function submitForm() {");
  client.println("var xhttp = new XMLHttpRequest();");
  client.println("xhttp.onreadystatechange = function() {");
  client.println("if (this.readyState == 4 && this.status == 200) {");
  client.println("console.log('Form submitted');");
  client.println("}");
  client.println("};");
  client.println("var foodType = document.getElementById('food_type').value;");
  client.println("xhttp.open('GET', '/chef?food_type=' + foodType, true);");
  client.println("xhttp.send();");
  client.println("}");
  client.println("</script>");

  client.println("</body></html>");
  client.println();
}

void handleChefView(WiFiClient& client, const String& request) {
  client.println("HTTP/1.1 200 OK");
  client.println("Content-type:text/html");
  client.println("Connection: close");
  client.println();

  client.println("<!DOCTYPE html><html>");
  client.println("<head><meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">");
  client.println("<style>");
  client.println("body { font-family: Arial, Helvetica, sans-serif; margin: 0; padding: 20px; }");
  client.println("h1 { text-align: center; }");
  client.println(".order-list { max-width: 400px; margin: 20px auto; padding: 20px; background-color: #f7f7f7; border-radius: 5px; }");
  client.println(".order-list h2 { text-align: center; }");
  client.println(".order-list ul { list-style-type: none; padding: 0; }");
  client.println(".order-list li { margin-bottom: 10px; }");
  client.println("</style>");
  client.println("</head><body>");

  client.println("<h1>Chef's View</h1>");

  client.println("<div class=\"order-list\">");
  client.println("<h2>Ordered Food</h2>");
  client.println("<ul>");

  int startIndex = request.indexOf("food_type=");
  if (startIndex != -1) {
    int endIndex = request.indexOf(" ", startIndex);
    if (endIndex == -1) {
      endIndex = request.length();
    }
    String submittedFoodType = request.substring(startIndex + 10, endIndex);
    if (!submittedFoodType.isEmpty()) {
      client.println("<li>" + submittedFoodType + "</li>");
    } else {
      client.println("<li>No food type specified</li>");
    }
  } else {
    client.println("<li>Food type not found in the request</li>");
  }

  client.println("</ul>");
  client.println("</div>");

  client.println("</body></html>");
  client.println();
}

String extractRequestedUrl(const String& header) {
  int startIndex = header.indexOf(" ");
  if (startIndex != -1) {
    int endIndex = header.indexOf(" ", startIndex + 1);
    if (endIndex != -1) {
      return header.substring(startIndex + 1, endIndex);
    }
  }
  return "";
}
void loop() {
  WiFiClient client = server.available();
  if (client) {
    Serial.println("New Client.");
    String currentLine = "";
    String requestedUrl;
    while (client.connected()) {
      if (client.available()) {
        char c = client.read();
        Serial.write(c);
        currentLine += c;
        if (c == '\n') {
          if (currentLine.length() == 1) {
            requestedUrl = extractRequestedUrl(header);
            if (requestedUrl == "/chef") {
              handleChefView(client, header);
            } else {
              handleDefaultView(client);
            }
            break;
          } else {
            currentLine = "";
          }
        } else if (c != '\r') {
          currentLine += c;
        }
      }
    }
    header = "";
    client.stop();
    Serial.println("Client disconnected.");
    Serial.println("");
  }

  // Check if there are any pending instructions for the robot
  if (currentTable != -1 && currentInstructionIndex != -1) {
    int instruction = tableInstructions[currentTable][currentInstructionIndex];

    // Check if it's a movement instruction or a turn instruction
    if (instruction < 180) {
      // Movement instruction
      int distance = instruction;
      moveForward(distance);
    } else {
      // Turn instruction
      int angle = instruction - 180;
      turn(angle);
    }

    // Move to the next instruction
    currentInstructionIndex++;

    // Check if reached the end of the instructions for the current table
    if (currentInstructionIndex >= sizeof(tableInstructions[currentTable]) / sizeof(tableInstructions[currentTable][0])) {
      // Reached the end, return to base
      moveToBase();
    }
  }

  // Check for obstacles
  if (isObstacleDetected()) {
    if (!obstacleDetected) {
      // Obstacle detected for the first time
      stopRobot();
      activateBuzzerAlarm();
      delay(obstacleAvoidanceDelay);
      deactivateBuzzerAlarm();
      obstacleDetected = true;
    } else {
      // Obstacle still present, find an alternate route
      findAlternateRoute();
    }
  } else {
    obstacleDetected = false;
  }

  // Check weight sensor and perform actions based on weight
  bool currentWeightDetected = isWeightDetected();
  if (currentWeightDetected && !weightDetected) {
    // Weight detected, trigger movement
    weightDetected = true;
    moveToTable(TABLE_2A);
  } else if (!currentWeightDetected && weightDetected) {
    // Weight removed, play voice message and return to base
    weightDetected = false;
    playVoiceFile(currentTable + 1); // Play voice file corresponding to the current table
    moveToBase();
  }
}
void moveBackward(int distance) {
  // Assuming you have configured motor pins for the left and right wheels.
  digitalWrite(leftMotorPin1, LOW);
  digitalWrite(leftMotorPin2, HIGH);
  digitalWrite(rightMotorPin1, LOW);
  digitalWrite(rightMotorPin2, HIGH);

  // Assuming the robot will move at a constant speed and time is used to calculate distance.
  // You may need to calibrate your robot's movement based on the motor and wheel specifications.
  delay(distance * 10); // Adjust the value as needed based on your robot's movement speed.

  // Stop the motors after moving the specified distance.
  digitalWrite(leftMotorPin1, LOW);
  digitalWrite(leftMotorPin2, LOW);
  digitalWrite(rightMotorPin1, LOW);
  digitalWrite(rightMotorPin2, LOW);
}

void moveForward(int distance) {
  // Assuming you have configured motor pins for the left and right wheels.
  digitalWrite(leftMotorPin1, HIGH);
  digitalWrite(leftMotorPin2, LOW);
  digitalWrite(rightMotorPin1, HIGH);
  digitalWrite(rightMotorPin2, LOW);

  // Assuming the robot will move at a constant speed and time is used to calculate distance.
  // You may need to calibrate your robot's movement based on the motor and wheel specifications.
  delay(distance * 10); // Adjust the value as needed based on your robot's movement speed.

  // Stop the motors after moving the specified distance.
  digitalWrite(leftMotorPin1, LOW);
  digitalWrite(leftMotorPin2, LOW);
  digitalWrite(rightMotorPin1, LOW);
  digitalWrite(rightMotorPin2, LOW);
}

bool isWeightDetected() {
  // Implement your logic to check the weight sensor and return true if weight is detected, false otherwise
  float weight = 0.0; // Read weight from the sensor
  return weight > weightThreshold;
}

void activateBuzzerAlarm() {
  // Implement your logic to activate the buzzer alarm
}

void deactivateBuzzerAlarm() {
  // Implement your logic to deactivate the buzzer alarm
}

void findAlternateRoute() {
  // Implement your logic to find an alternate route to avoid the obstacle
  stopRobot();
  moveBackward(20);
  turn(-90);
  moveForward(20);
  turn(90);
  moveForward(30);
  turn(-90);
  moveForward(20);
  turn(90);
}


void moveToBase() {
  currentTable = -1;
  currentInstructionIndex = -1;
  Serial.println("Returning to base");

  // Assuming the robot knows its initial position (0, 0) and orientation (facing forward)
  // You may need to adjust the values depending on your robot's movement and sensor setup.

  // Determine the robot's current position and orientation (you may have sensor data for this)
  int currentX = 0; // Replace with actual X-coordinate of the robot
  int currentY = 0; // Replace with actual Y-coordinate of the robot
  int currentOrientation = 0; // Replace with actual orientation of the robot (e.g., 0 for forward, 90 for right, etc.)

  // Calculate the distance and angle to the base position [0, 0]
  int distanceToBase = sqrt(pow(currentX, 2) + pow(currentY, 2));
  int angleToBase = atan2(currentY, currentX) * 180.0 / PI;

  // Move backward to the starting position
  moveBackward(distanceToBase); // Adjust the distance as needed to reach the starting position

  // Turn to face the initial orientation (forward)
  turn(-currentOrientation); // Adjust the angle as needed to face the initial direction

  // Move forward to align with the starting position (optional)
  moveForward(20); // Adjust the distance as needed to align with the starting position

  // Reset any other necessary variables or states here.
}

void moveToTable(int table) {
  if (table >= 1 && table <= 4) {
    currentTable = table - 1;
    currentInstructionIndex = 0;
  }
}
bool isObstacleDetected() {
  unsigned int distance = sonar.ping_cm();
  Serial.print("Distance: ");
  Serial.println(distance);
  return distance > 0 && distance < obstacleDistanceThreshold;
}

void stopRobot() {
  Serial.println("Stopping the robot");

  // Stop the left motor
  digitalWrite(leftMotorPin1, LOW);
  digitalWrite(leftMotorPin2, LOW);

  // Stop the right motor
  digitalWrite(rightMotorPin1, LOW);
  digitalWrite(rightMotorPin2, LOW);
}

void turn(int angle) {
  // Turn the robot
  Serial.print("Turning ");
  Serial.print(angle);
  Serial.println(" degrees");

  // Implement your turning logic here to turn the robot by the specified angle
}


int8_t i1  = 0x01; // the first song in the TF card
int8_t i2  = 0x02; // the 2nd song in the TF card
int8_t i3  = 0x03; // the 3rd song in the TF card
int8_t i4  = 0x04; // the 4th song in the TF card

void playVoiceFile(int tableNumber) {
  // Set the voice file based on the table number
  int8_t voiceFileNumber;
  switch (tableNumber) {
    case 1:
      voiceFileNumber = i1; // Set the voice file number corresponding to table 1
      break;
    case 2:
      voiceFileNumber = i2; // Set the voice file number corresponding to table 2
      break;
    case 3:
      voiceFileNumber = i3; // Set the voice file number corresponding to table 3
      break;
    case 4:
      voiceFileNumber = i4; // Set the voice file number corresponding to table 4
      break;
    default:
      voiceFileNumber = 0; // No voice file assigned for other table numbers
      break;
  }

  // Play the selected voice file
  if (voiceFileNumber > 0) {
    mp3.playWithIndex(voiceFileNumber);
    delay(500); // Wait for the voice file to start playing
  }
}



