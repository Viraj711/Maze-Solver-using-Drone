#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>

// ================== Motor Pins ==================
#define ENA 5    // Left motors enable (PWM)
#define IN1 18
#define IN2 19
#define ENB 17   // Right motors enable (PWM)
#define IN3 21
#define IN4 22

// Pushbutton pin
#define BUTTON_PIN 4   // D4 pin

// ================== Wi-Fi ==================
const char* ssid = "ESP32_Car";
const char* password = "12345678";

// Raspberry Pi IP inside ESP32 AP network
const char* raspi_ip = "192.168.4.2";   // adjust if your Pi has different IP

WebServer server(80);

// ================== Default Speeds ==================
int cruiseSpeed = 70;     // steady speed after boost
int boostPower  = 90;     // initial pickup torque
int boostTime   = 150;    // ms boost duration (100–200 ms works well)
float brakeFactor = 0.8;  // braking strength (0.0 = none, 1.0 = equal, >1 stronger)

// ================== Track Last Command ==================
String lastCommand = "stop";
int lastLeftPower = 0;
int lastRightPower = 0;

// ================== Motor Functions ==================
void driveMotors(int leftPower, int rightPower, bool forwardDir = true) {
  analogWrite(ENA, leftPower);
  analogWrite(ENB, rightPower);

  if (forwardDir) {
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);
  } else {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);
  }
}

void forward(int leftPower, int rightPower) {
  // Torque boost
  // Drop to requested cruise speed
  driveMotors(leftPower, rightPower, true);

  lastCommand = "forward";
  lastLeftPower = leftPower;
  lastRightPower = rightPower;
}

void backward(int leftPower, int rightPower) {
  driveMotors(leftPower, rightPower, false);
  lastCommand = "backward";
  lastLeftPower = leftPower;
  lastRightPower = rightPower;
}

void left(int leftPower, int rightPower) {
  // Torque boost
  analogWrite(ENA, leftPower);
  analogWrite(ENB, rightPower);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  // Drop to cruise

  lastCommand = "left";
  lastLeftPower = leftPower;
  lastRightPower = rightPower;
}

void right(int leftPower, int rightPower) {
  // Torque boost
  analogWrite(ENA, leftPower);
  analogWrite(ENB, rightPower);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  // Drop to cruise


  lastCommand = "right";
  lastLeftPower = leftPower;
  lastRightPower = rightPower;
}

void stopCar() {
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
  lastCommand = "stop";
}

// ================== Web Page ==================
String htmlPage() {
  return R"rawliteral(
    <!DOCTYPE html>
    <html>
    <head>
      <title>ESP32 RC Car</title>
      <style>
        body { text-align: center; font-family: Arial; }
        button { width: 100px; height: 50px; font-size: 20px; margin: 10px; }
      </style>
      <script>
        document.addEventListener("keydown", function(event) {
          if (event.repeat) return;
          switch(event.code) {
            case "ArrowUp":    fetch('/forward'); break;
            case "ArrowDown":  fetch('/backward'); break;
            case "ArrowLeft":  fetch('/left'); break;
            case "ArrowRight": fetch('/right'); break;
            case "Space":      fetch('/stop'); break;
          }
        });

        document.addEventListener("keyup", function(event) {
          switch(event.code) {
            case "ArrowUp":
            case "ArrowDown":
            case "ArrowLeft":
            case "ArrowRight":
              fetch('/stop');
              break;
          }
        });
      </script>
    </head>
    <body>
      <h1>ESP32 RC Car</h1>
      <p>Use Arrow Keys to Drive, Space to Brake</p>
      <button onclick="location.href='/forward'">Forward</button><br>
      <button onclick="location.href='/left'">Left</button>
      <button onclick="location.href='/stop'">Stop</button>
      <button onclick="location.href='/right'">Right</button><br>
      <button onclick="location.href='/backward'">Backward</button>
      <p>Custom power example:</p>
      <code>/forward?leftPower=80&rightPower=100</code>
    </body>
    </html>
  )rawliteral";
}

// ================== Setup ==================
void setup() {
  Serial.begin(115200);

  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  pinMode(BUTTON_PIN, INPUT_PULLUP); // pushbutton with GND

  stopCar();

  WiFi.softAP(ssid, password);
  Serial.println("WiFi Access Point Started");
  Serial.print("IP Address: ");
  Serial.println(WiFi.softAPIP());

  // Routes
  server.on("/", []() { server.send(200, "text/html", htmlPage()); });

  server.on("/forward", []() {
    int leftPower  = server.hasArg("leftPower")  ? server.arg("leftPower").toInt()  : cruiseSpeed;
    int rightPower = server.hasArg("rightPower") ? server.arg("rightPower").toInt() : cruiseSpeed;
    forward(leftPower, rightPower);
    server.send(200, "text/plain", "Forward L:" + String(leftPower) + " R:" + String(rightPower));
  });

  server.on("/backward", []() {
    int leftPower  = server.hasArg("leftPower")  ? server.arg("leftPower").toInt()  : cruiseSpeed;
    int rightPower = server.hasArg("rightPower") ? server.arg("rightPower").toInt() : cruiseSpeed;
    backward(leftPower, rightPower);
    server.send(200, "text/plain", "Backward L:" + String(leftPower) + " R:" + String(rightPower));
  });

  server.on("/left", []() {
    int leftPower  = server.hasArg("leftPower")  ? server.arg("leftPower").toInt()  : cruiseSpeed;
    int rightPower = server.hasArg("rightPower") ? server.arg("rightPower").toInt() : cruiseSpeed;
    left(leftPower, rightPower);
    server.send(200, "text/plain", "Left L:" + String(leftPower) + " R:" + String(rightPower));
  });

  server.on("/right", []() {
    int leftPower  = server.hasArg("leftPower")  ? server.arg("leftPower").toInt()  : cruiseSpeed;
    int rightPower = server.hasArg("rightPower") ? server.arg("rightPower").toInt() : cruiseSpeed;
    right(leftPower, rightPower);
    server.send(200, "text/plain", "Right L:" + String(leftPower) + " R:" + String(rightPower));
  });

  server.on("/stop", []() {
    if (lastCommand == "forward") {
      int brakeLeft  = (int)(lastLeftPower  * brakeFactor);
      int brakeRight = (int)(lastRightPower * brakeFactor);
      backward(brakeLeft, brakeRight);
      delay(100);
    }
    stopCar();
    server.send(200, "text/plain", "Stopped");
  });

  server.begin();
}

// ================== Loop ==================
void loop() {
  server.handleClient();

  // Button check
  static int lastState = HIGH;
  int buttonState = digitalRead(BUTTON_PIN);

  if (buttonState == LOW && lastState == HIGH) {
    Serial.println("🔘 Button pressed, sending trigger to Pi...");

    HTTPClient http;
    String url = "http://" + String(raspi_ip) + ":5000/start";
    http.begin(url);
    int httpCode = http.GET();
    if (httpCode > 0) {
      Serial.printf("Response: %d\n", httpCode);
      Serial.println(http.getString());
    } else {
      Serial.printf("HTTP error: %d\n", httpCode);
    }
    http.end();
    delay(500); // debounce
  }

  lastState = buttonState;
}