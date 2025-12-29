#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

const char* ssid = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";
char auth[] = "Sd3y_EBQ5i2OZz_ivJMf7tco6d0i_wNP";

void connectWiFi() {
    Serial.printf("Connecting to WiFi %s", ssid);
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println(" connected");
}

void setupBlynk() {
    Blynk.begin(auth, ssid, password);
}

void sendResultToBlynk(int class_index, float confidence) {
    Blynk.virtualWrite(V1, "Class: " + String(class_index) + ", Confidence: " + String(confidence));
}
