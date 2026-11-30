
#include <WebServer.h>
#include <WiFi.h>
#include <LittleFS.h>


#define lampada 18
#define ir 34

const char* rede = "BEENOUS-NRTWORK";
//const char* rede = "iPhone 8Plus d’António Sabino";
//const char* rede = "d3ma";
//const char* rede = "Meturiana";
//const char* rede = "Shadownigth Comercial SNC";

const char* pass = "BEENOUS-PASS";
//const char* pass = "podeconectar_";
//const char* pass = "12345678_";
//const char* pass = "podeconectar_";
//const char* pass = "00000000";


WebServer server(80);
WebSocketsServer webSocket(81);

void LigarLampada(){
  digitalWrite(lampada, HIGH);
}
void DesligarLampada(){
  digitalWrite(lampada, LOW);
}

void setup() {
  Serial.begin(112500);
  Serial.println("==========================================");
  Serial.println("============BEENOUS INICIANDO=============");
  Serial.println("==========================================");
  WiFi.begin(ssid, pass);


}

void loop() {
  // put your main code here, to run repeatedly:

}
  