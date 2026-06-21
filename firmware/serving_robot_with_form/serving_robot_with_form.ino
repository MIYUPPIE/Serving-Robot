// Load Wi-Fi library
#include <WiFi.h> 
#include <HardwareSerial.h>

// Replace with your network credentials
const char* ssid = "robot";
const char* password = "12345678";

// Set web server port number to 80
WiFiServer server(80);

// Variable to store the HTTP request
String header;


void setup() {
  Serial.begin(115200);
  // Connect to Wi-Fi network with SSID and password
  Serial.print("Setting AP (Access Point)…");
  // Remove the password parameter, if you want the AP (Access Point) to be open
  WiFi.softAP(ssid, password);
  IPAddress IP = WiFi.softAPIP();
  Serial.print("AP IP address: ");
  Serial.println(IP);
  server.begin();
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

  delay(10); // Add a small delay to allow the ESP32 to handle tasks effectively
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
  client.println("<option value=\"hausa\">Hausa</option>");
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
    // Send the data to Arduino Mega
    Serial1.print(submittedFoodType);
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