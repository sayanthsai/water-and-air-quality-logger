/*
  =========================================================================
   AquaSense Buoy — Smart Environment & Water Quality Monitoring Station
  =========================================================================
  Board:      ESP32-C3 Super Mini
  Sensors:    DS18B20  -> water temperature
              DHT11    -> air temperature + humidity
              TDS probe-> water quality (dissolved solids)
              MQ135    -> air quality (CO2-equivalent)

  What this sketch does:
    - Starts a Wi-Fi Access Point (no internet/router needed) with a
      captive portal, so a phone auto-prompts "Join network" -> dashboard.
    - Serves a self-contained, mobile-friendly dashboard (no external
      CDN/fonts/images — everything works fully offline in AP mode).
    - Reads all sensors every READ_INTERVAL_MS for the live dashboard.
    - Periodically saves a snapshot into flash-emulated EEPROM
      (circular buffer) every LOG_INTERVAL_MS, so history survives
      reboots and power loss — this is your "periodic data" log.
    - Exposes a small JSON API + CSV export the dashboard's JS uses.
    - Computes an overall Water Health and Environment Health rating.

  Libraries needed (Arduino Library Manager):
    - OneWire
    - DallasTemperature
    - DHT sensor library (by Adafruit)
  WiFi / WebServer / DNSServer / EEPROM ship with the ESP32 Arduino core.

  Setup:
    1. Install the libraries above + the ESP32 board package.
    2. Board: "ESP32C3 Dev Module" (or your Super Mini variant).
    3. Upload, then connect a phone/laptop to Wi-Fi "AquaSense-Buoy"
       (password below). A "sign in to network" prompt should pop up;
       otherwise open http://192.168.4.1 manually.
  =========================================================================
*/

#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <EEPROM.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <DHT.h>
#include <math.h>

// ============================== USER CONFIG ===============================
const char* AP_SSID     = "AquaSense-Buoy";
const char* AP_PASSWORD = "CHANGE_ME_1234";      // 8+ chars. Use "" for an open network.

#define DS18B20_PIN 4
#define DHT_PIN     5
#define TDS_PIN     1     // Note: GPIO0/1 on ESP32-C3 are ADC1 channels.
#define MQ135_PIN   0     // GPIO0 is also a boot-strapping pin — keep the
                           // MQ135 from pulling it low while the board boots.
#define DHTTYPE     DHT11

// Live dashboard refresh source (how often sensors are actually read)
const unsigned long READ_INTERVAL_MS = 2000UL;          // 2 seconds
// Permanent history log written to EEPROM (flash wear friendly default)
const unsigned long LOG_INTERVAL_MS  = 60UL * 1000UL;    // 1 minute

// ---- MQ135 calibration -----------------------------------------------
// MQ135 needs a 24-48h burn-in when first powered, then a calibration in
// clean outdoor air: read the sensor's Rs there, and set
//   MQ135_RZERO = Rs_in_clean_air / 3.6
// The default below is a generic starting point — expect it to read as
// a rough CO2-equivalent trend rather than a lab-accurate ppm value.
float MQ135_RZERO    = 76.63;
const float MQ_RLOAD = 10.0;              // kOhm, typical module load resistor
const float MQ_PARA  = 116.6020682;
const float MQ_PARB  = 2.769034857;
// ===========================================================================

OneWire oneWire(DS18B20_PIN);
DallasTemperature ds18b20(&oneWire);
DHT dht(DHT_PIN, DHTTYPE);

WebServer server(80);
DNSServer dnsServer;
const byte DNS_PORT = 53;
IPAddress apIP(192, 168, 4, 1);

// ------------------------- EEPROM circular log ----------------------------
#define EEPROM_SIZE   4096
#define LOG_CAPACITY  150     // ~2.5 hours of history at a 1-minute interval

struct LogEntry {
  uint32_t timestamp;   // seconds since boot
  float waterTemp;      // NAN if DS18B20 not connected
  float airTemp;        // NAN if DHT11 read failed
  float humidity;       // NAN if DHT11 read failed
  float tdsPpm;
  float co2ppm;
};

struct LogHeader {
  uint16_t writeIndex;
  uint16_t count;
};

LogEntry historyCache[LOG_CAPACITY];
uint16_t historyWriteIndex = 0;
uint16_t historyCount = 0;

// -------------------------- Live sensor snapshot ---------------------------
float  g_waterTemp = NAN;  bool  g_waterOk  = false;
float  g_airTemp   = NAN;  float g_humidity = NAN;  bool g_dhtOk = false;
int    g_tdsRaw    = 0;    float g_tdsVoltage = 0;  float g_tdsPpm = 0;
int    g_mqRaw     = 0;    float g_mqVoltage  = 0;  float g_co2ppm = 0;
String g_waterStatus = "Unknown";
String g_envStatus   = "Unknown";

