#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

// ==========================================
// CONFIGURATION
// ==========================================

// Replace with your network credentials
const char* ssid = "REPLACE_WITH_YOUR_SSID";
const char* password = "REPLACE_WITH_YOUR_PASSWORD";

// Define relay pins (using standard NodeMCU / Wemos D1 Mini pins)
// D1=5, D2=4, D5=14, D6=12
const int relayPins[4] = {5, 4, 14, 12}; 

// Many 4-channel relay modules are "Active LOW"
// This means sending a LOW signal turns the relay ON, and HIGH turns it OFF.
// If your relays turn on when the board starts, change this to false.
const bool activeLow = true; 

// ==========================================

// ESP8266 Web Server on port 80
ESP8266WebServer server(80);

// Array to store the current state of each light
bool lightStates[4] = {false, false, false, false}; // false = off, true = on

const char htmlTemplate[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
    <title>Smart Room Lights</title>
    <link href="https://fonts.googleapis.com/css2?family=Inter:wght@400;600&display=swap" rel="stylesheet">
    <style>
        body {
            font-family: 'Inter', sans-serif;
            margin: 0;
            padding: 0;
            background: linear-gradient(135deg, #1e1e2f, #2a2a40);
            color: #ffffff;
            display: flex;
            flex-direction: column;
            align-items: center;
            min-height: 100vh;
            -webkit-font-smoothing: antialiased;
        }
        h1 {
            margin-top: 50px;
            font-weight: 600;
            letter-spacing: 1px;
            font-size: 2rem;
            text-align: center;
        }
        .grid {
            display: grid;
            grid-template-columns: repeat(2, 1fr);
            gap: 20px;
            margin-top: 40px;
            padding: 20px;
            width: 100%;
            max-width: 500px;
            box-sizing: border-box;
        }
        .btn {
            background: rgba(255, 255, 255, 0.05);
            border: 1px solid rgba(255, 255, 255, 0.1);
            border-radius: 24px;
            padding: 40px 20px;
            text-align: center;
            font-size: 1.2rem;
            font-weight: 600;
            color: #ffffff;
            cursor: pointer;
            transition: all 0.3s cubic-bezier(0.4, 0, 0.2, 1);
            box-shadow: 0 8px 32px 0 rgba(0, 0, 0, 0.2);
            backdrop-filter: blur(10px);
            -webkit-backdrop-filter: blur(10px);
            user-select: none;
            -webkit-tap-highlight-color: transparent;
            display: flex;
            flex-direction: column;
            justify-content: center;
            align-items: center;
        }
        .btn:active {
            transform: scale(0.95);
        }
        .btn.on {
            background: rgba(76, 175, 80, 0.15);
            border-color: rgba(76, 175, 80, 0.4);
            box-shadow: 0 0 25px rgba(76, 175, 80, 0.3);
        }
        .btn.off {
            background: rgba(244, 67, 54, 0.05);
            border-color: rgba(244, 67, 54, 0.2);
        }
        .status {
            margin-top: 15px;
            font-size: 0.85rem;
            opacity: 0.7;
            font-weight: 600;
            text-transform: uppercase;
            letter-spacing: 2px;
            background: rgba(0,0,0,0.2);
            padding: 5px 12px;
            border-radius: 12px;
        }
        .footer {
            margin-top: auto;
            margin-bottom: 30px;
            opacity: 0.4;
            font-size: 0.85rem;
            letter-spacing: 1px;
        }
    </style>
</head>
<body>
    <h1>Room Controls</h1>
    <div class="grid">
        <div id="btn1" class="btn %STATE1%" onclick="toggle(1)">Light 1<div id="status1" class="status">%TEXT1%</div></div>
        <div id="btn2" class="btn %STATE2%" onclick="toggle(2)">Light 2<div id="status2" class="status">%TEXT2%</div></div>
        <div id="btn3" class="btn %STATE3%" onclick="toggle(3)">Light 3<div id="status3" class="status">%TEXT3%</div></div>
        <div id="btn4" class="btn %STATE4%" onclick="toggle(4)">Light 4<div id="status4" class="status">%TEXT4%</div></div>
    </div>
    <div class="footer">ESP-12E Web Server</div>

    <script>
        function toggle(light) {
            const btn = document.getElementById('btn' + light);
            
            fetch('/toggle?light=' + light, { cache: 'no-store' })
                .then(response => response.text())
                .then(state => {
                    const statusText = document.getElementById('status' + light);
                    if (state === '1') {
                        btn.className = 'btn on';
                        statusText.innerText = 'ON';
                    } else {
                        btn.className = 'btn off';
                        statusText.innerText = 'OFF';
                    }
                })
                .catch(error => {
                    console.error('Error toggling light:', error);
                    alert('Failed to communicate with the switch.');
                });
        }
    </script>
</body>
</html>
)rawliteral";

// Helper function to replace template placeholders
String processor(const String& var) {
  if (var == "STATE1") return lightStates[0] ? "on" : "off";
  if (var == "STATE2") return lightStates[1] ? "on" : "off";
  if (var == "STATE3") return lightStates[2] ? "on" : "off";
  if (var == "STATE4") return lightStates[3] ? "on" : "off";
  if (var == "TEXT1") return lightStates[0] ? "ON" : "OFF";
  if (var == "TEXT2") return lightStates[1] ? "ON" : "OFF";
  if (var == "TEXT3") return lightStates[2] ? "ON" : "OFF";
  if (var == "TEXT4") return lightStates[3] ? "ON" : "OFF";
  return String();
}

void setup() {
  Serial.begin(115200);
  delay(10);
  
  // Initialize relay pins
  for (int i = 0; i < 4; i++) {
    pinMode(relayPins[i], OUTPUT);
    // Set initial state to OFF
    digitalWrite(relayPins[i], activeLow ? HIGH : LOW);
  }

  // Connect to Wi-Fi
  Serial.print("\nConnecting to ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println("");
  Serial.println("WiFi connected!");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());

  // Route for root / web page
  server.on("/", HTTP_GET, []() {
    String html = String(htmlTemplate);
    // Replace placeholders with current state so the page loads with correct statuses
    html.replace("%STATE1%", processor("STATE1"));
    html.replace("%STATE2%", processor("STATE2"));
    html.replace("%STATE3%", processor("STATE3"));
    html.replace("%STATE4%", processor("STATE4"));
    html.replace("%TEXT1%", processor("TEXT1"));
    html.replace("%TEXT2%", processor("TEXT2"));
    html.replace("%TEXT3%", processor("TEXT3"));
    html.replace("%TEXT4%", processor("TEXT4"));
    server.send(200, "text/html", html);
  });

  // Route to toggle a light via AJAX
  server.on("/toggle", HTTP_GET, []() {
    if (server.hasArg("light")) {
      String lightParam = server.arg("light");
      int lightIndex = lightParam.toInt() - 1; // Convert 1-4 to 0-3 array index
      
      if (lightIndex >= 0 && lightIndex < 4) {
        // Toggle the logical state
        lightStates[lightIndex] = !lightStates[lightIndex];
        
        // Apply to hardware pin
        if (activeLow) {
          digitalWrite(relayPins[lightIndex], lightStates[lightIndex] ? LOW : HIGH);
        } else {
          digitalWrite(relayPins[lightIndex], lightStates[lightIndex] ? HIGH : LOW);
        }
        
        Serial.printf("Light %d toggled to %s\n", lightIndex + 1, lightStates[lightIndex] ? "ON" : "OFF");
        
        // Return new state to the client Javascript
        server.send(200, "text/plain", lightStates[lightIndex] ? "1" : "0");
        return;
      }
    }
    server.send(400, "text/plain", "Bad Request");
  });

  // Start server
  server.begin();
  Serial.println("HTTP server started. You can now access the web interface.");
}

void loop() {
  server.handleClient();
}
