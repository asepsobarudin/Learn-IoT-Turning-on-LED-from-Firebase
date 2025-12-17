#include <Arduino.h>
#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include <time.h>
#include "config.h"

// Define Firebase Data object
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

// Variable to store last lamp status
int lastStatus = -1;
String wifiStatus = "";

void setup()
{
  // put your setup code here, to run once:
  Serial.begin(115200);
  Serial.println("Starting...");
  delay(5000);

  // Connect WIFI
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Menghubungkan ke WiFi");
  while (WiFi.status() != WL_CONNECTED)
  {
    Serial.print(".");
    delay(1000);
  }
  Serial.println("");
  wifiStatus = "Terhubung ke WiFi: " + String(WIFI_SSID) + " dengan IP: " + WiFi.localIP().toString();
  Serial.println(wifiStatus);

  // Initialization Firebase
  config.api_key = FIREBASE_KEY;
  config.database_url = FIREBASE_URL;

  // Auth Firebase
  auth.user.email = AUTH_EMAIL;       // Optional
  auth.user.password = AUTH_PASSWORD; // Optional

  // Connect Firebase
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);
  Serial.println("Firebase Connected!");

  // Set Time
  configTime(7 * 3600, 0, "pool.ntp.org", "time.nist.gov"); // WIB +7

  pinMode(2, OUTPUT);
  digitalWrite(2, LOW);
}

void loop()
{
  // put your main code here, to run repeatedly:
  if (Firebase.RTDB.getInt(&fbdo, "/lampu"))
  {
    int statusLampu = fbdo.intData();

    digitalWrite(2, statusLampu ? HIGH : LOW);

    // Cek perubahan status
    if (statusLampu != lastStatus)
    {
      lastStatus = statusLampu;
      Serial.println(statusLampu ? "Lampu ON" : "Lampu OFF");

      // Ambil waktu sekarang
      struct tm timeinfo;
      if (!getLocalTime(&timeinfo))
      {
        Serial.println("Gagal ambil waktu!");
      }
      else
      {
        char timestamp[25];
        strftime(timestamp, 25, "%Y-%m-%d %H:%M:%S", &timeinfo);

        // Set JSON
        String path = "/lampuHistory";
        FirebaseJson json;
        json.set("timestamp", timestamp);
        json.set("status", statusLampu);

        // Save Hisory to RTDB
        if (Firebase.RTDB.pushJSON(&fbdo, path, &json))
        {
          Serial.println("Histori tersimpan");
        }
        else
        {
          Serial.print("Error push: ");
          Serial.println(fbdo.errorReason());
        }
      }
    }
  }
  else
  {
    Serial.println(fbdo.errorReason());
  }

  delay(1000); // Delay 1 second
}
