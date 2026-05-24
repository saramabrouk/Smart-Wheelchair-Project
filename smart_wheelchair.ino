#include <Arduino.h>
#include <WebServer.h>
#include <WiFi.h>

const char *AP_SSID = "TwoWheelRobot";
const char *AP_PASSWORD = "12345678";

const int ENA_PIN = 19;
const int ENB_PIN = 15;
const int IN1_PIN = 18;
const int IN2_PIN = 5;
const int IN3_PIN = 4;
const int IN4_PIN = 2;

const int FRONT_TRIG_PIN = 27;
const int FRONT_ECHO_PIN = 14;
const int BACK_TRIG_PIN = 13;
const int BACK_ECHO_PIN = 12;

const int LEFT_MOTOR_SPEED = 165;  // 0 to 255
const int RIGHT_MOTOR_SPEED = 180; // 0 to 255
const float OBSTACLE_DISTANCE_CM = 15.0;
const unsigned long ECHO_TIMEOUT_US = 30000;
const unsigned long SENSOR_INTERVAL_MS = 120;
const unsigned long COMMAND_TIMEOUT_MS = 700;

WebServer server(80);

float frontDistanceCm = -1.0;
float backDistanceCm = -1.0;
String currentCommand = "stop";
unsigned long lastSensorReadMs = 0;
unsigned long lastCommandMs = 0;

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!doctype html>
<html lang="en">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Two Wheel Robot</title>
  <style>
    :root {
      color-scheme: dark;
      font-family: Arial, Helvetica, sans-serif;
      background: #101418;
      color: #f4f7fb;
    }

    body {
      margin: 0;
      min-height: 100vh;
      display: grid;
      place-items: center;
      padding: 18px;
      box-sizing: border-box;
    }

    main {
      width: min(440px, 100%);
    }

    h1 {
      margin: 0 0 18px;
      font-size: 28px;
      text-align: center;
    }

    .panel {
      background: #1b232c;
      border: 1px solid #2d3a46;
      border-radius: 8px;
      padding: 16px;
      margin-bottom: 14px;
    }

    .readings {
      display: grid;
      grid-template-columns: 1fr 1fr;
      gap: 12px;
    }

    .reading {
      background: #121920;
      border-radius: 8px;
      padding: 14px;
      text-align: center;
    }

    .label {
      color: #9fb0c3;
      font-size: 14px;
      margin-bottom: 6px;
    }

    .value {
      font-size: 26px;
      font-weight: 700;
    }

    .blocked {
      color: #ff6b6b;
    }

    .controller {
      display: grid;
      grid-template-columns: repeat(3, 1fr);
      grid-template-rows: repeat(3, 82px);
      gap: 10px;
    }

    button {
      border: 0;
      border-radius: 8px;
      background: #2d89ef;
      color: white;
      font-size: 18px;
      font-weight: 700;
      touch-action: none;
      user-select: none;
    }

    button:active {
      transform: scale(0.97);
      background: #1f6fc8;
    }

    button:disabled {
      background: #3a424c;
      color: #7f8b98;
      transform: none;
    }

    #forward {
      grid-column: 2;
      grid-row: 1;
    }

    #left {
      grid-column: 1;
      grid-row: 2;
    }

    #stop {
      grid-column: 2;
      grid-row: 2;
      background: #d94848;
    }

    #right {
      grid-column: 3;
      grid-row: 2;
    }

    #backward {
      grid-column: 2;
      grid-row: 3;
    }

    .status {
      min-height: 22px;
      color: #b8c7d8;
      text-align: center;
      font-size: 15px;
    }
  </style>
