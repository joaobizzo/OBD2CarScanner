#include <Arduino.h>
#include <SPI.h>
#include <SD.h>

#define SD_CS_PIN 27

// O ESP32 utiliza por padrão os seguintes pinos para o VSPI:
// MOSI -> GPIO 23
// MISO -> GPIO 19
// SCK  -> GPIO 18

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n\n--- Iniciando Teste de Hardware: Cartão SD ---");

  // Tenta montar o Cartão SD
  if (!SD.begin(SD_CS_PIN)) {
    Serial.println("❌ ERRO: Falha ao montar o Cartão SD.");
    Serial.println("Verifique as seguintes conexões na sua protoboard:");
    Serial.println("   Módulo SD MOSI -> ESP32 Pino 23");
    Serial.println("   Módulo SD MISO -> ESP32 Pino 19");
    Serial.println("   Módulo SD SCK  -> ESP32 Pino 18");
    Serial.println("   Módulo SD CS   -> ESP32 Pino 27");
    Serial.println("   Módulo SD VCC  -> 3.3V ou 5V (depende do seu módulo)");
    Serial.println("   Módulo SD GND  -> GND");
    return;
  }
  
  Serial.println("✅ Cartão SD montado com sucesso!");

  uint8_t cardType = SD.cardType();
  if(cardType == CARD_NONE){
    Serial.println("❌ Nenhum cartão inserido no módulo.");
    return;
  }

  // Criação/Abertura do arquivo de teste
  Serial.println("\nCriando arquivo /datalogger_test.csv...");
  File file = SD.open("/datalogger_test.csv", FILE_WRITE);
  
  if (!file) {
    Serial.println("❌ ERRO: Falha ao abrir o arquivo para escrita.");
    return;
  }

  Serial.println("Escrevendo cabeçalho e dados falsos...");
  file.println("Time,RPM,Speed,EngineLoad");
  file.println("12:00:01,800,0,15%");
  file.println("12:00:02,1200,10,25%");
  file.println("12:00:03,2500,30,45%");
  
  // O flush/close é crítico para salvar o arquivo no disco fisicamente
  file.close(); 
  Serial.println("✅ Escrita concluída com sucesso.");

  // Lendo o arquivo de volta para comprovar que gravou fisicamente
  Serial.println("\nLendo o arquivo gravado no SD:");
  Serial.println("----------------------------------------");
  file = SD.open("/datalogger_test.csv");
  if (file) {
    while (file.available()) {
      Serial.write(file.read());
    }
    file.close();
    Serial.println("----------------------------------------");
    Serial.println("✅ Teste Finalizado! Módulo SD funcional.");
  } else {
    Serial.println("❌ ERRO: Falha ao reabrir o arquivo para leitura.");
  }
}

void loop() {
  // O teste roda apenas uma vez no setup
}
