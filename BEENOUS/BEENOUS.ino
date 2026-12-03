
//CREDENCIAIS DO USUARIO ADMIN
const char* username = "";
const char* password = "";

//definição da Rede do Wi-Fi
//const char* rede = "BEENOUS-NRTWORK";
//const char* rede = "iPhone 8Plus d’António Sabino";
const char* rede = "d3ma";
//const char* rede = "Meturiana";
//const char* rede = "Shadownigth Comercial SNC";

//const char* pass = "BEENOUS-PASS";
//const char* pass = "podeconectar_";
const char* pass = "12345678_";
//const char* pass = "podeconectar_";
//const char* pass = "00000000";



#include <WebServer.h>
#include <WiFi.h>
#include <LittleFS.h>

//DEFINIÇÃO DAS VARIÁVEIS GLOBAIS
int c;
c = 0;
#define ALTA_PRIORIDADE 18
#define BAIXA_PRIORIDADE 16

#define TENSAO1 35
#define TENSAO2 36

#define CORRENTE1 32
#define CORRENTE2 33

//Criação do Objecto JSON
String ObterDadosJSON(){
  String json = "{";
  json += "\"Tensao\": ";
  json += tensaoGeral;

  json += ",\"Corrente\": ";
  json += correnteGeral;

  json += ",\"Potencia\": ";
  json += PotenciaAtiva;

  json += ",\"Energia\": ";
  json += EnergiaGeral;

  json += ",\"Frequencia\": ";
  json += Frequencia;

  json += "}";
  return json;
}

//ACTUALIZAÇÕES DA INTERFACE PELO WEBSOCKETS
void BrodcastDados(){
  websocket.broadcastTXT(ObterDadosJSON());
}

//CRIAÇÃO DO EVENTO WEBSOCKETS
void eventoWebSocket(
  uint8_t numero,
  WStype_t tipo,
  uint8_t * payload,
  size_t comprimento
){
  if (tipo == WStype_CONNERCTED)
  {
    WebSocket,sendTXT(
      numero, BroadcastDados()
      );
    }
}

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
//CONFIGURAÇÃO DA PINAGEM
  pinMode(ALTA_PRIORIDADE, OUTPUT);
  pinMode(BAIXA_PRIORIDADE, OUTPUT);
  
  //Configuração do servidor de arquivos LittleFS
  if (!LittleFS.begin(true)){
    Serial.println("Falha ao inicializar o Servidor de Arquivos");
    return;
  }
  WiFi.begin(ssid, pass);
  Serial.println("Arquivos no servidor!");
  File root = LittleFS.open("/");
  File file = root.openNextFile();

  if(!file){
    Serial.println();
    Serial.println("Nenhum arquivo Hospedado");
    Serial.println();
  }

  while(file){
    c += 1;
    Serial.println();
    Serial.print(c);
    Serial.print("º Aquivo Hospedado: ");
    Serial.println(file.name());

    Serial.print("Tamanho: ");
    Serial.println(file.size());

    file = root.openNextFile();
  }

  Serial.println("SERVIDOR DE ARQUIVOS CONECTADO");

  Serial.println("A conecta a Wi-Fi {}\n", ssid);

  while(WiFi.status() != WL_CONNECTATED){
    delay(500);
    Serisl.print(".");
  }

  Serial.println("Wi-Fi {}\n conectado com sucesso", ssid);
  Serial.println();
  Serial.println("IP do servidor {}\n", WiFi.localIP());

//PÁGINA DE LOGIN || AUTENTICAÇÃO
  server.on("/", HTTP_GET, []() {
    File file = LittleFS.open("/login.html", r);
    if (!file){
      server.send(404, "text/plain", "Página de Autenticação não encontrada no Servidor(-_~)");
      return;
    }
    server.streamFile(file, "text/html");
    file.close();
  });
  server.on("/login.js", HTTP_GET, []() {
    File file = LittleFS.open("/login.js", r);
    if(!file){
      server.send(404, "text/plain", "Arquivo JS para o login não Encontrado no servidor (-_~)");
    }
    server.streamFile(file, "application/javaScript");
    file.close();
  });

  //PÁGINA PRINCIPAL
  server.on("/index.html", HTTP_GET, []() {
    File file = LittleFS.open("/index.html", r);
    if(!file){
      server.send(404, "text/plain", "Página Principal não Encontrada no Servidor (-_~)");
      return;
    }
    server.streamFile(file, "text/html");
    file.close();
  });

  server.on("/style.css", HTTP_GET, []() {
    File file = LittleFS.open("/style.css", r);
    if(!file){
      server.send(404, "text/plain", "Folha CSS não encontrada no servidor (-_~)");
    }
    server.streamFile(file, "text/css");
    file.close();
  });

  //JAVASCRIPT PRINCIPAL
  server.on("/script.js", HTTP_GET, []() {
    File file = LittleFS.open("/script.js", r);
    if (!file){
      server.send(404, "text/plain", "JavaScript Principal não encontrado (-_~)"):
    }
    server.streamFile(file, "application/css");
    file.close();
  })

//============================================================
  //CRIAÇÃO DOS ENDPOINTS PRINCIPAIS

  //=================AUTENTICAÇÃO===================
  server.on("/api/auth/login", HTTP_POST, [](){
    String json = "{}";
    server.send (200, "application/json", json);
  });

  server.on("/api/auth/logout", HTTP_POST, [](){
    String json = "{}";
    server.send (200, "application/json", json);
  });

  server.on("/api/auth/session", HTTP_GET, [](){
    String json = "{}";
    server.send (200, "application/json", json);
  });



  //==============PRIORIDADES=================
  server.on("/api/loads/on", HTTP_GET, []() {
    String json = "{}";
    LigarLampada();
    server.send(200, "application/json", json);
  });

  server.on("/api/loads/off", HTTP_GET, []() {
    String json = "{}";
    DesligarLampada();
    server.send(200, "application/json", json);
  });
//============================================================
  


  Serial.println("==========================================");
  Serial.println("============BEENOUS INICIANDO=============");
  Serial.println("==========================================");



}

void loop() {
  // put your main code here, to run repeatedly:

}
  