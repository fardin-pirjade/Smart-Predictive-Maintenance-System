#include <Wire.h>
#include <MPU6050.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>

// --- MPU6050 ---
MPU6050 mpu;

// --- DS18B20 ---
#define ONE_WIRE_BUS 4
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

// --- ACS712 ---
#define ACS_PIN 34
const float sensitivity = 0.185;
const float vref = 3.3;
const int adcMax = 4095;

// --- Buzzer ---
#define BUZZER_PIN 13
int vibrationAlertCount = 0;
const int vibrationAlertThreshold = 3;

// --- Wi-Fi STA Mode ---
const char* ssid = "YOUR_WIFI_SSID";     // 🔹 replace with your Wi-Fi
const char* password = "YOUR_WIFI_PASSWORD"; // 🔹 replace with your Wi-Fi password

// --- Web Server ---
AsyncWebServer server(80);

// Sensor variables
float vibration = 0;
float temperatureC = 0;
float currentVal = 0;
String systemStatus = "Normal";

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);

  // MPU6050
  mpu.initialize();
  Serial.print("MPU6050: "); Serial.println(mpu.testConnection() ? "Connected" : "Failed");

  // DS18B20
  sensors.begin();
  Serial.print("DS18B20 Devices: "); Serial.println(sensors.getDeviceCount());

  // Buzzer
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  // ADC
  analogReadResolution(12);

  // Wi-Fi STA
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("Connected! IP: ");
  Serial.println(WiFi.localIP());

  // Main Dashboard
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    String html = R"rawliteral(
    <!DOCTYPE html>
    <html>
    <head>
      <meta charset="UTF-8">
      <title>Predictive Maintenance Dashboard</title>
      <script src="https://cdn.jsdelivr.net/npm/chart.js"></script>
      <style>
        body { font-family: 'Segoe UI', sans-serif; background: #f4f6f9; margin: 0; padding: 20px; text-align: center; }
        h1 { color: #333; }
        .grid { display: flex; flex-wrap: wrap; justify-content: center; gap: 20px; }
        .card { background: white; border-radius: 12px; padding: 20px; box-shadow: 0 2px 10px rgba(0,0,0,0.1); width: 320px; }
        .value { font-size: 1.8em; font-weight: bold; color: #0078D7; }
        #statusCard { background: #222; color: white; }
      </style>
    </head>
    <body>
      <h1>🧠 Predictive Maintenance Dashboard</h1>
      <div id="statusCard" class="card">
        <h2>System Status</h2>
        <div class="value" id="status">Loading...</div>
      </div>
      <div class="grid">
        <div class="card">
          <h2>Vibration (g)</h2>
          <canvas id="vibChart"></canvas>
          <div class="value" id="vibVal">0.00</div>
        </div>
        <div class="card">
          <h2>Temperature (°C)</h2>
          <canvas id="tempChart"></canvas>
          <div class="value" id="tempVal">0.00</div>
        </div>
        <div class="card">
          <h2>Current (A)</h2>
          <canvas id="currChart"></canvas>
          <div class="value" id="currVal">0.00</div>
        </div>
      </div>

      <script>
        const vibCtx = document.getElementById('vibChart').getContext('2d');
        const tempCtx = document.getElementById('tempChart').getContext('2d');
        const currCtx = document.getElementById('currChart').getContext('2d');

        function makeChart(ctx, label, color) {
          return new Chart(ctx, {
            type: 'line',
            data: { labels: [], datasets: [{ label: label, borderColor: color, data: [], fill: false }] },
            options: { animation: false, scales: { x: { display: false }, y: { beginAtZero: true } } }
          });
        }

        const vibChart = makeChart(vibCtx, 'Vibration', 'orange');
        const tempChart = makeChart(tempCtx, 'Temperature', 'red');
        const currChart = makeChart(currCtx, 'Current', 'blue');

        function updateChart(chart, value) {
          const data = chart.data.datasets[0].data;
          const labels = chart.data.labels;
          const now = new Date().toLocaleTimeString();
          data.push(value);
          labels.push(now);
          if (data.length > 20) { data.shift(); labels.shift(); }
          chart.update();
        }

        async function fetchData() {
          try {
            const res = await fetch('/data');
            const json = await res.json();
            document.getElementById('vibVal').innerText = json.vibration.toFixed(2);
            document.getElementById('tempVal').innerText = json.temperature.toFixed(2);
            document.getElementById('currVal').innerText = json.current.toFixed(2);
            document.getElementById('status').innerText = json.status;

            updateChart(vibChart, json.vibration);
            updateChart(tempChart, json.temperature);
            updateChart(currChart, json.current);

            let statusColor = '#0078D7';
            if (json.status === 'Normal') statusColor = '#28a745';
            else if (json.status === 'Warning') statusColor = '#ffc107';
            else if (json.status === 'Failed') statusColor = '#dc3545';
            document.getElementById('statusCard').style.background = statusColor;
          } catch (e) { console.error(e); }
        }
        setInterval(fetchData, 1000);
        fetchData();
      </script>
    </body>
    </html>
    )rawliteral";
    request->send(200, "text/html", html);
  });

  // JSON Data Route
  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *request){
    // sanitize
    float v = isnan(vibration) ? 0.0 : vibration;
    float t = isnan(temperatureC) ? 0.0 : temperatureC;
    float c = isnan(currentVal) ? 0.0 : currentVal;

    // Status logic
    String status = "Normal";
    if ((v >= 0.9 && v < 1.0) || (v > 2.2 && v <= 2.5)) status = "Warning";
    else if (v < 0.9 || v > 2.5) status = "Failed";

    String json = String("{\"vibration\":") + String(v,2) +
                  ",\"temperature\":" + String(t,2) +
                  ",\"current\":" + String(c,2) +
                  ",\"status\":\"" + status + "\"}";
    request->send(200, "application/json", json);
  });

  // Handle favicon.ico
  server.on("/favicon.ico", HTTP_GET, [](AsyncWebServerRequest *request){ request->send(204); });

  server.begin();
}

void loop() {
  // --- MPU6050 ---
  int16_t ax, ay, az;
  mpu.getAcceleration(&ax, &ay, &az);
  vibration = sqrt(pow(ax / 16384.0, 2) + pow(ay / 16384.0, 2) + pow(az / 16384.0, 2));

  // --- DS18B20 ---
  sensors.requestTemperatures();
  temperatureC = sensors.getTempCByIndex(0);

  // --- ACS712 ---
  float adcValue = analogRead(ACS_PIN);
  float voltage = (adcValue / adcMax) * vref;
  currentVal = (voltage - vref / 2) / sensitivity;
  if (fabs(currentVal) < 0.05) currentVal = 0.0;

  // --- Buzzer ---
  if (vibration < 1.0 || vibration > 2.0) vibrationAlertCount++;
  else vibrationAlertCount = 0;
  digitalWrite(BUZZER_PIN, vibrationAlertCount >= vibrationAlertThreshold ? HIGH : LOW);

  delay(500);
}
