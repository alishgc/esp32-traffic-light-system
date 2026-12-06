#include <WiFi.h>
#include <WebServer.h>

// ==========================================
// TRAFFIC LIGHT GPIO PINS
// ==========================================

#define RED 23
#define YELLOW 22
#define GREEN 21

// ==========================================
// WIFI ACCESS POINT
// ==========================================

const char* ssid = "TrafficLight";
const char* password = "traffic123";

WebServer server(80);

// ==========================================
// TRAFFIC LIGHT STATE
// ==========================================

enum Light {
  RED_LIGHT,
  GREEN_LIGHT,
  YELLOW_LIGHT,
  OFF
};

enum Mode {
  AUTO,
  MANUAL
};

Light currentLight = RED_LIGHT;
Mode currentMode = AUTO;

unsigned long lastChange = 0;
unsigned long lightDuration = 4000;

// ==========================================
// DASHBOARD HTML
// NOTE: never write a closing-paren followed by a double quote
// inside this block. Use single-quoted attributes instead.
// ==========================================

const char dashboard[] PROGMEM = R"HTMLCONTENT(
<!DOCTYPE html>
<html lang="en">

<head>

<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="theme-color" content="#2b3a4a">

<title>Traffic Control | ESP32 — Alish GC</title>

<style>

* {
  box-sizing: border-box;
}

body {
  margin: 0;
  padding: 16px;
  background: #c8ccd0;
  color: #111111;
  font-family: Tahoma, Verdana, Arial, sans-serif;
  font-size: 13px;
  line-height: 1.4;
}

a {
  color: #0b4a8c;
  text-decoration: underline;
}

a:hover {
  color: #062b54;
}

button {
  font: inherit;
}

.app {
  max-width: 960px;
  margin: 0 auto;
  background: #f0f0f0;
  border: 1px solid #6e737b;
  box-shadow: 2px 2px 0 rgba(0, 0, 0, 0.15);
}

.topbar {
  display: flex;
  align-items: center;
  justify-content: space-between;
  flex-wrap: wrap;
  gap: 12px;
  padding: 10px 14px;
  background: #243447;
  color: #ffffff;
  border-bottom: 2px solid #15202b;
}

.brand h1 {
  margin: 0;
  font-size: 16px;
  font-weight: bold;
  letter-spacing: 0.2px;
}

.brand p {
  margin: 2px 0 0;
  color: #b8c4d0;
  font-size: 11px;
}

.topbar-meta {
  display: flex;
  align-items: center;
  gap: 10px;
}

.doc-link {
  padding: 4px 8px;
  background: #33485e;
  border: 1px solid #536b84;
  color: #e6eef7;
  font-size: 11px;
  text-decoration: none;
}

.doc-link:hover {
  background: #3e5670;
  color: #ffffff;
}

.connection {
  display: inline-flex;
  align-items: center;
  gap: 7px;
  padding: 4px 10px;
  background: #182330;
  border: 1px solid #45596e;
  color: #e2e8f0;
  font-family: 'Courier New', Courier, monospace;
  font-size: 12px;
  font-weight: bold;
}

.connection-dot {
  width: 9px;
  height: 9px;
  border-radius: 50%;
  background: #22c55e;
  border: 1px solid #0f2918;
  box-shadow: 0 0 6px #22c55e;
  flex-shrink: 0;
}

.dashboard {
  display: grid;
  grid-template-columns: 340px 1fr;
  gap: 14px;
  padding: 14px;
  align-items: start;
}

.panel {
  background: #ffffff;
  border: 1px solid #8a8f98;
}

.panel-heading {
  display: flex;
  align-items: center;
  justify-content: space-between;
  padding: 6px 10px;
  background: #dce2e8;
  border-bottom: 1px solid #8a8f98;
}

.panel-heading h2 {
  margin: 0;
  font-size: 12px;
  font-weight: bold;
  color: #1c2733;
  text-transform: uppercase;
}

.eyebrow {
  color: #4f5b66;
  font-family: 'Courier New', Courier, monospace;
  font-size: 11px;
  font-weight: bold;
}

.live-tag {
  color: #137333;
  font-family: 'Courier New', Courier, monospace;
  font-size: 11px;
  font-weight: bold;
}

.signal-body {
  padding: 12px;
}

