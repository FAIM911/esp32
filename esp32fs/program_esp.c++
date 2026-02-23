#include <WiFi.h>
#include <WiFiManager.h>
#include <ESPAsyncWebServer.h>
#include <SPIFFS.h>
#include <MFRC522.h>
#include <ArduinoJson.h>
#include <SPI.h>

#define SS_PIN 5
#define RST_PIN 4
#define BUZZER 27

AsyncWebServer server(80);
MFRC522 rfid(SS_PIN, RST_PIN);

String adminUser = "admin";
String adminPass = "12345";
bool loggedIn = false;

String currentUID = "";
float temperature = 0;

void beep(){
  digitalWrite(BUZZER, HIGH);
  delay(120);
  digitalWrite(BUZZER, LOW);
}

float readTemperature(){
  return (temprature_sens_read() - 32) / 1.8;
}

void scanRFID(){
  if (!rfid.PICC_IsNewCardPresent()) return;
  if (!rfid.PICC_ReadCardSerial()) return;

  currentUID="";
  for(byte i=0;i<rfid.uid.size;i++){
    currentUID += String(rfid.uid.uidByte[i],HEX);
  }
  beep();
}

void setup(){
  Serial.begin(115200);
  pinMode(BUZZER, OUTPUT);

  SPI.begin();
  rfid.PCD_Init();
  SPIFFS.begin(true);

  WiFiManager wm;
  bool res = wm.autoConnect("ESP32-SETUP");

  if(!res){
    ESP.restart();
  }

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(SPIFFS,"/login.html","text/html");
  });

  server.on("/dashboard", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(SPIFFS,"/dashboard.html","text/html");
  });

  server.on("/login", HTTP_POST, [](AsyncWebServerRequest *request){
    String user = request->arg("user");
    String pass = request->arg("pass");
    if(user==adminUser && pass==adminPass){
      loggedIn = true;
      request->redirect("/dashboard");
    } else {
      request->send(401,"text/plain","Login Failed");
    }
  });

  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *request){
    StaticJsonDocument<256> doc;
    doc["uid"] = currentUID;
    doc["temp"] = readTemperature();
    doc["rssi"] = WiFi.RSSI();
    doc["ip"] = WiFi.localIP().toString();

    String json;
    serializeJson(doc,json);
    request->send(200,"application/json",json);
  });

  server.begin();
}

void loop(){
  scanRFID();
}