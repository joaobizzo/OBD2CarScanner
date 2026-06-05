#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoOTA.h>
#include <BluetoothSerial.h>
#include <SPI.h>
#include <SD.h>

// --------------------------------------------------------
// MÁQUINA DE ESTADOS DO SISTEMA
// --------------------------------------------------------
enum SystemState {
  STATE_INIT,
  STATE_DRIVING,  // Bluetooth ON, lendo ELM327, Display ON, LEDs ON, gravando LittleFS
  STATE_SYNC_OTA  // Wi-Fi AP ON, Web Server ON, OTA ON, Bluetooth OFF
};

SystemState currentState = STATE_INIT;

// --------------------------------------------------------
// CONFIGURAÇÕES DE PINOS (Hardware e Prevenção de Conflitos)
// --------------------------------------------------------
// Display I2C (Ex: SSD1306)
#define I2C_SDA_PIN 21
#define I2C_SCL_PIN 22

// Comunicação UART com o ESP32-C3 (Shift Light Escravo)
#define C3_TX_PIN 33
#define C3_RX_PIN 32
HardwareSerial SerialC3(2); // Usa UART2

// Botão de alternância de modos (Deve possuir pull-down externo, Input-Only pin)
#define SYNC_BUTTON_PIN 34 

// Cartão SD (Compartilha o barramento SPI - MOSI:23, MISO:19, SCK:18)
#define SD_CS_PIN 27

// --------------------------------------------------------
// INSTÂNCIAS GLOBAIS
// --------------------------------------------------------
BluetoothSerial SerialBT;
WebServer server(80);

const char* ssid = "ESP32_Fox_Datalogger";
const char* password = "foxpassword";

// Variável para controle de debounce do botão
unsigned long lastButtonPress = 0;

// --------------------------------------------------------
// FUNÇÕES DE TRANSIÇÃO E REDE
// --------------------------------------------------------
void setupWiFiAndOTA() {
  Serial.println("Iniciando Modo SYNC/OTA...");
  
  // Cria Access Point
  WiFi.softAP(ssid, password);
  IPAddress IP = WiFi.softAPIP();
  Serial.print("Access Point Iniciado. IP: ");
  Serial.println(IP);

  // Configuração do Arduino OTA
  ArduinoOTA.onStart([]() {
    String type;
    if (ArduinoOTA.getCommand() == U_FLASH) {
      type = "sketch";
    } else { // U_FS
      type = "filesystem";
    }
    Serial.println("Start updating " + type);
    // Aqui: Desligar fitas de LED para evitar problemas durante flash
  });
  
  ArduinoOTA.onEnd([]() {
    Serial.println("\nUpdate Concluído.");
  });
  
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    Serial.printf("Progresso OTA: %u%%\r", (progress / (total / 100)));
  });
  
  ArduinoOTA.onError([](ota_error_t error) {
    Serial.printf("Erro OTA [%u]: ", error);
  });
  
  ArduinoOTA.begin();

  // Rotas do WebServer para download de logs
  server.on("/", []() {
    String html = "<h1>VW Fox 2007 Datalogger</h1>";
    html += "<p><a href='/logs'>Baixar Logs (CSV)</a></p>";
    server.send(200, "text/html", html);
  });

  server.on("/logs", []() {
    // Placeholder: Futuramente ler arquivo CSV do Cartão SD e enviar como download
    server.send(200, "text/plain", "Data,RPM,Speed,Load\n12:00:01,2500,60,40%\n");
  });

  server.begin();
  Serial.println("WebServer Iniciado.");
}

void stopWiFiAndOTA() {
  server.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  Serial.println("Wi-Fi Desligado.");
}

void setupBluetooth() {
  Serial.println("Iniciando Bluetooth...");
  SerialBT.begin("ESP32_OBD2_Fox"); // Nome visível no pareamento
  Serial.println("Bluetooth pronto. Conecte ao ELM327.");
}

void stopBluetooth() {
  SerialBT.end();
  Serial.println("Bluetooth Desligado.");
}

// --------------------------------------------------------
// FUNÇÕES PLACEHOLDER (Futuros Módulos)
// --------------------------------------------------------
void updateDisplay() {
  // TODO: Instanciar bibliotecas Adafruit_SSD1306 ou TFT_eSPI
  // Dica: Atualizar display no máximo a cada 100-200ms para não gargalar loop
}

void updateShiftLight(int rpm) {
  // Envia o RPM lido via UART para o ESP32-C3
  // O C3 cuidará da lógica do FastLED de forma independente.
  SerialC3.print("RPM:");
  SerialC3.println(rpm);
}

// --------------------------------------------------------
// SETUP E LOOP PRINCIPAL
// --------------------------------------------------------
void setup() {
  Serial.begin(115200);
  pinMode(SYNC_BUTTON_PIN, INPUT); 

  // Inicializa comunicação UART2 com o ESP32-C3
  SerialC3.begin(115200, SERIAL_8N1, C3_RX_PIN, C3_TX_PIN);

  // Inicialização do Cartão SD no VSPI
  if(!SD.begin(SD_CS_PIN)){
    Serial.println("Aviso: Falha ao montar o Cartão SD. Verifique as conexões SPI e o pino CS (27).");
  } else {
    Serial.println("Cartão SD montado com sucesso.");
  }
  
  // Força estado inicial
  currentState = STATE_DRIVING;
  setupBluetooth();
  
  // TODO: Init Display (I2C/SPI)
  // TODO: Cuidar do FastLED no código do ESP32-C3 (outro arquivo .ino)
}

void loop() {
  // Gerencia transição acionada por botão (com debounce simples)
  bool buttonPressed = (digitalRead(SYNC_BUTTON_PIN) == HIGH);
  if (buttonPressed && (millis() - lastButtonPress > 1000)) {
    lastButtonPress = millis();
    
    // Alternância manual de estados
    if (currentState == STATE_DRIVING) {
      stopBluetooth();
      setupWiFiAndOTA();
      currentState = STATE_SYNC_OTA;
    } else {
      stopWiFiAndOTA();
      setupBluetooth();
      currentState = STATE_DRIVING;
    }
  }

  // Máquina de Estados
  switch (currentState) {
    case STATE_INIT:
      // Estado de transição vazio
      break;

    case STATE_DRIVING:
      // 1. LER DADOS DO ELM327
      if (SerialBT.available()) {
        // char c = SerialBT.read();
        // Lógica de parse ISO 9141-2 PIDs...
      }
      
      // 2. SALVAR NO CARTÃO SD
      // File dataFile = SD.open("/log.csv", FILE_APPEND);
      // if (dataFile) { dataFile.println("dados..."); dataFile.close(); }
      
      // 3. ATUALIZAR HARDWARE VISUAL
      updateDisplay();
      updateShiftLight(0); // Placeholder: Passar RPM lido do carro

      break;

    case STATE_SYNC_OTA:
      // 1. MANTER SERVIÇOS DE REDE RODANDO
      ArduinoOTA.handle();
      server.handleClient();
      
      // 2. SINALIZAR MODO
      // Exemplo: O display mostra "SYNC MODE" e o IP para acessar via celular.
      break;
  }
}
