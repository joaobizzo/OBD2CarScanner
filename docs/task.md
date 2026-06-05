# Lista de Tarefas: OBD2 Datalogger (Trilha A - Bluetooth)

Abaixo estão as etapas de desenvolvimento para construirmos a primeira versão funcional (Prova de Conceito) do projeto, focada na leitura do ELM327 via Bluetooth, já que os componentes da Trilha B (cabo) ainda serão adquiridos.

## 1. Estrutura e Máquina de Estados
- [ ] Refinar a lógica de debounce do Botão de Sincronização.
- [ ] Implementar e testar o `ArduinoOTA` via Wi-Fi no ESP32.
- [ ] Implementar a rota de WebServer para listar os arquivos do SD Card futuramente.
- [ ] Garantir que o Bluetooth seja desativado completamente (`SerialBT.end()`) ao entrar no modo SYNC.

## 2. Armazenamento (Cartão SD)
- [/] Inicializar o barramento SPI e montar o Cartão SD no pino CS 27.
- [/] Criar função para gerar um novo arquivo de log na inicialização (ex: `log_run_1.csv`).
- [/] Criar função para escrever o cabeçalho CSV (`Time,RPM,Speed,EngineLoad`).
- [/] Criar rotina segura de `append` para não corromper o arquivo se o carro desligar abruptamente (fazer flush periódico).

## 3. Comunicação Bluetooth OBD2 (ELM327)
- [/] Parear e conectar o `BluetoothSerial` ao endereço MAC/Nome do seu adaptador ELM327.
- [/] **Inicialização OBD2:** Enviar sequência de comandos AT (`ATZ`, `ATE0`, `ATL0`, `ATSP5` para forçar ISO 9141-2).
- [/] **Polling:** Criar rotina não-bloqueante (usando `millis()`) para perguntar periodicamente PIDs específicos:
  - `01 0C` (RPM)
  - `01 0D` (Velocidade)
- [ ] **Parser:** Criar função para ler a resposta Hexadecimal da serial Bluetooth e converter matematicamente para os valores reais.

## 4. Comunicação Dual-MCU (ESP32-C3)
- [ ] Inicializar `HardwareSerial` (UART2) nos pinos TX:33 e RX:32.
- [ ] Criar função `sendDataToCopilot(int rpm)` para enviar a string formatada (`RPM:xxxx\n`) pela serial.

## 5. Interface Gráfica (Display GC9A01)
- [ ] Configurar o arquivo `User_Setup.h` da biblioteca `TFT_eSPI` para os pinos escolhidos (MOSI:23, SCK:18, CS:4, DC:16, RST:17).
- [ ] Desenhar o layout estático inicial (Fundo, Aros circulares, Textos de "RPM" e "KM/H").
- [ ] Criar função para atualizar o número de RPM/Velocidade na tela a cada leitura recebida no Parser OBD2.
