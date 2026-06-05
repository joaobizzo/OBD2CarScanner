# Arquitetura e Plano de Viabilidade: Datalogger OBD2 com ESP32

## Objetivo

Desenvolver a arquitetura base de hardware e software para um datalogger OBD2 automotivo utilizando um ESP32. O sistema deve interagir com um adaptador OBD2 (via Bluetooth ELM327 ou cabo direto), **gravar logs continuamente em um Cartão SD**, gerenciar periféricos (Display IPS Circular 1.28" GC9A01 via SPI) e enviar dados ao ESP32-C3 (Shift Light), além de permitir downloads dos logs e atualizações de firmware (OTA) via Wi-Fi.

> [!IMPORTANT]
> **Revisão de Arquitetura Necessária**
> A coexistência de Bluetooth Clássico e Wi-Fi no ESP32 consome muita RAM e compartilha o mesmo rádio de 2.4GHz. Tentar operar ambos ao mesmo tempo enquanto se grava na Flash e envia dados de temporização crítica para a fita WS2812B fatalmente resultará em perda de pacotes e corrupção de dados. A solução proposta é uma **Máquina de Estados Mutuamente Exclusiva**, detalhada abaixo. Aguardo sua aprovação sobre este modelo operacional.

## 1. Gerenciamento de Recursos e Máquina de Estados

### Nova Abordagem: Arquitetura Dual-MCU (ESP32 + ESP32-C3)
Sim, usar um segundo ESP (como o ESP32-C3) **mitiga completamente o gargalo de recursos e o risco de interrupção**. O controle de fitas WS2812B exige temporização rigorosa em microssegundos. Descarregar essa tarefa para um MCU dedicado garante estabilidade máxima para o Datalogger.

- **MCU Principal (ESP32 Clássico):** Fica 100% focado nas conexões de rede, processamento dos pacotes OBD2, **escrita no Cartão SD** e atualização do Display.
- **MCU Escravo (ESP32-C3):** Fica dedicado puramente à estética do Shift Light. Roda bibliotecas pesadas de animação (FastLED) sem se preocupar em travar tarefas de rede.
- **Interface de Comunicação (UART):** Os dois microcontroladores conversam via UART (Hardware Serial). O ESP32 principal envia pacotes ultraleves como `RPM:3500\n`, e o ESP32-C3 processa isso e ajusta as cores dos LEDs fluidamente.

### Máquina de Estados (Mutuamente Exclusiva)
Para garantir estabilidade máxima e evitar contenção no rádio RF do ESP32:
1. **`STATE_DRIVING` (Modo Viagem):** 
   - Bluetooth ON (conectado ao ELM327).
   - Wi-Fi OFF.
   - Leituras de PID, gravação no Cartão SD, atualização do Display e envio de dados para o Shift Light.
2. **`STATE_SYNC_OTA` (Modo Garagem/Sincronização):**
   - Bluetooth OFF.
   - Wi-Fi ON (Access Point).
   - Servidor Web ativo para download de `.csv` e Arduino OTA ativo para receber novo `.bin`.
   - Display exibe "SYNC MODE - IP: 192.168.4.1". LEDs apagados ou em animação suave (ex: "respiração" azul).
- *Transição entre Estados:* A princípio, será feita através de um **interruptor físico** no painel. Futuramente, será implementada uma lógica automática baseada na telemetria (ex: carro desligado com RPM 0 ou sem leitura, e carro ligado mas estacionado com RPM ~900 e velocidade 0 por mais de 10s).

## 1.5. Trilhas de Teste de Latência: Bluetooth vs. Cabo Direto

Para garantir um Shift Light de alta responsividade (baixo delay), o desenvolvimento será separado em duas trilhas para análise comparativa de performance. A arquitetura Dual-MCU e o Display serão mantidos independentemente da escolha.

### Trilha A: Conexão Wireless (ELM327 Bluetooth)
- **Como funciona:** O ESP32 pareia com um ELM327 comercial via Bluetooth Clássico.
- **Foco do Teste:** Avaliar a latência induzida pela pilha Bluetooth. A taxa de PIDs por segundo pode não ser rápida o suficiente para um Shift Light de precisão milissegundo.

### Trilha B: Conexão Cabeada (Hardwired)
O objetivo é eliminar a latência do rádio, ligando o ESP32 fisicamente à porta OBD2 do Fox.

> [!CAUTION]
> **O mistério do MCP2515: Por que sua tentativa falhou?**
> O módulo MCP2515 é um controlador de rede **CAN Bus** (protocolo ISO 15765-4, Pinos 6 e 14 do OBD2). O **VW Fox 2007** não expõe os dados do motor no OBD2 via CAN; ele utiliza o protocolo **ISO 9141-2 (K-Line)**, que opera em 12 Volts através do Pino 7. O MCP2515 fisicamente não consegue enxergar a linha K, são tecnologias elétricas incompatíveis. Você não errou no código, o hardware era incompatível com o Fox!

**Soluções para a Trilha B:**
- **Opção 1 (Root/Mão na massa): Transceptor K-Line -> UART.** Em vez do MCP2515, você precisa de um chip/módulo **L9637D**, **MC33290** ou "K-Line to TTL/UART". Ele converte os 12V do Pino 7 do carro para o nível lógico de 3.3V do ESP32. Você conectará esse módulo no `TX1/RX1` (UART) do ESP32 e fará a inicialização (5 baud init) via software.
- **Opção 2 (Mais fácil): Modificar um ELM327 USB.** O ESP32 WROOM padrão não tem *USB Host* para ler um cabo USB comercial diretamente. A saída genial aqui é: compre um adaptador ELM327 USB (com fio). Abra a carcaça dele, identifique o chip ELM interno (ou seu clone) comunicando-se com o chip USB (CH340/FTDI). Você ignora o conector USB e solda fios direto nos pinos TX/RX do chip ELM, ligando-os à UART do ESP32. Isso te dá toda a facilidade dos comandos AT do ELM327, mas com **latência zero** (cabo direto na UART a 38400 baud)!

## 2. Reserva de Pinos e Prevenção de Conflitos

O ESP32 possui *strapping pins* críticos (GPIOs 0, 2, 5, 12 e 15) que definem o modo de inicialização do chip. Se o display ou LEDs interferirem nestes pinos no momento do *power-on*, o painel simplesmente não ligará no carro.

### Mapeamento Recomendado de GPIOs:
> [!TIP]
> **Dica de Design:** Se for usar um display colorido de alta taxa de atualização, recomendo fortemente o **SPI (ST7789)** ao invés de I2C. Displays I2C são lentos e podem gargalar a thread principal.

* **Display I2C (Se usar SSD1306):**
  * **SDA:** GPIO 21 (Padrão e 100% seguro)
  * **SCL:** GPIO 22 (Padrão e 100% seguro)
* **Módulo Cartão SD e Display GC9A01 SPI (Compartilhando o mesmo barramento VSPI):**
  A grande sacada aqui é que o Cartão SD e o Display SPI (GC9A01) podem compartilhar os pinos de dados, economizando GPIOs valiosos do ESP32.
  * **MOSI (Dados do ESP para o SD/Display):** GPIO 23
  * **MISO (Dados do SD para o ESP):** GPIO 19 (O display GC9A01 não usa MISO, só o SD usa).
  * **SCLK (Clock):** GPIO 18
  * **CS (Chip Select do Display GC9A01):** GPIO 4 (Seguro)
  * **DC e RST do Display:** GPIO 16 e GPIO 17
  * **CS (Chip Select do Cartão SD):** GPIO 27 (Pino seguro)
* **Comunicação com ESP32-C3 (UART2 no ESP32 Principal):**
  * **TX2 (Envia dados para o C3):** GPIO 33.
  * **RX2 (Opcional, recebe status do C3):** GPIO 32.
* **Pinagem no ESP32-C3 (Escravo):**
  * **RX:** Qualquer pino UART livre (ex: GPIO 20 ou GPIO 3).
  * **DATA IN (WS2812B):** Qualquer pino seguro de saída (ex: GPIO 8).
* **Botão de Modo Sincronização / Gatilho:**
  * **BTN:** GPIO 34 ou 35 (Estes pinos são "Input Only", perfeitos para botões. Precisam de resistor externo pull-down/pull-up no circuito).

## 3. Estrutura Base do Código (Boilerplate)

O código inicial (boilerplate) foi criado no seu workspace no arquivo `OBD2CarProject.ino`. Ele contém a máquina de estados, o modo AP com OTA, um servidor web funcional (básico) para o futuro download de logs, e a inicialização Bluetooth. 

### Modificações Propostas
#### [NEW] [OBD2CarProject.ino](file:///home/joaobizzo/Documents/code/OBD2CarProject/OBD2CarProject.ino)
O esqueleto em C++/Arduino que gerencia a transição segura entre Bluetooth e Wi-Fi OTA.

## Decisões Finalizadas
- **Display Escolhido:** Display IPS Circular 1.28" (240x240) com driver **GC9A01** (Interface 4W-SPI). O boilerplate usará a biblioteca TFT_eSPI para alta performance gráfica de ponteiros.
- **Trilha B (Cabo):** Utilizaremos um conversor K-Line para TTL/UART.
- **Gatilho de Modo Sincronização:** Interruptor físico nas versões iniciais, evoluindo para detecção via software (Idling prolongado ou Motor Desligado).

## Plano de Verificação
- Compilar o código `OBD2CarProject.ino` na IDE do Arduino para o ESP32.
- Acessar o ESP32 via Wi-Fi no modo AP e abrir `http://192.168.4.1/` no navegador para verificar se a página web responde.
- Fazer um teste de envio de código via OTA.
- Validar se o Bluetooth liga após a transição de estado sem causar *kernel panic*.