.visual-area {
  display: flex;
  align-items: center;
  gap: 16px;
  padding: 14px;
  background: #e9edf1;
  border: 1px inset #b0b7c0;
}

.traffic {
  width: 66px;
  padding: 8px;
  display: flex;
  flex-direction: column;
  gap: 8px;
  background: #1c1f24;
  border: 2px solid #484e57;
  flex-shrink: 0;
}

.bulb {
  width: 44px;
  height: 44px;
  margin: 0 auto;
  border-radius: 50%;
  border: 2px solid #0e1013;
  background: #2f343d;
  opacity: 0.4;
}

.red.active {
  background: #ef2323;
  opacity: 1;
  box-shadow: 0 0 12px rgba(239, 35, 35, 0.85);
}

.yellow.active {
  background: #f5b800;
  opacity: 1;
  box-shadow: 0 0 12px rgba(245, 184, 0, 0.85);
}

.green.active {
  background: #16c94b;
  opacity: 1;
  box-shadow: 0 0 12px rgba(22, 201, 75, 0.85);
}

.current-state {
  min-width: 0;
}

#lightName {
  font-family: 'Courier New', Courier, monospace;
  font-size: 22px;
  font-weight: bold;
  color: #111111;
}

#stateDescription {
  margin-top: 4px;
  color: #444c56;
  font-size: 12px;
}

.stats {
  display: grid;
  grid-template-columns: 1fr 1fr;
  margin-top: 12px;
  border-top: 1px solid #9aa1ab;
  border-left: 1px solid #9aa1ab;
}

.stat {
  padding: 8px 10px;
  background: #f7f9fb;
  border-right: 1px solid #9aa1ab;
  border-bottom: 1px solid #9aa1ab;
}

.stat-label {
  color: #525c68;
  font-size: 10px;
  font-weight: bold;
  text-transform: uppercase;
}

.stat-value {
  margin-top: 4px;
  font-family: 'Courier New', Courier, monospace;
  font-size: 15px;
  font-weight: bold;
  color: #111111;
}

.controls-body {
  padding: 12px;
}

.control-section {
  padding: 10px 12px 12px;
  border: 1px solid #b4bac2;
  background: #f8f9fa;
}

.control-section + .control-section {
  margin-top: 12px;
}

.section-title {
  margin: 0 0 3px;
  font-size: 13px;
  font-weight: bold;
  color: #1c2733;
}

.section-description {
  margin: 0 0 10px;
  color: #525c68;
  font-size: 12px;
}

.control-grid {
  display: grid;
  grid-template-columns: 1fr 1fr;
  gap: 8px;
}

.control-btn {
  padding: 8px 10px;
  display: flex;
  align-items: center;
  gap: 10px;
  background: #e4e7eb;
  border-top: 2px solid #ffffff;
  border-left: 2px solid #ffffff;
  border-right: 2px solid #7d848d;
  border-bottom: 2px solid #7d848d;
  color: #111111;
  text-align: left;
  cursor: pointer;
}

.control-btn:hover {
  background: #d9dde2;
}

.control-btn:active {
  border-top: 2px solid #7d848d;
  border-left: 2px solid #7d848d;
  border-right: 2px solid #ffffff;
  border-bottom: 2px solid #ffffff;
  padding: 9px 9px 7px 11px;
}

.control-btn:disabled {
  cursor: wait;
  opacity: 0.6;
}

.control-symbol {
  width: 11px;
  height: 11px;
  flex: 0 0 11px;
  border-radius: 50%;
  border: 1px solid #333333;
}

.control-label {
  font-weight: bold;
  font-size: 12px;
}

.control-sub {
  display: block;
  margin-top: 1px;
  color: #4f5863;
  font-size: 11px;
}

.red-symbol {
  background: #ef2323;
}

.yellow-symbol {
  background: #f5b800;
}

.green-symbol {
  background: #16c94b;
}

.off-symbol {
  background: #6c757d;
}

.auto-btn {
  width: 100%;
  padding: 9px 12px;
  background: #2b547e;
  border-top: 2px solid #5985b2;
  border-left: 2px solid #5985b2;
  border-right: 2px solid #162d44;
  border-bottom: 2px solid #162d44;
  color: #ffffff;
  font-weight: bold;
  font-size: 12px;
  letter-spacing: 0.3px;
  cursor: pointer;
}

