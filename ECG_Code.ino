#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

#define ECG_PIN A0

// Wi-Fi hotspot details
const char* ssid = "ECG_Monitor";
const char* password = "ecg12345";

ESP8266WebServer server(80);

// ECG sampling: 250 samples/second
const unsigned long sampleInterval = 4000;
unsigned long lastSample = 0;

int ecgValue = 0;
float baseline = 0;
float signal = 0;

// Experimental BPM detection
const float threshold = 35.0;
bool peakDetected = false;

unsigned long lastBeat = 0;
unsigned long previousBeat = 0;
int bpm = 0;

const char webpage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Wireless ECG Monitor</title>

<style>
body {
  margin:0;
  background:#101827;
  color:white;
  font-family:Arial;
  text-align:center;
}
header {
  background:#17263d;
  padding:18px;
}
h2 { margin:5px; color:#4ade80; }
.card {
  background:#1e293b;
  margin:15px;
  padding:18px;
  border-radius:12px;
}
#bpm {
  font-size:48px;
  color:#4ade80;
}
#value {
  font-size:24px;
  color:#38bdf8;
}
canvas {
  width:100%;
  height:240px;
  background:#07111e;
  border-radius:10px;
}
small {color:#94a3b8;}
</style>
</head>

<body>

<header>
<h2>WIRELESS ECG MONITOR</h2>
<small>NodeMCU ESP8266 + AD8232</small>
</header>

<div class="card">
  <small>Estimated Heart Rate</small>
  <div id="bpm">-- BPM</div>
</div>

<div class="card">
  <small>Live ECG Signal</small>
  <canvas id="graph"></canvas>
  <p>ADC Value: <span id="value">0</span></p>
</div>

<div class="card">
  <span id="status">Connecting...</span>
</div>

<script>
const canvas = document.getElementById("graph");
const ctx = canvas.getContext("2d");

let data = [];

function resizeCanvas() {
  canvas.width = canvas.clientWidth;
  canvas.height = 240;
}
resizeCanvas();
window.addEventListener("resize", resizeCanvas);

function drawGraph() {
  const w = canvas.width;
  const h = canvas.height;

  ctx.clearRect(0,0,w,h);

  // Grid
  ctx.strokeStyle = "#243449";
  ctx.lineWidth = 1;

  for(let y=0; y<h; y+=40) {
    ctx.beginPath();
    ctx.moveTo(0,y);
    ctx.lineTo(w,y);
    ctx.stroke();
  }

  if(data.length < 2) return;

  ctx.beginPath();
  ctx.strokeStyle = "#4ade80";
  ctx.lineWidth = 2;

  data.forEach((v,i) => {
    let x = i * w / (data.length-1);
    let y = h - (v/1023)*h;

    if(i===0) ctx.moveTo(x,y);
    else ctx.lineTo(x,y);
  });

  ctx.stroke();
}

async function updateECG() {
  try {
    const response = await fetch("/data");
    const result = await response.json();

    data.push(result.ecg);

    if(data.length > 250) data.shift();

    document.getElementById("value").textContent =
      result.ecg;

    document.getElementById("bpm").textContent =
      result.bpm > 0 ? result.bpm + " BPM" : "-- BPM";

    document.getElementById("status").textContent =
      "Wi-Fi Connected | Live Data";

    drawGraph();

  } catch(e) {
    document.getElementById("status").textContent =
      "Connection Lost";
  }
}

setInterval(updateECG, 40);
</script>

</body>
</html>
)rawliteral";

void handleRoot() {
  server.send_P(200, "text/html", webpage);
}

void handleData() {
  String json = "{";
  json += "\"ecg\":" + String(ecgValue) + ",";
  json += "\"bpm\":" + String(bpm);
  json += "}";

  server.send(200, "application/json", json);
}

void setup() {
  Serial.begin(115200);

  WiFi.mode(WIFI_AP);

  WiFi.softAPConfig(
    IPAddress(192,168,4,1),
    IPAddress(192,168,4,1),
    IPAddress(255,255,255,0)
  );

  WiFi.softAP(ssid,password);

  server.on("/",handleRoot);
  server.on("/data",handleData);

  server.begin();

  Serial.println();
  Serial.println("ECG WiFi Dashboard Started");
  Serial.print("WiFi Name: ");
  Serial.println(ssid);
  Serial.print("IP Address: ");
  Serial.println(WiFi.softAPIP());
}

void loop() {

  server.handleClient();

  unsigned long now = micros();

  if(now - lastSample >= sampleInterval) {

    lastSample += sampleInterval;

    ecgValue = analogRead(ECG_PIN);

    // Baseline tracking
    if(baseline == 0) {
      baseline = ecgValue;
    }

    baseline = baseline * 0.99 +
               ecgValue * 0.01;

    signal = ecgValue - baseline;

    // Experimental R-peak detection
    if(signal > threshold && !peakDetected) {

      unsigned long beatTime = millis();

      if(lastBeat == 0 ||
         beatTime - lastBeat >= 300) {

        previousBeat = lastBeat;
        lastBeat = beatTime;

        if(previousBeat != 0) {

          unsigned long rr =
            lastBeat - previousBeat;

          if(rr >= 300 && rr <= 2000) {
            bpm = 60000 / rr;
          }
        }
      }

      peakDetected = true;
    }

    if(signal < threshold * 0.5) {
      peakDetected = false;
    }

    // Clear stale BPM after 3 seconds
    if(lastBeat != 0 &&
       millis() - lastBeat > 3000) {
      bpm = 0;
    }
  }
}