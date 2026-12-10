#include <ArduinoJson.h>
#include <WiFi.h>
#include <WebSockets.h>
#include <WebSocketsServer.h>
#include <WebServer.h>
#include <Arduino.h>
#include <Math.h>
#include <LittleFS.h>
#include <PZEM004Tv30.h>
//Programa para ESP32
// Authentication functions / Funções para a autenticação
void handleLogin();
//void handleSession();
//void handleLogout();


// ==========================================
// AUTHENTICATION - BEENOUS
// ==========================================

// Administrator credentials (initial demonstration)
const char* ADMIN_USER = "as-admin";
const char* ADMIN_PASSWORD = "Beenous@2026";

// Authentication state
bool utilizadorAutenticado = false;

// Session information
String sessaoAtual = "";
unsigned long inicioSessao = 0;

// Session duration: 30 minutes
const unsigned long DURACAO_SESSAO = 30UL * 60UL * 1000UL;

//DEFINIÇÃO DA REDE DO SERVIDOR
//==============================================
const char* ssid = "BEENOUS-NETWORK";
//const char* rede = "iPhone 8Plus d’António Sabino";
//const char* rede = "d3ma";
//const char* rede = "Meturiana";
//const char* rede = "Shadownigth Comercial SNC";

const char* pass = "BEENOUS-PASS";
//const char* pass = "podeconectar_";
//const char* pass = "12345678_";
//const char* pass = "podeconectar_";
//const char* pass = "00000000";
//############################################

PZEM004Tv30 pzem1(Serial2, 16, 17);  // GPIO20 Rx (Tx do PZEM) GPIO21 Tx (Rx do PZEM)
float VOLTAGE, CURRENT, POWER, energy1, Freq, pf1, va1, VAR1;

#define ALTA_PRIORIDADE 18
#define BAIXA_PRIORIDADE 4

#define TENSAO1 34
#define CORRENTE1 35

#define FATOR_CALIBRACAO_T 0.509138
#define FATOR_CALIBRACAO_C 2.585197

//VARIÁVEIS PARA O ESTADO DAS CARGAS
bool loadHighState = false;
bool loadLowState = false;
//Configuração de aquisição
const int NUM_AMOSTRAS = 8000;
const int INTERVALO = 250;

//variáveis de prrocessamento
int c = 0;
//Tensão
float tensao = 0.0;
float offsetDC_T = 0.0;
float rmsCounts_T = 0.0;

//CORRENTE
float corrente = 0.0;
float offsetDC_C = 0.0;
float rmsCounts_C = 0.0;

//valor máximo e Mínimp de Tensão e Corrente
uint16_t valorMaximo_T = 4095;
uint16_t valorMinimo_T = 0;

uint16_t valorMaximo_C = 4095;
uint16_t valorMinimo_C = 0;


WebServer server(80);
WebSocketsServer webSocket(81);


//PÁGINA DE LOGIN || AUTENTICAÇÃO

void configurarEndpointAuth() {
  server.on("/api/auth/login", HTTP_POST, handleLogin);
  //server.on("/api/auth/sesson", HTTP_GET, handleSession);
  //server.on("/api/auth/logout", HTTP_POST, handleLogout);
}


void handleLogin() {

  // Check whether the request contains a body
  if (!server.hasArg("plain")) {

    server.send(400, "application/json",
                "{\"success\":false,\"message\":\"Empty request.\"}");

    return;
  }

  // Receive JSON body
  String body = server.arg("plain");

  // Create JSON document
  JsonDocument doc;

  // Deserialize JSON
  DeserializationError error = deserializeJson(doc, body);

  if (error) {

    server.send(400, "application/json",
                "{\"success\":false,\"message\":\"Invalid JSON.\"}");

    return;
  }

  // Extract credentials
  String username = doc["username"] | "";
  String password = doc["password"] | "";

  // Validate credentials
  if (username == ADMIN_USER && password == ADMIN_PASSWORD) {

    utilizadorAutenticado = true;

    inicioSessao = millis();

    // Temporary session identifier for initial testing
    sessaoAtual = String(esp_random(), HEX);

    server.send(200, "application/json",
                "{\"success\":true,\"message\":\"Login successful.\"}");

  } else {

    server.send(401, "application/json",
                "{\"success\":false,\"message\":\"Invalid credentials.\"}");
  }
}

