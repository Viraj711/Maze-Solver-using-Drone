#include <WiFi.h>
#include <WebServer.h>

// Motor control pins
#define ENA 5    // Left motors enable (PWM)
#define IN1 18
#define IN2 19
#define ENB 17   // Right motors enable (PWM)
#define IN3 21
#define IN4 22

// Wi-Fi credentials (ESP32 Access Point)
const char* ssid = "ESP32_Car";
const char* password = "12345678";

WebServer server(80);

// Motor speed (0-255 for PWM)
int speedVal1 = 150; //for forward and backward
int speedVal2 = 175; //for left and right

// ================= Motor Control Functions =================
void forward() {
  analogWrite(ENA, speedVal2);
  analogWrite(ENB, speedVal2);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void backward() {
  analogWrite(ENA, speedVal2);
  analogWrite(ENB, speedVal2);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void left() {
  analogWrite(ENA, speedVal1);
  analogWrite(ENB, speedVal1);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void right() {
  analogWrite(ENA, speedVal1);
  analogWrite(ENB, speedVal1);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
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
          if (event.repeat) return; // Prevent holding key from flooding requests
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
          // Stop when key is released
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

  // Set pins as outputs
  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  stopCar();

  // Start Wi-Fi in Access Point mode
  WiFi.softAP(ssid, password);
  Serial.println("WiFi Access Point Started");
  Serial.print("IP Address: ");
  Serial.println(WiFi.softAPIP());

  // Web routes
  server.on("/", []() { server.send(200, "text/html", htmlPage()); });
  server.on("/forward", []() { forward(); server.send(200, "text/html", htmlPage()); });
  server.on("/backward", []() { backward(); server.send(200, "text/html", htmlPage()); });
  server.on("/left", []() { left(); server.send(200, "text/html", htmlPage()); });
  server.on("/right", []() { right(); server.send(200, "text/html", htmlPage()); });
  server.on("/stop", []() { stopCar(); server.send(200, "text/html", htmlPage()); });

  server.begin();
}

void loop() {
  server.handleClient();
}