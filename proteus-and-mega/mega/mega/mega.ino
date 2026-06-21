const int buzzerPin = 9; // Pin connected to the buzzer

void setup() {
  Serial.begin(9600);      // Initialize Serial Monitor for debugging
  Serial1.begin(115200);   // Initialize Serial1 for communication with ESP32

  pinMode(buzzerPin, OUTPUT); // Set the buzzer pin as an OUTPUT
  digitalWrite(buzzerPin, LOW); // Turn off the buzzer initially
}

void loop() {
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

  // When all data elements are received, print them separately and check for table_2b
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
    
    Serial.println();

    // Check if dataB is "table_2b"
    if (dataList[3] == "table_2a") {
      digitalWrite(buzzerPin, HIGH); // Turn ON the buzzer
      delay(10000);
    } else {
      digitalWrite(buzzerPin, LOW); // Turn OFF the buzzer
    }

    // Reset the dataIndex for the next set of data
    dataIndex = 0;
  }
}
