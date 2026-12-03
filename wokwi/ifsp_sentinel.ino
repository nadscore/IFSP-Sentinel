
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <DHT.h>
#include <Adafruit_Sensor.h>

// WIFI
const char* ssid = "Wokwi-GUEST";
const char* password = "";

// API IFSP SENTINEL - RENDER
const char* API_URL = "https://ifsp-sentinel.onrender.com/alerta";
const char* DEVICE_API_KEY = "xtF56T991kl";

// SENSOR DHT22
#define DHT_PIN 4
#define DHT_TYPE DHT22

// POTENCIOMETRO
#define WATER_PIN 34

// LEDS
#define LED_VERDE 25
#define LED_AMARELO 26
#define LED_VERMELHO 27

// BUZZER
#define BUZZER 18

DHT dht(DHT_PIN, DHT_TYPE);

// CONTROLE DE NOTIFICACOES
String ultimoStatus = "";

// FUNCAO DE ENVIO DE ALERTA PARA A API
void enviarAlerta(String status, float temperatura, float umidade, int agua) {

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Erro: Wi-Fi desconectado.");
    return;
  }

  WiFiClientSecure client;
  client.setInsecure(); // Apenas para simulacao no Wokwi

  HTTPClient http;
  http.setTimeout(20000);

  if (http.begin(client, API_URL)) {

    http.addHeader("Content-Type", "application/json");
    http.addHeader("X-Device-Key", DEVICE_API_KEY);

    String corpo = "{\"status\":\"" + status + "\"";

    if (status != "ERRO") {
      corpo += ",\"temperatura\":" + String(temperatura, 1);
      corpo += ",\"umidade\":" + String(umidade, 1);
      corpo += ",\"agua\":" + String(agua);
    }

    corpo += "}";

    Serial.println("Enviando alerta para a API...");

    int resposta = http.POST(corpo);

    Serial.print("Resposta HTTP: ");
    Serial.println(resposta);

    Serial.println(http.getString());

    if (resposta == 200) {
      Serial.println("Alerta enviado com sucesso!");
    } else {
      Serial.println("Falha no envio do alerta.");
    }

    http.end();

  } else {
    Serial.println("Erro ao conectar com a API.");
  }
}

// FUNCAO DE CONFIGURACAO
void setup() {

  Serial.begin(115200);

  // CONEXAO COM WI-FI
  Serial.println("Conectando ao Wi-Fi...");

  WiFi.begin(ssid, password, 6);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("Wi-Fi conectado!");

  Serial.print("Endereco IP: ");
  Serial.println(WiFi.localIP());

  // INICIALIZACAO DOS SENSORES
  dht.begin();

  pinMode(LED_VERDE, OUTPUT);
  pinMode(LED_AMARELO, OUTPUT);
  pinMode(LED_VERMELHO, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  Serial.println("\n================================");
  Serial.println("         IFSP SENTINEL");
  Serial.println(" Sistema de monitoramento iniciado");
  Serial.println("================================");

  ultimoStatus = "NORMAL";
}

// LOOP PRINCIPAL
void loop() {

  // LEITURA DOS SENSORES
  float temperatura = dht.readTemperature();
  float umidade = dht.readHumidity();

  int agua = analogRead(WATER_PIN);

  // VERIFICAR ERRO NO SENSOR
  if (isnan(temperatura) || isnan(umidade)) {

    Serial.println("ERRO: Falha na leitura do DHT22!");

    digitalWrite(LED_VERDE, LOW);
    digitalWrite(LED_AMARELO, LOW);
    digitalWrite(LED_VERMELHO, HIGH);

    tone(BUZZER, 2000);

    if (ultimoStatus != "ERRO") {

      enviarAlerta("ERRO", 0, 0, agua);

      ultimoStatus = "ERRO";
    }

    delay(2000);
    return;
  }

  // EXIBIR INFORMACOES
  Serial.println("\n--- MONITORAMENTO IFSP ---");

  Serial.print("Temperatura: ");
  Serial.print(temperatura);
  Serial.println(" C");

  Serial.print("Umidade: ");
  Serial.print(umidade);
  Serial.println(" %");

  Serial.print("Sensor de agua: ");
  Serial.println(agua);

  // DESLIGAR INDICADORES
  digitalWrite(LED_VERDE, LOW);
  digitalWrite(LED_AMARELO, LOW);
  digitalWrite(LED_VERMELHO, LOW);

  noTone(BUZZER);

  String statusAtual = "NORMAL";

  // SITUACAO CRITICA
  if (temperatura >= 32 || umidade >= 70 || agua > 3000) {

    statusAtual = "CRITICO";

    digitalWrite(LED_VERMELHO, HIGH);
    tone(BUZZER, 2000);

    Serial.println("ALERTA CRITICO!");
    Serial.println("Verificar infraestrutura dos servidores!");

  }

  // SITUACAO DE ATENCAO
  else if (temperatura > 27 ||
           temperatura < 18 ||
           umidade > 60 ||
           umidade < 20) {

    statusAtual = "ATENCAO";

    digitalWrite(LED_AMARELO, HIGH);

    Serial.println("ATENCAO: Alteracao identificada!");
    Serial.println("Verificar ambiente dos servidores.");

  }

  // SITUACAO NORMAL
  else {

    statusAtual = "NORMAL";

    digitalWrite(LED_VERDE, HIGH);

    Serial.println("STATUS: Ambiente normal.");
  }

  // ENVIAR ALERTA QUANDO O STATUS MUDAR
  if (statusAtual != ultimoStatus) {

    if (statusAtual == "CRITICO") {

      enviarAlerta(
        "CRITICO",
        temperatura,
        umidade,
        agua
      );

    }

    else if (statusAtual == "ATENCAO") {

      enviarAlerta(
        "ATENCAO",
        temperatura,
        umidade,
        agua
      );

    }

    else if (statusAtual == "NORMAL" &&
             ultimoStatus != "NORMAL") {

      enviarAlerta(
        "NORMAL",
        temperatura,
        umidade,
        agua
      );

    }

    ultimoStatus = statusAtual;
  }

  Serial.println("--------------------------");

  delay(2000);
}