</head>
<body>
  <main>
    <h1>Two Wheel Robot</h1>

    <section class="panel readings">
      <div class="reading">
        <div class="label">Front</div>
        <div id="frontValue" class="value">--</div>
      </div>
      <div class="reading">
        <div class="label">Back</div>
        <div id="backValue" class="value">--</div>
      </div>
    </section>

    <section class="panel controller">
      <button id="forward" data-command="forward">Forward</button>
      <button id="left" data-command="left">Left</button>
      <button id="stop" data-command="stop">Stop</button>
      <button id="right" data-command="right">Right</button>
      <button id="backward" data-command="backward">Backward</button>
    </section>

    <section id="status" class="status">Connecting...</section>
  </main>

  <script>
    const buttons = document.querySelectorAll("button[data-command]");
    const frontValue = document.getElementById("frontValue");
    const backValue = document.getElementById("backValue");
    const statusText = document.getElementById("status");
    let activeCommand = "stop";
    let repeatTimer = null;

    function distanceText(value) {
      return value < 0 ? "--" : ${value.toFixed(1)} cm;
    }

    async function sendCommand(command) {
      try {
        await fetch(/cmd?move=${command}, { cache: "no-store" });
      } catch (error) {
        statusText.textContent = "Connection lost";
      }
    }

    function startCommand(command) {
      activeCommand = command;
      sendCommand(command);
      clearInterval(repeatTimer);

      if (command !== "stop") {
        repeatTimer = setInterval(() => sendCommand(activeCommand), 180);
      }
    }

    function stopCommand() {
      activeCommand = "stop";
      clearInterval(repeatTimer);
      sendCommand("stop");
    }

    buttons.forEach((button) => {
      const command = button.dataset.command;

      button.addEventListener("pointerdown", (event) => {
        event.preventDefault();
        startCommand(command);
      });

      if (command !== "stop") {
        button.addEventListener("pointerup", stopCommand);
        button.addEventListener("pointercancel", stopCommand);
        button.addEventListener("pointerleave", stopCommand);
      }
    });

    async function updateState() {
      try {
        const response = await fetch("/data", { cache: "no-store" });
        const data = await response.json();

        frontValue.textContent = distanceText(data.front);
        backValue.textContent = distanceText(data.back);
        frontValue.classList.toggle("blocked", data.frontSensorBlocked);
        backValue.classList.toggle("blocked", data.backSensorBlocked);

        document.getElementById("forward").disabled = data.forwardBlocked;
        document.getElementById("backward").disabled = data.backwardBlocked;

        statusText.textContent = data.status;
      } catch (error) {
        statusText.textContent = "Connection lost";
      }
    }

    updateState();
    setInterval(updateState, 250);
  </script>
</body>
</html>
)rawliteral";

float readUltrasonicCm(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  unsigned long duration = pulseIn(echoPin, HIGH, ECHO_TIMEOUT_US);

  if (duration == 0) {
    return -1.0;
  }

  return duration * 0.0343 / 2.0;
}

bool hasFrontObstacle() {
  return frontDistanceCm > 0 && frontDistanceCm <= OBSTACLE_DISTANCE_CM;
}

bool hasBackObstacle() {
  return backDistanceCm > 0 && backDistanceCm <= OBSTACLE_DISTANCE_CM;
}

void updateSensors() {
  if (millis() - lastSensorReadMs < SENSOR_INTERVAL_MS) {
    return;
  }

  lastSensorReadMs = millis();
  frontDistanceCm = readUltrasonicCm(FRONT_TRIG_PIN, FRONT_ECHO_PIN);
  delay(20);
  backDistanceCm = readUltrasonicCm(BACK_TRIG_PIN, BACK_ECHO_PIN);
}

void setLeftMotor(int speed, bool forward) {
  digitalWrite(IN1_PIN, forward ? HIGH : LOW);
  digitalWrite(IN2_PIN, forward ? LOW : HIGH);
  analogWrite(ENA_PIN, speed);
}

void setRightMotor(int speed, bool forward) {
  digitalWrite(IN3_PIN, forward ? HIGH : LOW);
  digitalWrite(IN4_PIN, forward ? LOW : HIGH);
  analogWrite(ENB_PIN, speed);
}

void stopMotors() {
  analogWrite(ENA_PIN, 0);
  analogWrite(ENB_PIN, 0);
  digitalWrite(IN1_PIN, LOW);
  digitalWrite(IN2_PIN, LOW);
  digitalWrite(IN3_PIN, LOW);
  digitalWrite(IN4_PIN, LOW);
}

