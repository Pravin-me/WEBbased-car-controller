#include <WiFi.h>
#include <WebServer.h>

String command = "stop"; // Default to stop 
const int ena = 18, enb = 4;
const int motor1pin1 = 5, motor1pin2 = 12, motor2pin1 = 13, motor2pin2 = 14;

int speed = 0; // Current mapped speed (0 to 4095)
int frequency = 9000;
int resolution = 12; // 12-bit resolution means duty cycle goes from 0 to 4095

// AP Configuration
const char* ssid = "ESP32-Router";
const char* password = "12345678";
IPAddress local_ip(192, 168, 1, 1);
IPAddress gateway(192, 168, 1, 1);
IPAddress subnet(255, 255, 255, 0);

WebServer server(80);

// HTML Content with Enhanced, Reliable Event Handling
const char* htmlPage = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
  <title>ESP32 Web Server</title>
  <style>
    body { 
      font-family: Arial, sans-serif; 
      text-align: center; 
      padding: 30px; 
      user-select: none; 
      -webkit-user-select: none; 
    }
    h1 { color: #333; margin-bottom: 5px;}
    button { 
      padding: 15px 30px; 
      margin: 10px; 
      font-size: 18px; 
      font-weight: bold;
      touch-action: none; 
    }
    .slider-container { margin-top: 30px; }
    input[type=range] { width: 80%; max-width: 300px; height: 20px; }
  </style>
</head>
<body>
  <h1>ESP32 Access Point</h1>
  <p>Press and hold to move. Release to stop.</p>
  
  <div><button id="btn-forward">FORWARD</button><br><br></div>
  <div>
    <button id="btn-left">LEFT</button>
    <button id="btn-right">RIGHT</button><br><br>
  </div>
  <div><button id="btn-reverse">REVERSE</button></div>
  
  <div class="slider-container">
    <h1>Throttle: <span id="throttlevalue">0</span>%</h1>
    <input id="slider" type="range" min="0" max="100" value="0">
  </div>

<script>
  let lastSentState = "stop";
  let currentRaceValue = 0; // Global declaration so all functions can see it

  // Handle Slider changes
  document.getElementById("slider").oninput = function() {
    currentRaceValue = this.value;
    document.getElementById("throttlevalue").innerHTML = currentRaceValue;
    
    // Send the speed change to the server immediately
    fetch('/control?race=' + currentRaceValue)
      .catch(error => console.error('Error:', error));
  };

  function sendCommand(state) {
    if (state === lastSentState) return; 
    lastSentState = state;

    fetch('/control?state=' + state)
      .then(response => {
        if (response.ok) console.log("Sent state: " + state);
      })
      .catch(error => console.error('Error:', error));
  }

  function setupButton(id, stateValue) {
    const btn = document.getElementById(id);
    
    // Mouse events (Desktop)
    btn.addEventListener('mousedown', (e) => { e.preventDefault(); sendCommand(stateValue); });
    btn.addEventListener('mouseup', (e) => { e.preventDefault(); sendCommand('stop'); });
    
    // Touch events (Mobile)
    btn.addEventListener('touchstart', (e) => { e.preventDefault(); sendCommand(stateValue); });
    btn.addEventListener('touchend', (e) => { e.preventDefault(); sendCommand('stop'); });
  }

  // Bind the directional buttons
  setupButton('btn-forward', 'forward');
  setupButton('btn-left', 'left');
  setupButton('btn-right', 'right');
  setupButton('btn-reverse', 'reverse');
</script>   
</body>
</html>
)rawliteral";

void pulldown() {
  // Sets physical output speeds to 0
  ledcWrite(ena, 0);
  ledcWrite(enb, 0);
}

void setup() {
  Serial.begin(115200);
  
  // Configure motor direction control pins
  pinMode(motor1pin1, OUTPUT);
  pinMode(motor1pin2, OUTPUT);
  pinMode(motor2pin1, OUTPUT);
  pinMode(motor2pin2, OUTPUT);
  
  // Attach PWM channels to your Enable Pins
  ledcAttach(ena, frequency, resolution);
  ledcAttach(enb, frequency, resolution);
  pulldown(); 

  WiFi.softAP(ssid, password);
  WiFi.softAPConfig(local_ip, gateway, subnet);
  
  server.on("/", []() {
    server.send(200, "text/html", htmlPage);
  });

  // Universal handler processing individual argument inputs smoothly
  server.on("/control", HTTP_GET, []() {
    if (server.hasArg("state")) {
      command = server.arg("state"); 
      Serial.println("State changed to: " + command);
    } 
    
    if (server.hasArg("race")) {
      int sliderVal = server.arg("race").toInt(); // Convert string input to integer (0 - 100)
      
      // Map 0-100% slider to 12-bit resolution limits (0-4095)
      speed = map(sliderVal, 0, 100, 0, 4095); 
      Serial.print("Speed updated to: ");
      Serial.println(speed);
    }
    
    server.send(200, "text/plain", "OK");
  });

  server.begin();
  Serial.println("HTTP server started");
}

void loop() {
  server.handleClient();

  if (command == "forward") {
    digitalWrite(motor1pin1, HIGH);
    digitalWrite(motor1pin2, LOW);
    digitalWrite(motor2pin1, HIGH);
    digitalWrite(motor2pin2, LOW);
    
    ledcWrite(ena, speed);
    ledcWrite(enb, speed);
  } 
  else if (command == "left") {
    digitalWrite(motor1pin1, HIGH);
    digitalWrite(motor1pin2, LOW);
    digitalWrite(motor2pin1, LOW);
    digitalWrite(motor2pin2, HIGH);
    
    ledcWrite(ena, speed);
    ledcWrite(enb, speed);
  } 
  else if (command == "right") {
    digitalWrite(motor1pin1, LOW);
    digitalWrite(motor1pin2, HIGH);
    digitalWrite(motor2pin1, HIGH);
    digitalWrite(motor2pin2, LOW);
    
    ledcWrite(ena, speed);
    ledcWrite(enb, speed);
  } 
  else if (command == "reverse") {
    digitalWrite(motor1pin1, LOW);
    digitalWrite(motor1pin2, HIGH);
    digitalWrite(motor2pin1, LOW);
    digitalWrite(motor2pin2, HIGH);
    
    ledcWrite(ena, speed);
    ledcWrite(enb, speed);
  } 
  else if (command == "stop") {
    pulldown(); 
  }
}