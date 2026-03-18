#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>   // added for Pi trigger

// Motor control pins
#define ENA 5    // Left motors enable (PWM)
#define IN1 18
#define IN2 19
#define ENB 17   // Right motors enable (PWM)
#define IN3 21
#define IN4 22

// Pushbutton pin
#define BUTTON_PIN 4   // D4 pin

// Wi-Fi credentials (ESP32 Access Point)
const char* ssid = "ESP32_Car";
const char* password = "12345678";

// Raspberry Pi IP inside ESP32 AP network
const char* raspi_ip = "192.168.4.2";   // adjust if your Pi has different IP

WebServer server(80);

// Motor speed (default values, can be overridden by ?power=xxx)
int speedVal1 = 150; // for forward and backward
int speedVal2 = 175; // for left and right

// ================= Motor Control Functions =================
void forward(int power) {
  analogWrite(ENA, power);
  analogWrite(ENB, power);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void backward(int power) {
  analogWrite(ENA, power);
  analogWrite(ENB, power);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void left(int power) {
  analogWrite(ENA, power);
  analogWrite(ENB, power);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void right(int power) {
  analogWrite(ENA, power);
  analogWrite(ENB, power);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void stopCar() {
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

// ================= Web Interface =================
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
            case "ArrowUp":
              fetch('/forward');
              break;
            case "ArrowDown":
              fetch('/backward');
              break;
            case "ArrowLeft":
              fetch('/left');
              break;
            case "ArrowRight":
              fetch('/right');
              break;
            case "Space":
              fetch('/stop');
              break;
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
    </body>
    </html>
  )rawliteral";
}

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

  // Web routes with optional power argument
  server.on("/", []() { server.send(200, "text/html", htmlPage()); });

  server.on("/forward", []() {
    int power = server.hasArg("power") ? server.arg("power").toInt() : speedVal1;
    forward(power);
    server.send(200, "text/plain", "Forward with power " + String(power));
  });

  server.on("/backward", []() {
    int power = server.hasArg("power") ? server.arg("power").toInt() : speedVal1;
    backward(power);
    server.send(200, "text/plain", "Backward with power " + String(power));
  });

  server.on("/left", []() {
    int power = server.hasArg("power") ? server.arg("power").toInt() : speedVal2;
    left(power);
    server.send(200, "text/plain", "Left with power " + String(power));
  });

  server.on("/right", []() {
    int power = server.hasArg("power") ? server.arg("power").toInt() : speedVal2;
    right(power);
    server.send(200, "text/plain", "Right with power " + String(power));
  });

  server.on("/stop", []() {
    stopCar();
    server.send(200, "text/plain", "Stopped");
  });

  server.begin();
}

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