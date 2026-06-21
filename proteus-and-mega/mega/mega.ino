void setup() {
  Serial.begin(9600);      // Initialize Serial Monitor for debugging
  Serial1.begin(115200);     // Initialize Serial1 for communication with ESP32
}

void loop() {
  if (Serial1.available() > 0) {
    char incomingChar = Serial1.read();
    if (incomingChar == '\n') {
      // End of message received, process the data
      processData();
    } else {
      // Append incoming character to the corresponding string
      appendData(incomingChar);
    }
  }
}

String data1;
String data2;
String dataA;
String dataB;
String dataC;

void appendData(char c) {
  static int dataIndex = 0;
  static String dataBuffer[5] = {data1, data2, dataA, dataB, dataC};
  if (c == ',') {
    dataIndex++;
    if (dataIndex >= 5) {
      dataIndex = 0;
    }
  } else {
    dataBuffer[dataIndex] += c;
  }
}

void processData() {
  // Print received data
  Serial.print("Received data1: ");
  Serial.println(data1);
  Serial.print("Received data2: ");
  Serial.println(data2);
  Serial.print("Received dataA: ");
  Serial.println(dataA);
  Serial.print("Received dataB: ");
  Serial.println(dataB);
  Serial.print("Received dataC: ");
  Serial.println(dataC);
  Serial.println(Serial1.readString());

}