.auto-btn:hover {
  background: #234669;
}

.auto-btn:active {
  border-top: 2px solid #162d44;
  border-left: 2px solid #162d44;
  border-right: 2px solid #5985b2;
  border-bottom: 2px solid #5985b2;
}

.footer {
  display: flex;
  justify-content: space-between;
  flex-wrap: wrap;
  gap: 8px;
  margin-top: 12px;
  padding: 6px 8px;
  background: #e9edf1;
  border: 1px solid #b4bac2;
  color: #3e4752;
  font-family: 'Courier New', Courier, monospace;
  font-size: 11px;
}

.site-footer {
  display: flex;
  justify-content: space-between;
  align-items: center;
  flex-wrap: wrap;
  gap: 10px;
  padding: 8px 14px;
  background: #dce2e8;
  border-top: 1px solid #8a8f98;
  color: #2f3842;
  font-size: 11px;
}

.site-footer-links {
  display: flex;
  align-items: center;
  gap: 14px;
}

@media (max-width: 780px) {

  .dashboard {
    grid-template-columns: 1fr;
  }

}

@media (max-width: 520px) {

  body {
    padding: 8px;
  }

  .control-grid {
    grid-template-columns: 1fr;
  }

}

</style>
</head>

<body>

<main class='app'>

  <header class='topbar'>

    <div class='brand'>

      <h1>Traffic Control</h1>

      <p>ESP32 Traffic Management System</p>

    </div>

    <div class='topbar-meta'>

      <a class='doc-link'
         href='https://alishgc.com.np/blog/esp32-traffic-light-system'
         target='_blank'
         rel='noopener noreferrer'>
        [Blog]
      </a>

      <div class='connection' id='connection'>

        <span class='connection-dot' id='connectionDot'></span>

        <span id='connectionText'>
          Connecting to ESP32
        </span>

      </div>

    </div>

  </header>

  <section class='dashboard'>

    <article class='panel'>

      <div class='panel-heading'>

        <h2>Live Traffic Signal</h2>

        <span class='live-tag'>[LIVE]</span>

      </div>

      <div class='signal-body'>

        <div class='visual-area'>

          <div class='traffic'>

            <div id='red' class='bulb red'></div>
            <div id='yellow' class='bulb yellow'></div>
            <div id='green' class='bulb green'></div>

          </div>

          <div class='current-state'>

            <div id='lightName'>Loading...</div>

            <div id='stateDescription'>
              Waiting for ESP32 status
            </div>

          </div>

        </div>

        <div class='stats'>

          <div class='stat'>

            <div class='stat-label'>
              OPERATING MODE
            </div>

            <div class='stat-value' id='modeName'>
              --
            </div>

          </div>

          <div class='stat'>

            <div class='stat-label'>
              TIME REMAINING
            </div>

            <div class='stat-value' id='timer'>
              --
            </div>

          </div>

        </div>

      </div>

    </article>

    <article class='panel'>

      <div class='panel-heading'>

        <h2>Signal Controls</h2>

        <span class='eyebrow'>
          COMMAND CENTER
        </span>

      </div>

      <div class='controls-body'>

        <section class='control-section'>

          <h3 class='section-title'>
            Manual Control
          </h3>

          <p class='section-description'>
            Select a signal to control the LEDs directly.
          </p>

          <div class='control-grid'>

            <button class='control-btn' onclick='control("RED")'>

              <span class='control-symbol red-symbol'></span>

              <span>
                <span class='control-label'>RED</span>
                <span class='control-sub'>Stop signal</span>
              </span>

            </button>

            <button class='control-btn' onclick='control("YELLOW")'>

              <span class='control-symbol yellow-symbol'></span>

              <span>
                <span class='control-label'>YELLOW</span>
                <span class='control-sub'>Caution signal</span>
              </span>

            </button>

            <button class='control-btn' onclick='control("GREEN")'>

              <span class='control-symbol green-symbol'></span>

              <span>
                <span class='control-label'>GREEN</span>
                <span class='control-sub'>Go signal</span>
              </span>

            </button>

            <button class='control-btn' onclick='control("OFF")'>

              <span class='control-symbol off-symbol'></span>

              <span>
                <span class='control-label'>ALL OFF</span>
                <span class='control-sub'>Disable all signals</span>
              </span>

            </button>

          </div>

        </section>

        <section class='control-section'>

          <h3 class='section-title'>
            Automatic Operation
          </h3>

          <p class='section-description'>
            Run the predefined red, green and yellow cycle.
          </p>

          <button class='auto-btn' onclick='setAuto()'>
            &#8635; START AUTOMATIC MODE
          </button>

        </section>

        <div class='footer'>

          <span>
            ESP32 | Local Wi-Fi Access Point
          </span>

          <span>
            GPIO 23 / 22 / 21
          </span>

        </div>

      </div>

    </article>

  </section>

  <footer class='site-footer'>

    <span>
      Author:
      <strong>
        <a href='https://alishgc.com.np'
           target='_blank'
           rel='noopener noreferrer'>
          Alish GC
        </a>
      </strong>
    </span>

    <div class='site-footer-links'>

      <a href='https://alishgc.com.np/blog/esp32-traffic-light-system/'
         target='_blank'
         rel='noopener noreferrer'>
        alishgc.com.np/blog/esp32-traffic-light-system
      </a>

    </div>

  </footer>