unsigned long lastReadMs = 0;
unsigned long lastLogMs  = 0;

// ============================ Forward declarations =========================
void readSensors();
void logReading();
void loadHistoryFromEEPROM();
void appendEntryToEEPROM(const LogEntry &e);
float voltageToTdsPpm(float voltage, float temperatureC);
float voltageToCO2ppm(float voltage);
String waterStatusFor(float tdsPpm);
String envStatusFor(float airTemp, float humidity, float co2, bool dhtOk);
String jnum(float v, int decimals);
String jnumOrNull(float v, int decimals);
String buildDataJson();
String buildHistoryJson();
String buildCsv();
void handleRoot();
void handleData();
void handleHistory();
void handleExport();
void handleReset();
void handleNotFound();

// ============================================================================
//  HTML / CSS / JS — fully self-contained, no external network calls
// ============================================================================
#include "webpage.h"

// ============================================================================
//  Sensor reading & scoring
// ============================================================================
float voltageToTdsPpm(float voltage, float temperatureC){
  // DFRobot-style temperature-compensated TDS conversion
  float compensationCoefficient = 1.0f + 0.02f * (temperatureC - 25.0f);
  float compensationVoltage = voltage / compensationCoefficient;
  float tds = (133.42f*pow(compensationVoltage,3) - 255.86f*pow(compensationVoltage,2)
               + 857.39f*compensationVoltage) * 0.5f;
  if(tds < 0) tds = 0;
  return tds;
}

float voltageToCO2ppm(float voltage){
  if(voltage <= 0.02f) return 0;
  float rs = ((3.3f * MQ_RLOAD) / voltage) - MQ_RLOAD;
  if(rs <= 0) rs = 0.01f;
  float ratio = rs / MQ135_RZERO;
  float ppm = MQ_PARA * pow(ratio, -MQ_PARB);
  if(isnan(ppm) || isinf(ppm) || ppm < 0) ppm = 0;
  return ppm;
}

// General reference thresholds — tune to your use case (e.g. pond/aquaculture
// water naturally reads higher TDS than drinking-water guidelines assume).
String waterStatusFor(float tdsPpm){
  if(tdsPpm <= 300) return "Excellent";
  if(tdsPpm <= 600) return "Good";
  if(tdsPpm <= 900) return "Fair";
  if(tdsPpm <= 1200) return "Poor";
  return "Unsafe";
}

int humidityScore(float h){
  if(h>=30 && h<=60) return 4;
  if(h>=20 && h<=70) return 3;
  if(h>=10 && h<=80) return 2;
  return 1;
}
int tempComfortScore(float t){
  if(t>=18 && t<=28) return 4;
  if(t>=12 && t<=32) return 3;
  if(t>=5  && t<=38) return 2;
  return 1;
}
int airQualityScore(float ppm){
  if(ppm<600) return 4;
  if(ppm<1000) return 3;
  if(ppm<1500) return 2;
  if(ppm<2500) return 1;
  return 0;
}
String scoreToLabel(float avgScore){
  if(avgScore>=3.5) return "Excellent";
  if(avgScore>=2.5) return "Good";
  if(avgScore>=1.5) return "Fair";
  if(avgScore>=0.5) return "Poor";
  return "Hazardous";
}
String envStatusFor(float airTemp, float humidity, float co2, bool dhtOk){
  int aq = airQualityScore(co2);
  if(!dhtOk) return scoreToLabel((float)aq);
  int hs = humidityScore(humidity);
  int ts = tempComfortScore(airTemp);
  return scoreToLabel((aq + hs + ts) / 3.0f);
}

