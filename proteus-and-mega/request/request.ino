#include <WiFi.h>
#include <WiFiClient.h>
#include <WebServer.h>

const char* ssid = "robot";
const char* password = "12345678";

WebServer server(80);

// Global variables to store data from the form
String data1;
String data2;
String dataA;
String dataB;
String dataC;

void setup() {
  Serial.begin(115200);
  WiFi.softAP(ssid, password); // Start WiFi in Access Point (AP) mode
  IPAddress myIP = WiFi.softAPIP();
  Serial.print("Hotspot IP address: ");
  Serial.println(myIP);

  server.on("/", handleRoot);  // Page for first form
  server.on("/chef", handleChef); // Page to display submitted data
  server.on("/submit", HTTP_POST, handleFormSubmit); // Form submit handler

  server.begin();
}

void loop() {
  server.handleClient();
}

void handleRoot() {
  String html = "<html><head><style>";
  html += "body { font-family: Arial, Helvetica, sans-serif; background-color: #f0f0f0; }";
  html += ".container { max-width: 600px; margin: 0 auto; padding: 20px; background-color: #fff; box-shadow: 0 0 10px rgba(0, 0, 0, 0.1); }";
  html += "h2 { color: #333; }";
  html += "form { margin-top: 20px; }";
  html += "label { display: block; margin-bottom: 5px; }";
  html += "input[type='text'], select { width: 100%; padding: 10px; margin-bottom: 15px; border: 1px solid #ccc; border-radius: 4px; }";
  html += "input[type='submit'] { background-color: #4CAF50; color: white; padding: 10px 15px; border: none; cursor: pointer; }";
  html += "</style></head><body>";
  html += "<div class='container'>";
  html += "<h2>ORDER YOUR FOOD</h2>";
  html += "<h3>fill the form to place your order  now</h3>";
  html += "<form action='/submit' method='post'>";
  html += "<label>Name:</label> <input type='text' name='data1'><br>";
  html += "<label>Phone Number:</label> <input type='text' name='data2'><br>";
  html += "<label>Language:</label> <select name='language'>";
  html += "<option value='yoruba'>Yoruba</option>";
  html += "<option value='hausa'>Hausa</option>";
  html += "<option value='igbo'>Igbo</option>";
  html += "<option value='english'>English</option>";
  html += "</select><br>";
  html += "<label>Table:</label> <select name='table'>";
  html += "<option value='table_1a'>Table 1A</option>";
  html += "<option value='table_1b'>Table 1B</option>";
  html += "<option value='table_2a'>Table 2A</option>";
  html += "<option value='table_2b'>Table 2B</option>";
  html += "</select><br>";
  html += "<label>Food Type:</label> <input type='text' name='food_type'><br>";
  html += "<input type='submit' value='Submit'>";
  html += "</form></div></body></html>";
  server.send(200, "text/html", html);

}

void handleChef() {
  String html = "<html><head><style>";
  html += "body { font-family: Arial, Helvetica, sans-serif; background-color: #f0f0f0; }";
  html += ".container { max-width: 600px; margin: 0 auto; padding: 20px; background-color: #fff; box-shadow: 0 0 10px rgba(0, 0, 0, 0.1); }";
  html += "h2 { color: #333; }";
  html += "p { margin-bottom: 10px; }";
  html += "</style></head><body>";
  html += "<div class='container'>";
  html += "<h2>CHEF PAGE</h2>";
  html += "<p>Customer Name: " + data1 + "</p>";
  html += "<p>Phone Number: " + data2 + "</p>";
  html += "<p>Language: " + dataA + "</p>";
  html += "<p>Table: " + dataB + "</p>";
  html += "<p>Food type: " + dataC + "</p>";
  html += "</div></body></html>";
  server.send(200, "text/html", html);
}

void storeFormData() {
  data1 = server.arg("data1");
  data2 = server.arg("data2");
  dataA = server.arg("language");
  dataB = server.arg("table");
  dataC = server.arg("food_type");
}

void handleFormSubmit() {
  storeFormData();
  server.sendHeader("Location", "/chef");  // Redirect to /chef page to display submitted data
  server.send(302); // Use 302 status code for redirection
  Serial.println(data1);
  Serial.println(data2);
  Serial.println(dataA);
  Serial.println(dataB);
  Serial.println(dataC);
}