void setup() {
  delay(2000);
  Serial.begin(115200);
  Serial.println("\nPZEM004T");


  //==========================================================================
  //Configuração do servidor de arquivos LittleFS
  if (!LittleFS.begin(true)) {
    Serial.println("Falha ao inicializar o Servidor de Arquivos");
    return;
  }

  Serial.println("Arquivos HOSPEDADOS no servidor");
  File root = LittleFS.open("/");
  File file = root.openNextFile();

  if (!file) {
    Serial.println();
    Serial.println("Nenhum arquivo Hospedado");
    Serial.println();
  }

  while (file) {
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

  //##########################################################################
  //############# FIM DA DEFINIÇÃO DO SERVIDOR DE ARQUIVO ####################
  //##########################################################################
  //==========================================================================
  //DEFINIÇÃO DE INICIALIZAÇÃO DA Wi-Fi
  WiFi.begin(ssid, pass);
  Serial.print("A conecta a Wi-Fi: ");
  Serial.println(ssid);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("Wi-Fi conectado com sucesso ");
  Serial.println(ssid);
  Serial.println();
  Serial.print("Endereço IP do servidor: ");
  Serial.println(WiFi.localIP());
  //FIM DA DEFINIÇÃO DE INICIALIZAÇÃO DA Wi-Fi

  //==========================================================================
  //CRIAÇÕES DAS API DE COMUNIÇÃO ENTRE O DASHBOARD E O SERVIDOR DO ESP32
  //==========================================================================

  //PÁGINA DE LOGIN || AUTENTICAÇÃO
  server.on("/", HTTP_GET, []() {
    File file = LittleFS.open("/login.html", "r");
    if (!file) {
      server.send(404, "text/plain", "Página de Autenticação não encontrada no Servidor(-_~)");
      return;
    }
    server.streamFile(file, "text/html");
    file.close();
  });

  server.on("/login.js", HTTP_GET, []() {
    File file = LittleFS.open("/login.js", "r");
    if (!file) {
      server.send(404, "text/plain", "Arquivo JS para o login não Encontrado no servidor (-_~)");
      return;
    }
    server.streamFile(file, "application/javaScript");
    file.close();
  });

  //PÁGINA PRINCIPAL
  server.on("/index.html", HTTP_GET, []() {
    File file = LittleFS.open("/index.html", "r");
    if (!file) {
      server.send(404, "text/plain", "Página Principal não Encontrada no Servidor (-_~)");
      return;
    }
    server.streamFile(file, "text/html");
    file.close();
  });

  server.on("/style.css", HTTP_GET, []() {
    File file = LittleFS.open("/style.css", "r");
    if (!file) {
      server.send(404, "text/plain", "Folha CSS não encontrada no servidor (-_~)");
      return;
    }
    server.streamFile(file, "text/css");
    file.close();
  });

  //JAVASCRIPT PRINCIPAL
  server.on("/script.js", HTTP_GET, []() {
    File file = LittleFS.open("/script.js", "r");
    if (!file) {
      server.send(404, "text/plain", "JavaScript Principal não encontrado (-_~)");
    }
    server.streamFile(file, "application/css");
    file.close();
  });

  //============================================================
  //CRIAÇÃO DOS ENDPOINTS PRINCIPAIS
  configurarEndpointAuth();

  //==============PRIORIDADES=================
  server.on("/api/loads/on", HTTP_GET, []() {
    String json = "{}";
    LigarAll();
    server.send(200, "application/json", json);
  });

  server.on("/api/loads/off", HTTP_GET, []() {
    String json = "{}";
    DesligarAll();
    server.send(200, "application/json", json);
  });
  //#####################################################################################
  //### FIM DAS CRIAÇÕES DAS API DE COMUNIÇÃO ENTRE O DASHBOARD E O SERVIDOR DO ESP32 ###
  //#####################################################################################
  //=====================MENSAGEM DE SUCESSO DE INICIALIZAÇÃO============================
  analogReadResolution(12);
  //#####################################################################################
  //### INICIALIZAÇÃO DO SERVIDOR ###
  //#####################################################################################
  server.begin();//Inicialização do servidor
  Serial.println("SERVIDOR HTTP INICIADO");
  Serial.println("========================================================");
  Serial.println("============BEENOUS - System is alredy ready=============");
  Serial.println("========================================================");
  delay(1000);
}

void loop() {
  server.handleClient();
  //==========================================================================
  //AQUISIÇÃO PELO PZEM-004Tv4
  //==========================================================================
  VOLTAGE = pzem1.voltage();
  VOLTAGE = zeroIfNan(VOLTAGE);
  CURRENT = pzem1.current();
  CURRENT = zeroIfNan(CURRENT);
  POWER = pzem1.power();
  POWER = zeroIfNan(POWER);
  energy1 = pzem1.energy() / 1000;  //kwh
  energy1 = zeroIfNan(energy1);
  Freq = pzem1.frequency();
  Freq = zeroIfNan(Freq);
  pf1 = pzem1.pf();
  pf1 = zeroIfNan(pf1);
  if (pf1 == 0)
    va1 = 0;
  else
    va1 = POWER / pf1;

  if (pf1 == 0)
    VAR1 = 0;
  else
    VAR1 = POWER / pf1 * sqrt(1 - sq(pf1));

  Serial.println("");
  Serial.printf("Voltage        : %.2f\ V\n", VOLTAGE);
  Serial.printf("Current        : %.2f\ A\n", CURRENT);
  Serial.printf("Power Active   : %.2f\ W\n", POWER);
  Serial.printf("Frequency      : %.2f\ Hz\n", Freq);
  Serial.printf("Cosine Phi     : %.2f\ PF\n", pf1);
  Serial.printf("Energy         : %.2f\ kWh\n", energy1);
  Serial.printf("Apparent Power : %.2f\ VA\n", va1);
  Serial.printf("Reactive Power : %.2f\ VAR\n", VAR1);
  Serial.printf("---------- END ----------");
  Serial.println("");
  //##########################################################################
  //################# FIM DA AQUISIÇÃO PELO PZEM004Tv4 #######################
  //##########################################################################

  //==========================================================================
  //AQUISIÇÃO PELO ZMPT101b(sensor de tensão) e ACS712 (sensor de corrente)
  //==========================================================================
  uint64_t soma_T = 0;
  uint64_t somaQuadrados_T = 0;

  //Corrente
  uint64_t soma_C = 0;
  uint64_t somaQuadrados_C = 0;

  //Tensão
  valorMaximo_T = 0;
  valorMinimo_T = 4095;

  //Corrente
  valorMaximo_C = 0;
  valorMinimo_C = 4095;

  uint32_t inicio = micros();

  for (int i = 0; i < NUM_AMOSTRAS; i++) {
    while ((uint32_t)(micros() - inicio) < (uint32_t)(i * INTERVALO)) {
    }
    uint16_t leitura_T = analogRead(TENSAO1);
    uint16_t leitura_C = analogRead(CORRENTE1);
    //TENSÃO
    soma_T += leitura_T;
    somaQuadrados_T += (uint64_t)leitura_T * leitura_T;

    //CORRENTE
    soma_C += leitura_C;
    somaQuadrados_C += (uint64_t)leitura_C * leitura_C;


    // TENSÃO
    if (leitura_T > valorMaximo_T) {
      valorMaximo_T = leitura_T;
    }

    if (leitura_T < valorMinimo_T) {
      valorMinimo_T = leitura_T;
    }

    // CORRENTE
    if (leitura_C > valorMaximo_C) {
      valorMaximo_C = leitura_C;
    }

    if (leitura_C < valorMinimo_C) {
      valorMinimo_C = leitura_C;
    }
  }
  //CALCULO DA MÉDIA DO OFFSET DC

  //TENSÃO
  float media_T = (float)soma_T / NUM_AMOSTRAS;
  offsetDC_T = media_T;


  //CORRENTE
  float media_C = (float)soma_C / NUM_AMOSTRAS;
  offsetDC_C = media_C;


  //Calculo do RMS AC

  //TENSÃO
  float mediaQuadrados_T = (float)somaQuadrados_T / NUM_AMOSTRAS;

  float variancia_T = mediaQuadrados_T - (media_T * media_T);

  //CORRENTE
  float mediaQuadrados_C = (float)somaQuadrados_C / NUM_AMOSTRAS;
  float variancia_C = mediaQuadrados_C - (media_C * media_C);


  if (variancia_T < 0) {
    variancia_T = 0;
  }
  if (variancia_C < 0) {
    variancia_C = 0;
  }

  rmsCounts_T = sqrtf(variancia_T);
  rmsCounts_C = sqrtf(variancia_C);

  //CALIBRAÇÃO PARA AS GRANDEZAS REAIS

  //TENSÃO
  tensao = rmsCounts_T * FATOR_CALIBRACAO_T;

  //CORRENTE
  corrente = rmsCounts_C * FATOR_CALIBRACAO_C;

  //APRESENTANDO OS RESULTADOS
  Serial.println();

  Serial.println("========== BEENOUS V1.1 ===========");
  Serial.println("======== SENSOR DE TENSÃO =========");

  Serial.print("Offset DC: ");
  Serial.println(offsetDC_T, 2);

  Serial.print("RMS AC: ");
  Serial.println(rmsCounts_T, 2);

  Serial.print("Tensão AC: ");
  Serial.print(tensao, 2);
  Serial.println(" V");

  Serial.print("ADC mínimo: ");
  Serial.println(valorMinimo_T);

  Serial.print("ADC máximo: ");
  Serial.println(valorMaximo_T);

  Serial.print("Pico a Pico: ");
  Serial.println(valorMaximo_T - valorMinimo_T);

  Serial.println("====================================");

  Serial.println("========== BEENOUS V1.1 ============");
  Serial.println("======= SENSOR DE CORRENTE =========");

  Serial.print("Offset DC: ");
  Serial.println(offsetDC_C, 2);

  Serial.print("RMS AC: ");
  Serial.println(rmsCounts_C, 2);

  Serial.print("Corrente AC: ");
  Serial.print(corrente, 2);
  Serial.println(" A");

  Serial.print("ADC mínimo: ");
  Serial.println(valorMinimo_C);

  Serial.print("ADC máximo: ");
  Serial.println(valorMaximo_C);

  Serial.print("Pico a Pico: ");
  Serial.println(valorMaximo_C - valorMinimo_C);
  //##################################################################################
  //##FIM DA AQUISIÇÃO PELO ZMPT101b(sensor de tensão) e ACS712 (sensor de corrente)##
  //##################################################################################
  //===============================================
}



float zeroIfNan(float v) {
  if (isnan(v))
    v = 0;
  return v;
}

//==========================================================================
//FUNÇÕES PARA LIGAR E DESLIGAR AS CARGAS
//==========================================================================
//LIGAR TODAS AS Caras
void LigarAll() {
  digitalWrite(ALTA_PRIORIDADE, HIGH);
  digitalWrite(BAIXA_PRIORIDADE, HIGH);
  loadHighState = true;
  loadLowState = true;
}

//DESLIGAR TODAS AS Caras
void DesligarAll() {
  digitalWrite(ALTA_PRIORIDADE, LOW);
  digitalWrite(BAIXA_PRIORIDADE, LOW);
  loadHighState = false;
  loadLowState = false;
}

//LIGAR Caras de alta prioridade
void LigarHigh() {
  digitalWrite(ALTA_PRIORIDADE, HIGH);
  loadHighState = true;
}

//LIGAR Caras de baixa prioridade
void LigarLow() {
  digitalWrite(BAIXA_PRIORIDADE, HIGH);
  loadLowState = true;
}

//DESLIGAR Caras de alta prioridade
void DesligarHigh() {
  digitalWrite(ALTA_PRIORIDADE, LOW);
  loadHighState = false;
}

//DESLIGAR Caras de baixa prioridade
void DesligarLow() {
  digitalWrite(BAIXA_PRIORIDADE, LOW);
  loadLowState = false;
}

//Criação do Objecto JSON
String obterDadosJSON() {
  String json = "{";
  json += "\"Tensao\": ";
  json += tensao;

  json += ",\"Corrent_LowLoad\": ";
  json += corrente;

  json += ",\"Corrent_HIighLoad\": ";
  json += CURRENT;

  json += ",\"Potencia\": ";
  json += POWER;

  json += ",\"Energia\": ";
  json += energy1;

  json += ",\"Frequencia\": ";
  json += Freq;

  json += ",\"lampStateHigh\": ";
  json += loadHighState ? "true" : "false";

  json += ",\"lampStateLow\": ";
  json += loadLowState ? "true" : "false";

  json += "}";
  return json;
}

//ACTUALIZAÇÕES DA INTERFACE PELO WEBSOCKETS
void BroadcastDados() {
  String dados = obterDadosJSON();
  webSocket.broadcastTXT(dados);
  return;
}

//CRIAÇÃO DO EVENTO WEBSOCKETS
String eventoWebSocket(
  uint8_t numero,
  WStype_t tipo,
  uint8_t* payload,
  size_t comprimento) {
  if (tipo == WStype_CONNECTED) {
    String dados = obterDadosJSON();
    webSocket.sendTXT(
      numero, dados);
  }
}