void readSensors(){
  ds18b20.requestTemperatures();
  float dsTemp = ds18b20.getTempCByIndex(0);
  g_waterOk = (dsTemp != DEVICE_DISCONNECTED_C) && !isnan(dsTemp);
  g_waterTemp = g_waterOk ? dsTemp : NAN;

  float dhtTemp = dht.readTemperature();
  float hum = dht.readHumidity();
  g_dhtOk = !(isnan(dhtTemp) || isnan(hum));
  g_airTemp = g_dhtOk ? dhtTemp : NAN;
  g_humidity = g_dhtOk ? hum : NAN;

  g_tdsRaw = analogRead(TDS_PIN);
  g_tdsVoltage = (g_tdsRaw * 3.3f) / 4095.0f;
  float tempForCompensation = g_waterOk ? g_waterTemp : 25.0f;
  g_tdsPpm = voltageToTdsPpm(g_tdsVoltage, tempForCompensation);

  g_mqRaw = analogRead(MQ135_PIN);
  g_mqVoltage = (g_mqRaw * 3.3f) / 4095.0f;
  g_co2ppm = voltageToCO2ppm(g_mqVoltage);

  g_waterStatus = waterStatusFor(g_tdsPpm);
  g_envStatus = envStatusFor(g_airTemp, g_humidity, g_co2ppm, g_dhtOk);

  Serial.printf("Water:%.2fC(%s) Air:%.1fC RH:%.1f%% TDS:%.0fppm CO2eq:%.0fppm | WaterHealth:%s EnvHealth:%s\n",
    g_waterTemp, g_waterOk ? "OK":"ERR", g_airTemp, g_humidity, g_tdsPpm, g_co2ppm,
    g_waterStatus.c_str(), g_envStatus.c_str());
}

// ============================================================================
//  EEPROM circular history log
// ============================================================================
void loadHistoryFromEEPROM(){
  LogHeader hdr;
  EEPROM.get(0, hdr);
  if(hdr.count > LOG_CAPACITY || hdr.writeIndex >= LOG_CAPACITY){
    // Fresh / corrupt EEPROM (e.g. first-ever boot) — reset it cleanly.
    hdr.count = 0;
    hdr.writeIndex = 0;
    EEPROM.put(0, hdr);
    EEPROM.commit();
  }
  historyCount = hdr.count;
  historyWriteIndex = hdr.writeIndex;
  for(uint16_t i=0;i<historyCount;i++){
    int addr = sizeof(LogHeader) + i*sizeof(LogEntry);
    EEPROM.get(addr, historyCache[i]);
  }
}

void appendEntryToEEPROM(const LogEntry &e){
  historyCache[historyWriteIndex] = e;
  int addr = sizeof(LogHeader) + historyWriteIndex*sizeof(LogEntry);
  EEPROM.put(addr, e);

  historyWriteIndex = (historyWriteIndex + 1) % LOG_CAPACITY;
  if(historyCount < LOG_CAPACITY) historyCount++;

  LogHeader hdr;
  hdr.writeIndex = historyWriteIndex;
  hdr.count = historyCount;
  EEPROM.put(0, hdr);
  EEPROM.commit();
}

void logReading(){
  LogEntry e;
  e.timestamp = millis()/1000;
  e.waterTemp = g_waterOk ? g_waterTemp : NAN;
  e.airTemp = g_dhtOk ? g_airTemp : NAN;
  e.humidity = g_dhtOk ? g_humidity : NAN;
  e.tdsPpm = g_tdsPpm;
  e.co2ppm = g_co2ppm;
  appendEntryToEEPROM(e);
}

// ============================================================================
//  JSON / CSV builders
// ============================================================================
String jnum(float v, int decimals){
  if(isnan(v) || isinf(v)) return "0";
  return String(v, decimals);
}
String jnumOrNull(float v, int decimals){
  if(isnan(v) || isinf(v)) return "null";
  return String(v, decimals);
}

String buildDataJson(){
  String j = "{";
  j += "\"waterTemp\":" + jnum(g_waterTemp,2) + ",";
  j += "\"waterTempOk\":" + String(g_waterOk ? "true":"false") + ",";
  j += "\"airTemp\":" + jnum(g_airTemp,2) + ",";
  j += "\"humidity\":" + jnum(g_humidity,2) + ",";
  j += "\"dhtOk\":" + String(g_dhtOk ? "true":"false") + ",";
  j += "\"tdsRaw\":" + String(g_tdsRaw) + ",";
  j += "\"tdsVoltage\":" + String(g_tdsVoltage,3) + ",";
  j += "\"tdsPpm\":" + String(g_tdsPpm,1) + ",";
  j += "\"mqRaw\":" + String(g_mqRaw) + ",";
  j += "\"mqVoltage\":" + String(g_mqVoltage,3) + ",";
  j += "\"co2ppm\":" + String(g_co2ppm,1) + ",";
  j += "\"waterStatus\":\"" + g_waterStatus + "\",";
  j += "\"envStatus\":\"" + g_envStatus + "\",";
  j += "\"uptime\":" + String(millis()/1000) + ",";
  j += "\"logCount\":" + String(historyCount) + ",";
  j += "\"clients\":" + String(WiFi.softAPgetStationNum()) + ",";
  j += "\"apSsid\":\"" + String(AP_SSID) + "\"";
  j += "}";
  return j;
}

