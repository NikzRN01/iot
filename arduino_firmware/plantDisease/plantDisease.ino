#define BLYNK_TEMPLATE_ID "TMPL3D1hF6ZsP"
#define BLYNK_TEMPLATE_NAME "PlantDisease"
#define BLYNK_AUTH_TOKEN "VSrgvtTAtxI53KWZlqK3Py_fkB-aUSJJ"

#define BLYNK_PRINT Serial
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

// ---- Virtual Pins (must match Blynk app) ----
const int V_PIN_RED_LED   = V0;
const int V_PIN_GREEN_LED = V1;
const int V_PIN_GAUGE     = V2;
const int V_PIN_TERM      = V3;

// ---- Wi-Fi creds ----
char auth[] = BLYNK_AUTH_TOKEN;
char ssid[] = "Indu";
char pass[] = "indu1234";


WidgetTerminal terminal(V_PIN_TERM);


int currentPercent = 0;
String currentLabel = "Unknown";


void sendToTerminal(const String &msg, bool clearFirst = false) {
  Serial.println(String("[TERM] ") + msg);
  if (!Blynk.connected()) return;
  if (clearFirst) {
    terminal.clear();
    delay(30);
  }
  terminal.println(msg);
  terminal.flush();
}

void applyClassification(const String& label, int pct) {
  currentLabel = label;
  currentPercent = constrain(pct, 0, 100);

  const bool isHealthy = (label == "Healthy");

  // LEDs: green for healthy, red for diseased
  Blynk.virtualWrite(V_PIN_GREEN_LED, isHealthy ? 255 : 0);
  Blynk.virtualWrite(V_PIN_RED_LED,   isHealthy ? 0   : 255);

  Blynk.virtualWrite(V_PIN_GAUGE, currentPercent);

  String msg = String(currentPercent) + "% " + (isHealthy ? "Healthy" : ("Diseased: " + label));
  sendToTerminal(msg, false);
}

void parseLine(const String& line) {
  // Expected: CLS:<Label>,PCT:<int>
  int p_cls = line.indexOf("CLS:");
  int p_com = line.indexOf(",PCT:");
  if (p_cls < 0 || p_com < 0) return;

  String label = line.substring(p_cls + 4, p_com);
  String pctStr = line.substring(p_com + 5);
  label.trim();
  pctStr.trim();

  if (label.length() == 0) return;

  int pct = pctStr.toInt();
  if (pct < 0 || pct > 100) pct = constrain(pct, 0, 100);

  applyClassification(label, pct);
}

void readSerialAndUpdate() {
  static String buf;
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      if (buf.length() > 0) {
        parseLine(buf);
        buf = "";
      }
    } else {
      buf += c;
      if (buf.length() > 200) {
        // Avoid runaway growth
        buf.remove(0, buf.length() - 200);
      }
    }
  }
}

BLYNK_CONNECTED() {
  // Sync widgets
  Blynk.syncVirtual(V_PIN_GAUGE);
  Blynk.syncVirtual(V_PIN_RED_LED);
  Blynk.syncVirtual(V_PIN_GREEN_LED);

  // Neutral state until Pi sends first line
  applyClassification("Waiting", 0);
  sendToTerminal("ESP32 connected to Blynk. Awaiting classification from Raspberry Pi...", true);
}

void setup() {
  Serial.begin(115200);
  delay(100);

  Serial.println("\n=== PlantDisease ESP32 bridge starting ===");
  Serial.print("WiFi SSID: "); Serial.println(ssid);
  sendToTerminal("Booting... connecting to Blynk...", true);

  Blynk.begin(auth, ssid, pass);  // blocks until WiFi+Blynk are connected or timeout
  Serial.println("Blynk.begin() completed.");
}

void loop() {
  Blynk.run();
  readSerialAndUpdate();
}
