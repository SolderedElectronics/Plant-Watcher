#include <SHTC3-SOLDERED.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <LTR-507-Light-And-Proximity-Sensor-SOLDERED.h>
#include <WiFi.h>
#include <HTTPClient.h>

LTR507 ltr;
SHTC3 sht;
OneWire ow(7);
DallasTemperature ds(&ow);

const int SOIL_PIN = 6;
const char* SSID = "Stefan";
const char* PASS = "granatir";
const char* WEBHOOK = "https://webhook.site/79927188-abca-4497-b2eb-185155bf8f44";
const int SLEEP_S = 300;

void setup() {
  Serial.begin(115200);

  Serial.println("LTR507 init");
  ltr.init();
  ltr.setALSGain(LTR507_ALS_GAIN_RANGE1);
  ltr.setALSMeasRate(LTR507_ALS_MEASUREMENT_RATE_100MS);

  Serial.println("SHTC3 init");
  if (!sht.begin()) while (1) {}

  Serial.println("DS18B20 init");
  ds.begin();

  uint16_t light = ltr.getLightIntensity();
  sht.sample();
  float hum = sht.readHumidity();
  ds.requestTemperatures();
  float t18 = ds.getTempCByIndex(0);

  int soilADC = analogRead(SOIL_PIN);
  int soilPct = constrain(map(soilADC, 3200, 1200, 0, 100), 0, 100);

  Serial.print("Light: "); Serial.println(light);
  Serial.print("Hum: "); Serial.println(hum);
  Serial.print("Temp: "); Serial.println(t18);
  Serial.print("Soil: "); Serial.println(soilPct);

  Serial.print("WiFi");
  WiFi.mode(WIFI_MODE_STA);
  WiFi.begin(SSID, PASS);
  while (WiFi.status() != WL_CONNECTED) {
    delay(250);
    Serial.print(".");
  }
  Serial.println(" OK");

  HTTPClient http;
  http.begin(WEBHOOK);
  http.addHeader("Content-Type", "application/json");

  String j = "{";
  j += "\"light\":" + String(light) + ",";
  j += "\"hum\":" + String(hum,2) + ",";
  j += "\"temp\":" + String(t18,2) + ",";
  j += "\"soilPct\":" + String(soilPct);
  j += "}";

  Serial.println("POST data");
  http.POST(j);

  if (soilPct < 80) {
    Serial.println("Soil < 80%");
    http.POST(String("{\"warning\":\"soil_low\",\"soilPct\":") + soilPct + "}");
  }

  http.end();

  Serial.println("Sleep");
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);

  esp_sleep_enable_timer_wakeup((uint64_t)SLEEP_S * 1000000ULL);
  esp_deep_sleep_start();
}

void loop() {}