String buildHistoryJson(){
  String j = "[";
  uint16_t startIdx = (historyCount < LOG_CAPACITY) ? 0 : historyWriteIndex;
  for(uint16_t i=0;i<historyCount;i++){
    uint16_t idx = (startIdx + i) % LOG_CAPACITY;
    LogEntry &e = historyCache[idx];
    if(i>0) j += ",";
    j += "{";
    j += "\"t\":" + String(e.timestamp) + ",";
    j += "\"waterTemp\":" + jnumOrNull(e.waterTemp,2) + ",";
    j += "\"airTemp\":" + jnumOrNull(e.airTemp,2) + ",";
    j += "\"humidity\":" + jnumOrNull(e.humidity,2) + ",";
    j += "\"tdsPpm\":" + jnumOrNull(e.tdsPpm,1) + ",";
    j += "\"co2ppm\":" + jnumOrNull(e.co2ppm,1);
    j += "}";
  }
  j += "]";
  return j;
}

String buildCsv(){
  String csv = "timestamp_s,water_temp_c,air_temp_c,humidity_pct,tds_ppm,co2eq_ppm\n";
  uint16_t startIdx = (historyCount < LOG_CAPACITY) ? 0 : historyWriteIndex;
  for(uint16_t i=0;i<historyCount;i++){
    uint16_t idx = (startIdx + i) % LOG_CAPACITY;
    LogEntry &e = historyCache[idx];
    csv += String(e.timestamp) + ",";
    csv += (isnan(e.waterTemp) ? "" : String(e.waterTemp,2)) + ",";
    csv += (isnan(e.airTemp) ? "" : String(e.airTemp,2)) + ",";
    csv += (isnan(e.humidity) ? "" : String(e.humidity,2)) + ",";
    csv += String(e.tdsPpm,1) + ",";
    csv += String(e.co2ppm,1) + "\n";
  }
  return csv;
}

// ============================================================================
//  Web handlers
// ============================================================================
void handleRoot(){
  server.send_P(200, "text/html", PAGE_HTML);
}
void handleData(){
  server.send(200, "application/json", buildDataJson());
}
void handleHistory(){
  server.send(200, "application/json", buildHistoryJson());
}
void handleExport(){
  server.sendHeader("Content-Disposition", "attachment; filename=aquasense_history.csv");
  server.send(200, "text/csv", buildCsv());
}
void handleReset(){
  historyCount = 0;
  historyWriteIndex = 0;
  LogHeader hdr = {0,0};
  EEPROM.put(0, hdr);
  EEPROM.commit();
  server.send(200, "application/json", "{\"ok\":true}");
}
void handleNotFound(){
  // Captive-portal helper: bounce any unrecognized request to the dashboard
  // so phones/laptops auto-detect the portal and pop the "join network" UI.
  server.sendHeader("Location", "http://192.168.4.1/", true);
  server.send(302, "text/plain", "");
}

// ============================================================================
//  Setup / loop
// ============================================================================
void setup(){
  Serial.begin(115200);
  delay(500);

  ds18b20.begin();
  dht.begin();
  analogReadResolution(12);   // ADC: 0-4095

  EEPROM.begin(EEPROM_SIZE);
  loadHistoryFromEEPROM();

  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(apIP, apIP, IPAddress(255,255,255,0));
  WiFi.softAP(AP_SSID, AP_PASSWORD);
  dnsServer.start(DNS_PORT, "*", apIP);

  server.on("/", handleRoot);
  server.on("/api/data", handleData);
  server.on("/api/history", handleHistory);
  server.on("/api/export", handleExport);
  server.on("/api/reset", HTTP_POST, handleReset);
  server.onNotFound(handleNotFound);
  server.begin();

  Serial.println();
  Serial.println("======================================");
  Serial.println(" AquaSense Buoy — Dashboard Ready");
  Serial.print(" Connect to Wi-Fi: "); Serial.println(AP_SSID);
  Serial.print(" Then open: http://"); Serial.println(apIP);
  Serial.print(" Loaded "); Serial.print(historyCount); Serial.println(" saved log entries from EEPROM");
  Serial.println("======================================");

  readSensors();
  logReading();   // seed one entry immediately so the chart isn't empty on first load
}

void loop(){
  dnsServer.processNextRequest();
  server.handleClient();

  unsigned long now = millis();
  if(now - lastReadMs >= READ_INTERVAL_MS){
    lastReadMs = now;
    readSensors();
  }
  if(now - lastLogMs >= LOG_INTERVAL_MS){
    lastLogMs = now;
    logReading();
  }
}
