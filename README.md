# SmartDrive — Sistema Embarcado de Monitoramento e Telemetria Veicular

Sistema embarcado desenvolvido na placa **STM32 NUCLEO-L476RG** para monitoramento de condução em tempo real, combinando aquisição multissensorial, máquina de estados finitos (FSM) para detecção de eventos críticos, interface visual dupla (OLED + Matriz de LEDs 8×8) e telemetria estruturada em CSV via serial.

---

## Arquitetura de Firmware

O firmware segue uma arquitetura modular em camadas sobre a **STM32 HAL**, separando a camada de drivers de periféricos, a lógica de decisão (FSM) e o escalonamento não bloqueante no laço principal (`main.c`):

* **Camada de Drivers (`Core/Inc` & `Core/Src`):**
  * `pcf8591.c/.h` — Leitura ADC 8 bits via `I2C1` (`0x48`), simulando pedal do acelerador/velocidade em bancada (`CH3`).
  * `l3g4200d.c/.h` — Driver do giroscópio 3 eixos via `I2C1` (`0x69`) com validação de `WHO_AM_I` (`0xD3`) e conversão para graus por segundo (`dps`).
  * `ssd1315.c/.h` — Driver do display OLED via `I2C1` (`0x3C`) com suporte a 3 telas navegáveis.
  * `gps_nmea.c/.h` — Recepção assíncrona via interrupção (`HAL_UART_Receive_IT` na `USART1`) e parser NMEA (`$GPRMC` / `$GNRMC`) para extração de *fix*, coordenadas, horário UTC e velocidade.
  * `max7219.c/.h` — Controle por *bit-banging* via GPIO para exibição de ícones de alerta na matriz de LEDs 8×8 (`1088AS`).
* **Camada de Aplicação (`smartdrive_fsm.c/.h`):**
  * **Máquina de Estados Finitos (FSM)** com 4 estados (`NORMAL`, `EXCESSO`, `MANOBRA` e `CRITICO`), priorização de severidade, contador de ocorrências e tempo de retenção (*hold time*) de **2000 ms**.
* **Escalonamento (`main.c`):**
  * Laço principal não bloqueante baseado em `HAL_GetTick()`: processa sentenças NMEA continuamente, faz leitura do botão `B1` (`PC13`) com *debounce* de **200 ms** e executa o ciclo de sensores, FSM, telemetria CSV e atualização visual a cada **250 ms**.

---

## Mapa de Hardware e Pinagem (NUCLEO-L476RG)

| Periférico | Interface / Endereço | Pinos na NUCLEO-L476RG | Função |
| :--- | :--- | :--- | :--- |
| **PCF8591** (ADC) | `I2C1` (`0x48`) | `PB6` (SCL), `PB7` (SDA) | Leitura do acelerador simulado (`CH3`) |
| **L3G4200D** (Giroscópio) | `I2C1` (`0x69`) | `PB6` (SCL), `PB7
` (SDA) | Detecção de curvas/manobras bruscas (`X, Y, Z`) |
| **OLED SSD1315** | `I2C1` (`0x3C`) | `PB6` (SCL), `PB7` (SDA) | Exibição de 3 telas de telemetria local |
| **GPS NEO-6M** | `USART1` (9600 bps, IT) | `PA9` (TX), `PA10` (RX) | Recepção NMEA (`$GPRMC`) em segundo plano |
| **Matriz 1088AS (MAX7219)** | GPIO (*Bit-banging*) | `PB5`/`D4` (DIN), `PB4`/`D5` (CS), `PB10`/`D6` (CLK) | Painel de ícones de alerta (`✓`, `!`, `↱`, `X`) |
| **Telemetria PC (ST-Link)** | `USART2` (115200 bps) | `PA2` (TX), `PA3` (RX) | Envio contínuo de logs em formato CSV |
| **LED de Status (`LD2`)** | GPIO Output | `PA5` | Apagado (`NORMAL`), fixo (`EXCESSO`/`MANOBRA`), piscando (`CRITICO`) |
| **Botão de Usuário (`B1`)** | GPIO Input (*active-low*) | `PC13` | Alternância entre as 3 telas do OLED |

---

## Máquina de Estados (FSM) e Alertas

| Estado | Condição de Disparo | LED `LD2` | Matriz MAX7219 |
| :--- | :--- | :--- | :--- |
| **`NORMAL`** | Acelerador < 80% e \|Giroscópio\| < 100 dps | Apagado | `✓` |
| **`EXCESSO`** | Acelerador ≥ 80% | Aceso fixo | `!` |
| **`MANOBRA`** | Qualquer eixo (X, Y ou Z) ≥ 100 dps | Aceso fixo | `↱` |
| **`CRITICO`** | `EXCESSO` + `MANOBRA` simultâneos | Piscando | `X` piscando |

---

## Formato da Telemetria Serial (CSV)

Configuração da porta: **115200 bps, 8N1** (`USART2`).

    time_ms,state,alerts,accel_pct,mv_ch3,gx_dps,gy_dps,gz_dps,gps_fix,gps_rx
    250,NORMAL,0,20,672,0,0,0,0,1
    500,EXCESSO,1,85,2805,2,-1,0,0,1
