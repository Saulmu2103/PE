#include <Arduino.h>
#include <Wire.h>
#include <DHT.h>
#include <Adafruit_AHTX0.h>
#include <DFRobot_ENS160.h>
#include <WiFi.h>
#include <WebServer.h>
#include <math.h>

// ====== WIFI: PC HOTSPOT ======
// Connect ESP32 as a station/client to the hotspot created by the PC.
const char* WIFI_SSID = "POCO M4 Pro";
const char* WIFI_PASSWORD = "12345678";

// ====== SENSOR PINS ======
#define DHT_PIN 4
#define DHT_TYPE DHT22
#define SDA_PIN 8
#define SCL_PIN 9
#define ENS160_ADDRESS 0x53

// ====== SENSOR OBJECTS ======
DHT sensorDHT(DHT_PIN, DHT_TYPE);
Adafruit_AHTX0 sensorAHT;
DFRobot_ENS160_I2C sensorENS160(&Wire, ENS160_ADDRESS);
WebServer server(80);

// ====== GLOBAL STATUS FLAGS ======
bool serverStarted = false;
bool ahtDisponible = false;
bool ensDisponible = false;

// ====== SHARED SENSOR DATA ======
struct SensorData {
  float tempDHT = NAN;
  float humDHT = NAN;
  float tempAHT = NAN;
  float humAHT = NAN;
  uint16_t eco2 = 0;
  uint8_t ensStatus = 255;
  bool ahtOK = false;
  bool ensOK = false;
  uint32_t updatedMs = 0;
};
SensorData data;
SemaphoreHandle_t dataMutex = nullptr;