void applyCommand(const String &command) {
  updateSensors();

  if (command == "forward") {
    if (hasBackObstacle()) {
      stopMotors();
      currentCommand = "blocked_back";
      return;
    }

    setLeftMotor(LEFT_MOTOR_SPEED, true);
    setRightMotor(RIGHT_MOTOR_SPEED, true);
    currentCommand = "forward";
    return;
  }

  if (command == "backward") {
    if (hasFrontObstacle()) {
      stopMotors();
      currentCommand = "blocked_front";
      return;
    }

    setLeftMotor(LEFT_MOTOR_SPEED, false);
    setRightMotor(RIGHT_MOTOR_SPEED, false);
    currentCommand = "backward";
    return;
  }

  if (command == "left") {
    setLeftMotor(LEFT_MOTOR_SPEED, false);
    setRightMotor(RIGHT_MOTOR_SPEED, true);
    currentCommand = "left";
    return;
  }

  if (command == "right") {
    setLeftMotor(LEFT_MOTOR_SPEED, true);
    setRightMotor(RIGHT_MOTOR_SPEED, false);
    currentCommand = "right";
    return;
  }

  stopMotors();
  currentCommand = "stop";
}

String statusMessage() {
  if (hasBackObstacle() && currentCommand == "blocked_back") {
    return "Back obstacle: forward locked";
  }

  if (hasFrontObstacle() && currentCommand == "blocked_front") {
    return "Front obstacle: backward locked";
  }

  if (hasFrontObstacle()) {
    return "Front obstacle detected";
  }

  if (hasBackObstacle()) {
    return "Back obstacle detected";
  }

  return "Command: " + currentCommand;
}

void handleRoot() {
  server.send_P(200, "text/html", INDEX_HTML);
}

void handleCommand() {
  String command = server.arg("move");

  if (command != "forward" && command != "backward" && command != "left" &&
      command != "right" && command != "stop") {
    command = "stop";
  }

  lastCommandMs = millis();
  applyCommand(command);
  server.send(200, "text/plain", currentCommand);
}

void handleData() {
  updateSensors();

  String json = "{";
  json += "\"front\":" + String(frontDistanceCm, 1) + ",";
  json += "\"back\":" + String(backDistanceCm, 1) + ",";
  json += "\"frontSensorBlocked\":" + String(hasFrontObstacle() ? "true" : "false") + ",";
  json += "\"backSensorBlocked\":" + String(hasBackObstacle() ? "true" : "false") + ",";
  json += "\"forwardBlocked\":" + String(hasBackObstacle() ? "true" : "false") + ",";
  json += "\"backwardBlocked\":" + String(hasFrontObstacle() ? "true" : "false") + ",";
  json += "\"command\":\"" + currentCommand + "\",";
  json += "\"status\":\"" + statusMessage() + "\"";
  json += "}";

  server.send(200, "application/json", json);
}

void setupPins() {
  pinMode(ENA_PIN, OUTPUT);
  pinMode(ENB_PIN, OUTPUT);
  pinMode(IN1_PIN, OUTPUT);
  pinMode(IN2_PIN, OUTPUT);
  pinMode(IN3_PIN, OUTPUT);
  pinMode(IN4_PIN, OUTPUT);

  pinMode(FRONT_TRIG_PIN, OUTPUT);
  pinMode(FRONT_ECHO_PIN, INPUT);
  pinMode(BACK_TRIG_PIN, OUTPUT);
  pinMode(BACK_ECHO_PIN, INPUT);

  digitalWrite(FRONT_TRIG_PIN, LOW);
  digitalWrite(BACK_TRIG_PIN, LOW);
  stopMotors();
}

void setup() {
  Serial.begin(115200);
  setupPins();

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASSWORD);

  server.on("/", handleRoot);
  server.on("/cmd", handleCommand);
  server.on("/data", handleData);
  server.begin();

  Serial.println("Robot controller started");
  Serial.print("WiFi network: ");
  Serial.println(AP_SSID);
  Serial.print("Password: ");
  Serial.println(AP_PASSWORD);
  Serial.print("Open: http://");
  Serial.println(WiFi.softAPIP());
}

void loop() {
  server.handleClient();
  updateSensors();

  if (currentCommand == "forward" && hasBackObstacle()) {
    stopMotors();
    currentCommand = "blocked_back";
  }

  if (currentCommand == "backward" && hasFrontObstacle()) {
    stopMotors();
    currentCommand = "blocked_front";
  }

  if (millis() - lastCommandMs > COMMAND_TIMEOUT_MS &&
      currentCommand != "stop" &&
      currentCommand != "blocked_front" &&
      currentCommand != "blocked_back") {
    stopMotors();
    currentCommand = "stop";
  }
}