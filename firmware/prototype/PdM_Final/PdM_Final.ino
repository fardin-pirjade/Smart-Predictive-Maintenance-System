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

// --- LEDs and Buzzer ---
#define GREEN_LED 25
#define YELLOW_LED 18
#define RED_LED 5
#define BUZZER_PIN 5 // same pin as red LED

int vibrationAlertCount = 0;
const int vibrationAlertThreshold = 3;

// --- Wi-Fi ---
const char* ssid = "YOUR_WIFI_SSID";     
const char* password = "YOUR_WIFI_PASSWORD";   

AsyncWebServer server(80);

// Sensor variables
float vibration = 0;
float temperatureC = 0;
float currentVal = 0;

// Status counters
int normalCount = 0, warningCount = 0, failedCount = 0;

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);

  mpu.initialize();
  Serial.print("MPU6050: "); Serial.println(mpu.testConnection() ? "Connected" : "Failed");

  sensors.begin();

  // --- Pin setup ---
  pinMode(GREEN_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(GREEN_LED, LOW);
  digitalWrite(YELLOW_LED, LOW);
  digitalWrite(RED_LED, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  analogReadResolution(12);

  // --- Wi-Fi Setup ---
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println();
  Serial.print("Connected! IP: "); Serial.println(WiFi.localIP());

  // --- Dashboard Page ---
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    String html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="UTF-8">
  <title>Predictive Maintenance System</title>
  <script src="https://cdn.jsdelivr.net/npm/chart.js"></script>
  <style>
    body { font-family: 'Segoe UI', sans-serif; margin:0; background:#0e141b; color:#f2f2f2;}
    header { background:#1f2a38; color:#00bcd4; padding:15px 25px; display:flex; justify-content:space-between; align-items:center; box-shadow:0 2px 8px rgba(0,0,0,0.4);}
    h1 { margin:0; font-size:1.5em; letter-spacing:1px; }
    #datetime { font-size:0.9em; color:#ccc; }
    main { padding:20px; display:flex; flex-direction:column; align-items:center; }
    .status-section { display:flex; gap:20px; flex-wrap:wrap; justify-content:center; margin-bottom:20px;}
    .status-card { background:#1f2a38; border-radius:10px; padding:15px 25px; width:160px; text-align:center; box-shadow:0 2px 6px rgba(0,0,0,0.3);}
    .status-card h2 { margin:5px 0; font-size:1em; color:#ccc;}
    .status-value { font-size:1.8em; font-weight:bold; }
    .grid { display:flex; flex-wrap:wrap; justify-content:center; gap:20px; }
    .card { background:#1f2a38; border-radius:10px; padding:20px; width:320px; box-shadow:0 2px 10px rgba(0,0,0,0.4);}
    canvas { width:100%; height:200px; }
    .value { font-size:1.5em; margin-top:10px; color:#00bcd4;}
    #sysStatus { font-size:1.6em; font-weight:bold; }
    footer { background:#1f2a38; text-align:center; padding:10px; margin-top:30px; font-size:0.85em; color:#999; line-height:1.4em;}
    .normal { color:#28a745; }
    .warning { color:#ffc107; }
    .failed { color:#dc3545; }
  </style>
</head>
<body>
  <header>
    <h1>Predictive Maintenance System</h1>
    <div id="datetime">--:--:--</div>
  </header>
  <main>
    <section class="status-section">
      <div class="status-card"><h2>System Status</h2><div id="sysStatus" class="normal">Loading...</div></div>
      <div class="status-card"><h2>Normal Count</h2><div class="status-value normal" id="normCnt">0</div></div>
      <div class="status-card"><h2>Warning Count</h2><div class="status-value warning" id="warnCnt">0</div></div>
      <div class="status-card"><h2>Failed Count</h2><div class="status-value failed" id="failCnt">0</div></div>
    </section>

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
  </main>
  <footer>
    Group No 21 TE ET2<br>
    Members: Fardin Pirjade, Utkarsh Sakpal, Krish Namboodri, Aryan Pandey<br>
    Project Guide: Shikha Malik
  </footer>

  <script>
    function updateTime(){
      const now = new Date();
      document.getElementById('datetime').innerText = now.toLocaleString();
    }
    setInterval(updateTime, 1000); updateTime();

    function makeChart(ctx,label,color){
      return new Chart(ctx,{type:'line',data:{labels:[],datasets:[{label:label,borderColor:color,data:[],fill:false}]},
        options:{animation:false,scales:{x:{display:false},y:{beginAtZero:true}},plugins:{legend:{display:false}}}});
    }
    const vibChart=makeChart(document.getElementById('vibChart').getContext('2d'),'Vibration','orange');
    const tempChart=makeChart(document.getElementById('tempChart').getContext('2d'),'Temperature','#ff4444');
    const currChart=makeChart(document.getElementById('currChart').getContext('2d'),'Current','#00bcd4');

    function updateChart(chart,val){
      const data=chart.data.datasets[0].data, labels=chart.data.labels;
      const t=new Date().toLocaleTimeString();
      data.push(val); labels.push(t);
      if(data.length>20){data.shift(); labels.shift();}
      chart.update();
    }

    async function fetchData(){
      try{
        const res=await fetch('/data');
        const j=await res.json();
        document.getElementById('vibVal').innerText=j.vibration.toFixed(2);
        document.getElementById('tempVal').innerText=j.temperature.toFixed(2);
        document.getElementById('currVal').innerText=j.current.toFixed(2);
        updateChart(vibChart,j.vibration);
        updateChart(tempChart,j.temperature);
        updateChart(currChart,j.current);

        const st=j.status;
        const sEl=document.getElementById('sysStatus');
        sEl.innerText=st;
        sEl.className=st.toLowerCase();
        document.getElementById('normCnt').innerText=j.norm;
        document.getElementById('warnCnt').innerText=j.warn;
        document.getElementById('failCnt').innerText=j.fail;
      }catch(e){console.error(e);}
    }
    setInterval(fetchData,1000); fetchData();
  </script>
</body>
</html>
)rawliteral";
    request->send(200, "text/html", html);
  });

  // --- JSON Route ---
  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *request){
    float v = isnan(vibration)?0:vibration;
    float t = isnan(temperatureC)?0:temperatureC;
    float c = isnan(currentVal)?0:currentVal;

    String st = "Normal";

    if ((v >= 0.6 && v < 1.0) || (v > 2.2 && v <= 2.5)) {
      st = "Warning"; 
      warningCount++;
      digitalWrite(GREEN_LED, LOW);
      digitalWrite(YELLOW_LED, HIGH);
      digitalWrite(RED_LED, LOW);
      digitalWrite(BUZZER_PIN, LOW);
    } 
    else if (v < 0.6 || v > 2.5) {
      st = "Failed"; 
      failedCount++;
      digitalWrite(GREEN_LED, LOW);
      digitalWrite(YELLOW_LED, LOW);
      digitalWrite(RED_LED, HIGH);
      digitalWrite(BUZZER_PIN, HIGH);
    } 
    else {
      st = "Normal"; 
      normalCount++;
      digitalWrite(GREEN_LED, HIGH);
      digitalWrite(YELLOW_LED, LOW);
      digitalWrite(RED_LED, LOW);
      digitalWrite(BUZZER_PIN, LOW);
    }

    String json = "{\"vibration\":"+String(v,2)+",\"temperature\":"+String(t,2)+",\"current\":"+String(c,2)+
                  ",\"status\":\""+st+"\",\"norm\":"+String(normalCount)+",\"warn\":"+String(warningCount)+
                  ",\"fail\":"+String(failedCount)+"}";
    request->send(200,"application/json",json);
  });

  server.on("/favicon.ico", HTTP_GET, [](AsyncWebServerRequest *r){r->send(204);});
  server.begin();
}

void loop() {
  int16_t ax, ay, az;
  mpu.getAcceleration(&ax, &ay, &az);
  vibration = sqrt(pow(ax / 16384.0, 2) + pow(ay / 16384.0, 2) + pow(az / 16384.0, 2));

  sensors.requestTemperatures();
  temperatureC = sensors.getTempCByIndex(0);

  float adcValue = analogRead(ACS_PIN);
  float voltage = (adcValue / adcMax) * vref;
  currentVal = (voltage - vref / 2) / sensitivity;
  if (fabs(currentVal) < 0.05) currentVal = 0;

  delay(500);
}
