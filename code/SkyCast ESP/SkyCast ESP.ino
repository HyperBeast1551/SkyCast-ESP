#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <DHT.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ====== Your WiFi credentials ======
const char* ssid = "YourWiFi_SSID";
const char* password = "YourWiFi_password";

// ====== OpenWeatherMap ======
String city = "Your_city"; // replace with your city
String countryCode = "Your_country"; // replace with your country code eg. IN - (India), US - (United States of America)
String apiKey = "YourAPI_key"; // replace with your OpenWeatherMap API key

String lastWeatherJSON;  // store raw JSON response

ESP8266WebServer server(80);

// ====== DHT11 Sensor ======
#define DHTPIN D4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);
float localTemp = 0;
float localHum = 0;

// ====== LCD Setup (I2C at 0x27, 16x2) ======
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ====== HTML Page ======
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width,initial-scale=1">
  <title>SkyCast Weather Station</title>
  <style>
    :root {
      --bg: #0d1117;
      --card: #161b22;
      --text: #e6edf3;
      --muted: #9ba1a6;
      --accent: #3b82f6;
    }
    body.light {
      --bg: #f9fafb;
      --card: #ffffff;
      --text: #111827;
      --muted: #6b7280;
      --accent: #2563eb;
    }
    body {
      margin:0;
      font-family: 'Segoe UI', Roboto, sans-serif;
      background: var(--bg);
      color: var(--text);
      transition: background 0.4s, color 0.4s;
    }
    header { text-align:center; padding:20px; }
    header h1 { margin:0; font-size:1.8rem; font-weight:600; }
    header p { margin:5px 0 0; font-size:0.9rem; color:var(--muted); }
    .container {
      max-width:1200px;
      margin:auto;
      padding:20px;
      display:grid;
      grid-template-columns: repeat(auto-fit, minmax(300px, 1fr));
      gap:20px;
    }
    .card {
      background: var(--card);
      border-radius:20px;
      padding:25px;
      box-shadow:0 8px 20px rgba(0,0,0,0.3);
      transition:background 0.4s, box-shadow 0.4s;
      animation: fadeIn 0.6s ease;
    }
    .weather-main { display:flex; align-items:center; justify-content:center; flex-direction:column; }
    .weather-icon { font-size:4rem; margin-bottom:10px; }
    .big {font-size:2.5rem;font-weight:bold;}
    h2 {margin:0 0 10px;}
    .details div { margin:6px 0; font-size:0.95rem; }
    button {
      background: var(--accent);
      color:white;
      border:none;
      border-radius:12px;
      padding:8px 14px;
      cursor:pointer;
      font-size:0.9rem;
      transition: background 0.3s;
    }
    button:hover { background:#1e40af; }
    pre { white-space:pre-wrap; font-family:monospace; font-size:0.9rem; }
    .toggle {
      position:fixed; top:20px; right:20px;
      background:var(--card); border:2px solid var(--accent);
      border-radius:30px; padding:6px 12px; cursor:pointer; font-size:1rem;
    }
    @keyframes fadeIn { from {opacity:0; transform:translateY(10px);} to {opacity:1; transform:translateY(0);} }
  </style>
</head>
<body>
  <header>
    <h1>SkyCast Weather Station</h1>
    <p id="lastUpdate">Last updated: --</p>
  </header>
  <button class="toggle" onclick="toggleMode()">🌙 / ☀️</button>

  <div class="container">
    <!-- Main Weather Card -->
    <div class="card weather-main">
      <div class="weather-icon" id="icon">⛅</div>
      <div class="big" id="temp">-- °C</div>
      <div id="desc">--</div>
      <div class="details">
        <div>Feels Like: <span id="feels">--</span> °C</div>
        <div>Humidity: <span id="hum">--</span>%</div>
        <div>Wind: <span id="wind">--</span> m/s</div>
        <div>Clouds: <span id="clouds">--</span>%</div>
        <div>Sunrise: <span id="sunrise">--</span></div>
        <div>Sunset: <span id="sunset">--</span></div>
      </div>
    </div>

    <!-- Local DHT Sensor Card -->
    <div class="card">
      <h2>Local Sensor Data (DHT11)</h2>
      <div>Temperature: <span id="localTemp">--</span> °C</div>
      <div>Humidity: <span id="localHum">--</span>%</div>
    </div>

    <!-- Text Details -->
    <div class="card">
      <h2>Weather Details</h2>
      <pre id="rawText">Loading...</pre>
    </div>
  </div>

  <script>
    async function refresh(){
      let r = await fetch('/weather');
      let j = await r.json();
      let s = await fetch('/local');
      let local = await s.json();

      document.getElementById('temp').textContent = j.main.temp.toFixed(1) + ' °C';
      document.getElementById('desc').textContent = capitalize(j.weather[0].description);
      document.getElementById('feels').textContent = j.main.feels_like.toFixed(1);
      document.getElementById('hum').textContent = j.main.humidity;
      document.getElementById('wind').textContent = j.wind.speed;
      document.getElementById('clouds').textContent = j.clouds.all;
      document.getElementById('sunrise').textContent = new Date(j.sys.sunrise*1000).toLocaleTimeString();
      document.getElementById('sunset').textContent = new Date(j.sys.sunset*1000).toLocaleTimeString();
      document.getElementById('lastUpdate').textContent = "Last updated: " + new Date().toLocaleTimeString();

      // DHT local data
      document.getElementById('localTemp').textContent = local.temp.toFixed(1);
      document.getElementById('localHum').textContent = local.hum.toFixed(1);

      let cond = j.weather[0].main.toLowerCase();
      let icon = "⛅";
      if(cond.includes("cloud")) icon = "☁️";
      else if(cond.includes("rain")) icon = "🌧️";
      else if(cond.includes("clear")) icon = "☀️";
      else if(cond.includes("snow")) icon = "❄️";
      else if(cond.includes("thunder")) icon = "⛈️";
      document.getElementById('icon').textContent = icon;

      let textBlock = `
Temperature: ${j.main.temp.toFixed(1)} °C
Feels Like: ${j.main.feels_like.toFixed(1)} °C
Humidity: ${j.main.humidity} %
Wind: ${j.wind.speed} m/s
Clouds: ${j.clouds.all} %
Condition: ${j.weather[0].description}
Sunrise: ${new Date(j.sys.sunrise*1000).toLocaleTimeString()}
Sunset: ${new Date(j.sys.sunset*1000).toLocaleTimeString()}
Local Temp: ${local.temp.toFixed(1)} °C
Local Humidity: ${local.hum.toFixed(1)} %
      `;
      document.getElementById('rawText').textContent = textBlock.trim();
    }

    function capitalize(str){ return str.charAt(0).toUpperCase() + str.slice(1); }
    function toggleMode(){
      document.body.classList.toggle('light');
      localStorage.setItem('theme', document.body.classList.contains('light') ? 'light' : 'dark');
    }
    if(localStorage.getItem('theme')==='light'){ document.body.classList.add('light'); }

    refresh();
    setInterval(refresh, 60000);
  </script>
</body>
</html>
)rawliteral";

