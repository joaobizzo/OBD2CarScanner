#include <Arduino.h>
#include <BluetoothSerial.h>

BluetoothSerial SerialBT;

// ----------------------------------------------------
// NOME DO SEU ADAPTADOR BLUETOOTH (Verifique no celular)
// ----------------------------------------------------
// Geralmente é "OBDII". Se não funcionar, e você souber o MAC,
// troque pelo MAC (ex: uint8_t address[6] = {0x00, 0x11, ...}; )
String nome_ELM327 = "OBDII"; 

unsigned long lastRequest = 0;
int pidState = 0; // 0 para RPM, 1 para Velocidade

// Função auxiliar para enviar comandos com o \r exigido pelo ELM327
void sendOBDCommand(const char* command) {
  Serial.print("Enviando: ");
  Serial.println(command);
  SerialBT.print(command);
  SerialBT.print("\r"); // Carriage Return é obrigatório para o ELM327 entender o fim do comando
}

void setup() {
  // Inicia a comunicação com o Cabo USB (seu Notebook)
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n\n--- Teste em Campo: ESP32 <-> ELM327 Bluetooth ---");

  // Inicia o Bluetooth no ESP32 configurado como MASTER (true)
  SerialBT.begin("ESP32_Scanner", true); 
  Serial.println("Bluetooth Iniciado. Procurando o ELM327 na rede...");
  Serial.println("DICA: A ignição do carro precisa estar virada para o ELM327 ligar!");
  
  // Tenta conectar. Isso pode demorar até 10 segundos.
  bool connected = SerialBT.connect(nome_ELM327);
  
  if(connected) {
    Serial.println("✅ Conectado com sucesso ao ELM327!");
    
    // ----------------------------------------------------
    // INICIALIZAÇÃO DO PROTOCOLO ELM327 E ISO 9141-2
    // ----------------------------------------------------
    delay(1000);
    sendOBDCommand("ATZ");   // Reset do hardware do ELM
    delay(1500);
    sendOBDCommand("ATE0");  // Desliga o ECO (Evita que ele repita o que escrevemos)
    delay(500);
    sendOBDCommand("ATL0");  // Linefeeds off (Limpa o buffer visual)
    delay(500);
    sendOBDCommand("ATSP5"); // Força o Protocolo 5 (ISO 9141-2) - Opcional, mas agiliza a conexão no Fox
    delay(1500);
    
    Serial.println("✅ Inicialização AT concluída. Começando leitura de dados reais...\n");
  } else {
    Serial.println("❌ Falha ao conectar.");
    Serial.println("Possíveis causas: Nome do adaptador diferente de 'OBDII', carro desligado, ou outro dispositivo (celular) já está conectado ao ELM327.");
  }
}

void loop() {
  if (!SerialBT.connected()) {
    // Se não estiver conectado, não faz nada no loop
    return;
  }

  // 1. LER DADOS DO ELM327 E IMPRIMIR NA TELA DO NOTEBOOK
  while (SerialBT.available()) {
    char c = SerialBT.read();
    
    if (c == '>') {
      // O caractere '>' é o prompt do ELM indicando que ele processou 
      // o comando e está livre para receber a próxima pergunta.
      Serial.print(" [PRONTO]\n");
    } else if (c != '\r' && c != '\n' && c != ' ') {
      // Imprime o caractere cru no Serial Monitor (Removi espaços e quebras para ficar limpo)
      Serial.print(c); 
    }
  }

  // 2. SOLICITAR PIDs CONTINUAMENTE
  // Usa timer não bloqueante para perguntar a cada 1.5 segundos
  // Nota: Deixamos 1.5s no teste para você conseguir ler a tela do notebook com calma.
  if (millis() - lastRequest > 1500) {
    lastRequest = millis();
    
    Serial.println(); // Pula linha para organização visual
    if (pidState == 0) {
      sendOBDCommand("010C"); // Pergunta o RPM
      pidState = 1;
    } else {
      sendOBDCommand("010D"); // Pergunta a Velocidade
      pidState = 0;
    }
  }
}