</main>

<script>

async function control(light) {

  try {

    const response = await fetch('/api/light', {
      method: 'POST',
      headers: {
        'Content-Type': 'application/x-www-form-urlencoded'
      },
      body: 'value=' + light
    });

    if (!response.ok) {
      throw new Error('Command failed');
    }

    await updateStatus();

  } catch (error) {

    showDisconnected();

  }

}

async function setAuto() {

  try {

    const response = await fetch('/api/mode', {
      method: 'POST',
      headers: {
        'Content-Type': 'application/x-www-form-urlencoded'
      },
      body: 'value=AUTO'
    });

    if (!response.ok) {
      throw new Error('Command failed');
    }

    await updateStatus();

  } catch (error) {

    showDisconnected();

  }

}

function showDisconnected() {

  document.getElementById('connectionText').innerText = 'Disconnected';
  document.getElementById('connectionDot').style.background = '#ef2323';
  document.getElementById('connectionDot').style.boxShadow = '0 0 6px #ef2323';
  document.getElementById('lightName').innerText = 'Connection lost';
  document.getElementById('stateDescription').innerText = 'Check your ESP32 Wi-Fi connection';

}

async function updateStatus() {

  try {

    const response = await fetch('/api/status');

    if (!response.ok) {
      throw new Error('Status unavailable');
    }

    const data = await response.json();

    document.getElementById('connectionText').innerText = 'ESP32 Connected';
    document.getElementById('connectionDot').style.background = '#22c55e';
    document.getElementById('connectionDot').style.boxShadow = '0 0 6px #22c55e';

    document.getElementById('red').classList.toggle('active', data.light === 'RED');
    document.getElementById('yellow').classList.toggle('active', data.light === 'YELLOW');
    document.getElementById('green').classList.toggle('active', data.light === 'GREEN');

    document.getElementById('lightName').innerText = data.light;
    document.getElementById('modeName').innerText = data.mode;

    const descriptions = {
      RED: 'Vehicles must stop',
      YELLOW: 'Prepare to stop',
      GREEN: 'Vehicles may proceed',
      OFF: 'All signals are disabled'
    };

    document.getElementById('stateDescription').innerText =
      descriptions[data.light] || 'Signal status unavailable';

    document.getElementById('timer').innerText =
      data.mode === 'AUTO' && data.light !== 'OFF'
      ? data.remaining + ' sec'
      : '--';

  } catch (error) {

    showDisconnected();

  }

}

setInterval(updateStatus, 700);
updateStatus();

</script>

</body>
</html>
)HTMLCONTENT";

// ==========================================
// SET LED OUTPUTS
// ==========================================

void setLight(Light light) {

  currentLight = light;

  digitalWrite(RED, LOW);
  digitalWrite(YELLOW, LOW);
  digitalWrite(GREEN, LOW);

  if (light == RED_LIGHT) {
    digitalWrite(RED, HIGH);
    lightDuration = 4000;
  }
  else if (light == GREEN_LIGHT) {
    digitalWrite(GREEN, HIGH);
    lightDuration = 4000;
  }
  else if (light == YELLOW_LIGHT) {
    digitalWrite(YELLOW, HIGH);
    lightDuration = 2000;
  }

  lastChange = millis();
}

