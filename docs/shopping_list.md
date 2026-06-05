# Lista de Compras: Projeto Fox Datalogger

Esta é a relação de módulos de hardware necessários para concretizar as duas trilhas de teste e a arquitetura final do seu projeto.

## 1. Módulo Conversor OBD2 K-Line para TTL (Trilha B - Essencial)
Para testarmos a conexão via cabo direto com latência zero usando o protocolo ISO 9141-2 (K-Line), eliminando completamente o delay do Bluetooth.
- **Busca Recomendada no AliExpress:** [Resultados para K-Line to TTL UART](https://pt.aliexpress.com/w/wholesale-k-line-to-ttl-uart.html?spm=a2g0o.productlist.search.0)
- **Dica de Compra:** Fique atento para comprar o módulo que recebe 12V do lado do carro e entrega Nível Lógico 3.3V (ou 5V) no RX/TX que vai para o ESP32. Alguns módulos prontos baseados no `L9637D` ou `MC33290` já fazem isso de fábrica.

## 2. Microcontroladores (Arquitetura Dual-MCU)
- **1x ESP32 Principal (Ex: NodeMCU ESP-WROOM-32):** Responsável por todo o fluxo de dados, gravação no SD Card e atualização do Display gráfico.
- **1x ESP32-C3 (Escravo / "Placa de Vídeo"):** Responsável puramente pela animação do Shift Light. Ficará ouvindo a porta Serial.

## 3. Interfaces Visuais e Armazenamento
- **Display IPS Circular 1.28":** Resolução 240x240, driver **GC9A01** e interface **4W-SPI**. Esta é a melhor escolha absoluta para recriar contagiros e mostradores estilo automotivos esportivos.
- **Fita de LED WS2812B (NeoPixel):** Para montar o Shift Gear (pode ser uma fita de alta densidade como a de 144 LEDs/metro) na parte superior do painel ou atrás do volante.
- **Módulo Leitor de Cartão SD (MicroSD SPI):** Para gravação do log em formato `.csv` *(Você mencionou que já possui este módulo)*.

## 4. Componentes Genéricos
- Fios jumpers ou cabos multivias soldados (crucial para evitar desconexão por vibração do carro).
- Interruptor tipo "Alavanca" (Toggle Switch) ou Push-Button com trava mecânica para forçar o sistema a entrar em Modo SYNC/Garagem nas primeiras versões do projeto.