// ====== Fetch Weather ======
void fetchWeather(){
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  String url="https://api.openweathermap.org/data/2.5/weather?q="+city+","+countryCode+"&appid="+apiKey+"&units=metric";
  if(http.begin(client,url)){
    int code=http.GET();
    if(code==200){ lastWeatherJSON=http.getString(); }
    http.end();
  }
}

// ====== Handle /weather ======
void handleWeather(){
  if(lastWeatherJSON.length()>0){
    server.send(200,"application/json",lastWeatherJSON);
  }else{
    server.send(500,"text/plain","No data");
  }
}

// ====== Handle /local (DHT11) ======
void handleLocal(){
  StaticJsonDocument<200> doc;
  doc["temp"] = localTemp;
  doc["hum"] = localHum;
  String json;
  serializeJson(doc,json);
  server.send(200,"application/json",json);
}

void setup(){
  Serial.begin(115200);
  WiFi.begin(ssid,password);
  while(WiFi.status()!=WL_CONNECTED){ delay(500); Serial.print("."); }
  Serial.println("\nConnected: "+WiFi.localIP().toString());

  dht.begin();

  // LCD Init
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0,0);
  lcd.print("SkyCast Weather");
  lcd.setCursor(0,1);
  lcd.print("Connecting WiFi");

  server.on("/",HTTP_GET,[]{server.send_P(200,"text/html",INDEX_HTML);});
  server.on("/weather",HTTP_GET,handleWeather);
  server.on("/local",HTTP_GET,handleLocal);

  server.begin();
  fetchWeather();
}

void loop(){
  server.handleClient();
  static unsigned long last=0;
  if(millis()-last>300000){ fetchWeather(); last=millis(); }

  static unsigned long lastDht=0;
  if(millis()-lastDht>5000){
    localTemp = dht.readTemperature();
    localHum = dht.readHumidity();
    lastDht=millis();

    // === Update LCD ===
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("T:");
    lcd.print(localTemp,1);
    lcd.print((char)223); // degree symbol
    lcd.print("C H:");
    lcd.print(localHum,0);
    lcd.print("%");

    lcd.setCursor(0,1);
    lcd.print("WiFi OK Web OK");
  }
}