// ==========================================
// AUTOMATIC TRAFFIC CYCLE
// ==========================================

void updateAuto() {

  if (currentMode != AUTO) return;
  if (currentLight == OFF) return;

  if (millis() - lastChange >= lightDuration) {

    if (currentLight == RED_LIGHT) {
      setLight(GREEN_LIGHT);
    }
    else if (currentLight == GREEN_LIGHT) {
      setLight(YELLOW_LIGHT);
    }
    else if (currentLight == YELLOW_LIGHT) {
      setLight(RED_LIGHT);
    }

  }
}

// ==========================================
// API: SEND DASHBOARD
// ==========================================

void handleRoot() {

  server.send_P(200, "text/html", dashboard);

}

// ==========================================
// API: MANUAL LIGHT CONTROL
// ==========================================

void handleLight() {

  if (!server.hasArg("value")) {

    server.send(400, "text/plain", "Missing light");

    return;

  }

  String value = server.arg("value");

  if (value == "RED") {

    currentMode = MANUAL;
    setLight(RED_LIGHT);

  }
  else if (value == "YELLOW") {

    currentMode = MANUAL;
    setLight(YELLOW_LIGHT);

  }
  else if (value == "GREEN") {

    currentMode = MANUAL;
    setLight(GREEN_LIGHT);

  }
  else if (value == "OFF") {

    currentMode = MANUAL;
    setLight(OFF);

  }
  else {

    server.send(400, "text/plain", "Invalid light");

    return;

  }

  server.send(200, "text/plain", "OK");

}

// ==========================================
// API: AUTOMATIC MODE
// ==========================================

void handleMode() {

  if (server.arg("value") == "AUTO") {

    currentMode = AUTO;

    setLight(RED_LIGHT);

    server.send(200, "text/plain", "AUTO");

  }
  else {

    server.send(400, "text/plain", "Invalid mode");

  }

}

// ==========================================
// API: CURRENT STATUS
// ==========================================

void handleStatus() {

  String lightName = "OFF";

  if (currentLight == RED_LIGHT) {
    lightName = "RED";
  }

  if (currentLight == GREEN_LIGHT) {
    lightName = "GREEN";
  }

  if (currentLight == YELLOW_LIGHT) {
    lightName = "YELLOW";
  }

  String modeName = currentMode == AUTO ? "AUTO" : "MANUAL";

  unsigned long remaining = 0;

  if (currentMode == AUTO && currentLight != OFF) {

    unsigned long elapsed = millis() - lastChange;

    if (elapsed < lightDuration) {

      remaining = (lightDuration - elapsed + 999) / 1000;

    }

  }

  String json = "{";

  json += "\"light\":\"" + lightName + "\",";

  json += "\"mode\":\"" + modeName + "\",";

  json += "\"remaining\":" + String(remaining);

  json += "}";

  server.send(200, "application/json", json);

}

// ==========================================
// SETUP
// ==========================================

void setup() {

  Serial.begin(115200);

  pinMode(RED, OUTPUT);
  pinMode(YELLOW, OUTPUT);
  pinMode(GREEN, OUTPUT);

  setLight(RED_LIGHT);

  Serial.println();
  Serial.println("Starting Traffic Light...");

  WiFi.mode(WIFI_AP);

  bool apStarted = WiFi.softAP(ssid, password);

  if (apStarted) {

    Serial.println("WiFi started!");

    Serial.print("Network: ");
    Serial.println(ssid);

    Serial.print("Dashboard IP: ");
    Serial.println(WiFi.softAPIP());

  }
  else {

    Serial.println("WiFi Access Point failed!");

  }

  server.on("/", HTTP_GET, handleRoot);

  server.on("/api/light", HTTP_POST, handleLight);

  server.on("/api/mode", HTTP_POST, handleMode);

  server.on("/api/status", HTTP_GET, handleStatus);

  server.begin();

  Serial.println("Web server ready!");

}

// ==========================================
// MAIN LOOP
// ==========================================

void loop() {

  server.handleClient();

  updateAuto();

}