// ====== DASHBOARD PAGE ======
const char INDEX_HTML[] PROGMEM = R"HTML(
<!doctype html><html lang="es"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Monitor ambiental ESP32</title>
<style>
:root{color-scheme:dark}*{box-sizing:border-box}body{margin:0;background:#101827;color:#e8eef8;font-family:system-ui,Arial}
header{padding:22px;text-align:center;background:#192438;position:sticky;top:0;z-index:2}header h1{margin:0;font-size:1.5rem}#connection{color:#86efac;margin-top:7px}
main{max-width:1150px;margin:auto;padding:18px}.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(210px,1fr));gap:12px}
.card,.chart{background:#1c293b;border:1px solid #2d3b50;border-radius:14px;padding:16px}.card h3{font-size:1rem;color:#aebed2;margin:0 0 10px}.value{font-size:2rem;font-weight:700}.unit{color:#aebed2}.chart{margin-top:14px}.chart h3{margin:0 0 10px}canvas{width:100%;height:220px;display:block}
small{color:#9eafc5}footer{text-align:center;padding:22px;color:#8fa2bb}
</style></head><body>
<header><h1>Monitor ambiental</h1><div id="connection">Conectando...</div><small id="updated">Esperando datos</small></header>
<main><h2>Valores actuales</h2><div class="grid">
<div class="card"><h3>AM2302 · Temperatura</h3><div class="value" id="tD">--</div><span class="unit">°C</span></div>
<div class="card"><h3>AM2302 · Humedad</h3><div class="value" id="hD">--</div><span class="unit">%</span></div>
<div class="card"><h3>AHT21 · Temperatura</h3><div class="value" id="tA">--</div><span class="unit">°C</span></div>
<div class="card"><h3>AHT21 · Humedad</h3><div class="value" id="hA">--</div><span class="unit">%</span></div>
<div class="card"><h3>ENS160 · eCO₂</h3><div class="value" id="co">--</div><span class="unit">ppm</span><p id="ensState"></p></div>
</div><h2>Histórico (esta sesión del navegador)</h2>
<div class="chart"><h3>Temperatura AM2302</h3><canvas id="cTD"></canvas></div>
<div class="chart"><h3>Humedad AM2302</h3><canvas id="cHD"></canvas></div>
<div class="chart"><h3>Temperatura AHT21</h3><canvas id="cTA"></canvas></div>
<div class="chart"><h3>Humedad AHT21</h3><canvas id="cHA"></canvas></div>
<div class="chart"><h3>eCO₂ ENS160</h3><canvas id="cCO"></canvas></div></main><footer>ESP32-S3 · Actualización web cada segundo</footer>
<script>
const LIMIT=300; const histories={tD:[],hD:[],tA:[],hA:[],co:[]};
function add(k,v){if(v===null||v===undefined||!Number.isFinite(Number(v)))return;histories[k].push({time:Date.now(),v:Number(v)});if(histories[k].length>LIMIT)histories[k].shift();}
function draw(id,key){const c=document.getElementById(id),ctx=c.getContext('2d'),w=c.clientWidth,h=c.clientHeight,dpr=window.devicePixelRatio||1;c.width=w*dpr;c.height=h*dpr;ctx.scale(dpr,dpr);ctx.clearRect(0,0,w,h);const a=histories[key];if(a.length<2)return;let mn=Math.min(...a.map(p=>p.v)),mx=Math.max(...a.map(p=>p.v));if(mx===mn){mx+=1;mn-=1;}const pad=12,left=48,bottom=24,top=12,gw=w-left-pad,gh=h-top-bottom;mn-=(mx-mn)*.12;mx+=(mx-mn)*.12;
ctx.font='11px system-ui';ctx.fillStyle='#a8b8ce';ctx.strokeStyle='#34445b';for(let i=0;i<5;i++){let y=top+i*gh/4;ctx.beginPath();ctx.moveTo(left,y);ctx.lineTo(w-pad,y);ctx.stroke();ctx.fillText((mx-(mx-mn)*i/4).toFixed(1),4,y+4);}
ctx.strokeStyle='#43c5f5';ctx.lineWidth=2;ctx.beginPath();a.forEach((p,i)=>{let x=left+i/(a.length-1)*gw,y=top+(mx-p.v)/(mx-mn)*gh;i?ctx.lineTo(x,y):ctx.moveTo(x,y)});ctx.stroke();ctx.fillText(new Date(a[0].time).toLocaleTimeString(),left,h-5);ctx.fillText(new Date(a[a.length-1].time).toLocaleTimeString(),Math.max(left,w-90),h-5);}
function redraw(){draw('cTD','tD');draw('cHD','hD');draw('cTA','tA');draw('cHA','hA');draw('cCO','co');}
async function refresh(){try{const r=await fetch('/api/data',{cache:'no-store'});if(!r.ok)throw Error('HTTP');const d=await r.json();document.getElementById('connection').textContent='● ESP32 conectada';document.getElementById('connection').style.color='#86efac';document.getElementById('updated').textContent='Actualizado: '+new Date().toLocaleTimeString();for(const [id,val] of [['tD',d.tempDHT],['hD',d.humDHT],['tA',d.tempAHT],['hA',d.humAHT],['co',d.eco2]])document.getElementById(id).textContent=(val===null?'--':val);
document.getElementById('ensState').textContent=d.ensStatus===0?'ENS160 estabilizado':'ENS160 estabilizando (estado '+d.ensStatus+')';add('tD',d.tempDHT);add('hD',d.humDHT);add('tA',d.tempAHT);add('hA',d.humAHT);if(d.ensStatus===0)add('co',d.eco2);redraw();}catch(e){document.getElementById('connection').textContent='● Sin comunicación con ESP32';document.getElementById('connection').style.color='#fca5a5';}}
refresh();setInterval(refresh,1000);window.addEventListener('resize',redraw);
</script></body></html>
)HTML";

// ====== JSON/API ======
String jsonFloat(float v){ return isnan(v) ? "null" : String(v,2); }
void apiData(){
  SensorData copy;
  if(xSemaphoreTake(dataMutex,pdMS_TO_TICKS(50))==pdTRUE){copy=data;xSemaphoreGive(dataMutex);}else{server.send(503,"application/json","{\"error\":\"busy\"}");return;}
  String json="{";
  json+="\"tempDHT\":"+jsonFloat(copy.tempDHT)+",";
  json+="\"humDHT\":"+jsonFloat(copy.humDHT)+",";
  json+="\"tempAHT\":"+jsonFloat(copy.tempAHT)+",";
  json+="\"humAHT\":"+jsonFloat(copy.humAHT)+",";
  json+="\"eco2\":"+String(copy.eco2)+",";
  json+="\"ensStatus\":"+String(copy.ensStatus);
  json+="}";
  server.sendHeader("Cache-Control","no-store");server.send(200,"application/json",json);
}
void startServer(){if(serverStarted)return;server.on("/",HTTP_GET,[]{server.send_P(200,"text/html",INDEX_HTML);});server.on("/api/data",HTTP_GET,apiData);server.begin();serverStarted=true;Serial.println("HTTP server started");}

// ====== TASK: SENSOR READING (I2C/DHT exclusively here) ======
void SensorTask(void*){
  TickType_t lastWake=xTaskGetTickCount();
  const TickType_t period=pdMS_TO_TICKS(1000);
  uint32_t lastDHT=0;
  for(;;){
    uint32_t now=millis();
    SensorData local;
    if(xSemaphoreTake(dataMutex,pdMS_TO_TICKS(30))==pdTRUE){local=data;xSemaphoreGive(dataMutex);}
    if(now-lastDHT>=2000){lastDHT=now;local.tempDHT=sensorDHT.readTemperature();local.humDHT=sensorDHT.readHumidity();}
    sensors_event_t humEvent,tempEvent;
    if(ahtDisponible){sensorAHT.getEvent(&humEvent,&tempEvent);local.ahtOK=true;local.tempAHT=tempEvent.temperature;local.humAHT=humEvent.relative_humidity;}else{local.ahtOK=false;local.tempAHT=NAN;local.humAHT=NAN;}
    if(local.ensOK){if(!isnan(local.tempAHT)&&!isnan(local.humAHT))sensorENS160.setTempAndHum(local.tempAHT,local.humAHT);local.ensStatus=sensorENS160.getENS160Status();local.eco2=sensorENS160.getECO2();}
    local.updatedMs=now;
    if(xSemaphoreTake(dataMutex,pdMS_TO_TICKS(30))==pdTRUE){data=local;xSemaphoreGive(dataMutex);}
    vTaskDelayUntil(&lastWake,period);
  }
}

// ====== TASK: WEB SERVER ======
void WebTask(void*){for(;;){server.handleClient();vTaskDelay(pdMS_TO_TICKS(2));}}


// ====== TASK: WIFI MONITOR/RECONNECT ======
void WiFiTask(void*){
  for(;;){
    if(WiFi.status()!=WL_CONNECTED){
      Serial.println("Wi-Fi disconnected; retrying hotspot connection...");
      // Do not force-disconnect repeatedly; request reconnection instead.
      WiFi.setAutoReconnect(true);
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
      uint32_t start=millis();
      while(WiFi.status()!=WL_CONNECTED && millis()-start<20000){
        vTaskDelay(pdMS_TO_TICKS(500));
      }
      if(WiFi.status()==WL_CONNECTED){
        Serial.print("Wi-Fi connected/restored. IP: ");
        Serial.println(WiFi.localIP());
        startServer();
      } else {
        Serial.println("Hotspot connection attempt timed out; will retry.");
      }
    }
    vTaskDelay(pdMS_TO_TICKS(10000));
  }
}
// ====== TASK: SERIAL STATUS ======
void SerialTask(void*){
  for(;;){SensorData s;if(xSemaphoreTake(dataMutex,pdMS_TO_TICKS(50))==pdTRUE){s=data;xSemaphoreGive(dataMutex);}Serial.println("\n--- Sensor values ---");Serial.printf("AM2302: %.2f C | %.2f %%\n",s.tempDHT,s.humDHT);Serial.printf("AHT21: %.2f C | %.2f %%\n",s.tempAHT,s.humAHT);Serial.printf("ENS160 eCO2: %u ppm | status: %u\n",s.eco2,s.ensStatus);vTaskDelay(pdMS_TO_TICKS(1000));}
}

// ====== SETUP ======
void setup(){
  Serial.begin(115200);delay(800);Serial.println("\nStarting environmental monitor...");
  dataMutex=xSemaphoreCreateMutex();if(!dataMutex){Serial.println("Mutex creation failed");while(true)delay(1000);}
  sensorDHT.begin();Wire.begin(SDA_PIN,SCL_PIN);
  bool ahtInit=sensorAHT.begin(&Wire);ahtDisponible=ahtInit;data.ahtOK=ahtInit;Serial.println(ahtInit?"AHT21 ready":"AHT21 not detected");
  bool ensInit=(sensorENS160.begin()==NO_ERR);ensDisponible=ensInit;data.ensOK=ensInit;if(ensInit){sensorENS160.setPWRMode(ENS160_STANDARD_MODE);Serial.println("ENS160 ready");}else Serial.println("ENS160 not detected");
  // Wi-Fi configuration for the PC-created hotspot
  WiFi.mode(WIFI_STA);             // ESP32 acts as a client, not as an access point
  WiFi.setSleep(false);           // Keep the radio awake for hotspot compatibility
  WiFi.setAutoReconnect(true);
  WiFi.disconnect(false, false);   // Clear connection state without erasing credentials
  delay(300);
  Serial.print("Connecting to PC hotspot: ");Serial.println(WIFI_SSID);
  WiFi.begin(WIFI_SSID,WIFI_PASSWORD);
  uint32_t start=millis();
  while(WiFi.status()!=WL_CONNECTED && millis()-start<25000){delay(500);Serial.print('.');}
  Serial.println();
  if(WiFi.status()==WL_CONNECTED){
    Serial.println("Wi-Fi connected successfully.");
    Serial.print("IP address: ");Serial.println(WiFi.localIP());
    Serial.print("Signal RSSI: ");Serial.print(WiFi.RSSI());Serial.println(" dBm");
    startServer();
  }else{
    Serial.print("Wi-Fi initial connection failed. Status: ");Serial.println(WiFi.status());
    Serial.println("Reconnect task will retry in the background.");
  }
  xTaskCreatePinnedToCore(SensorTask,"SensorTask",6144,nullptr,3,nullptr,1);
  xTaskCreatePinnedToCore(WebTask,"WebTask",6144,nullptr,2,nullptr,0);
  xTaskCreatePinnedToCore(WiFiTask,"WiFiTask",4096,nullptr,2,nullptr,0);
  xTaskCreatePinnedToCore(SerialTask,"SerialTask",4096,nullptr,1,nullptr,1);
}
void loop(){vTaskDelay(pdMS_TO_TICKS(1000));}
