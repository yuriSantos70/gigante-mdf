# Gigantes de MDF

Firmware e documentação do robô **Gigantes de MDF**: um robô de combate a laser
controlado pelo celular via Wi-Fi. Cada robô tem 3 vidas; quando o laser do
adversário atinge o receptor (LDR), ele gira 180°, perde uma vida e fica parado
por alguns segundos.

O robô usa dois microcontroladores:

```
Celular/PC  --Wi-Fi (HTTP)-->  ESP-01  --serial 38400 8N1-->  ATmega328P  -->  L293D, laser, LEDs
                                                                  ^
                                                                  LDR, botão
```

- **ESP-01 (ESP8266):** cria uma rede Wi-Fi própria e serve a página de controle
  em `http://192.168.4.1`. Repassa os comandos ao ATmega pela serial.
- **ATmega328P (16 MHz):** controla os motores (PWM no L293D), o laser, o
  receptor, os LEDs de vida e o botão que restaura as vidas. Escrito só com
  registradores, sem a API do Arduino.

## Estrutura

| Caminho | Conteúdo |
|---|---|
| `firmware/atmega/src/gigantes_atmega.c` | Firmware do robô (ATmega328P) |
| `firmware/atmega/testes/teste_hardware.c` | Teste da placa, um periférico por vez |
| `firmware/esp8266/gigantes_esp01/` | Firmware do ESP-01 e o modelo `config_wifi.exemplo.h` |
| `sim/gigantes_atmega.sim1` | Circuito para simular o ATmega no SimulIDE |
| `docs/gravacao-atmega.md` | Guia de gravação do ATmega pela linha de comando (`make`) |
| `docs/gravacao-atmega-ide.pdf` | Passo a passo de gravação pela Arduino IDE, usando outro Arduino como gravador |
| `docs/mainpage.md` | Página inicial da documentação Doxygen (protocolo serial, máquina de estados) |
| `docs/log.md` | Registro do que foi concluído e do que está pendente |
| `Makefile` | Compilação, gravação e documentação |
| `Doxyfile`, `vercel.json` | Geração e publicação da documentação |

## Requisitos

- **Arduino IDE 1.8 instalada pelo snap** (`sudo snap install arduino`). O
  Makefile usa o avr-gcc e o avrdude que vêm dentro dela e a própria IDE para o
  ESP-01.
- Seu usuário no grupo `dialout`, para acessar a porta serial (`id -nG`).
- **Um Arduino com o sketch ArduinoISP** para gravar o ATmega
  (`Arquivo > Exemplos > 11.ArduinoISP > ArduinoISP`).
- Para o ESP-01: adaptador USB com regulador de 3,3 V.
- Para a documentação: `doxygen` e `graphviz`.

## Comandos

`make help` lista todos. Os principais:

| Comando | O que faz |
|---|---|
| `make` | Compila o firmware do ATmega (`.hex`) |
| `make teste` | Compila o teste de hardware |
| `make assinatura` | Lê a assinatura do ATmega (precisa dar `0x1e950f`); confere as ligações |
| `make gravar` | Compila e grava o firmware do robô |
| `make gravar-teste` | Compila e grava o teste de hardware |
| `make fuses` | Grava os fuses do cristal de 16 MHz (só com o cristal soldado) |
| `make esp-preparar` | Instala o pacote ESP8266 na IDE (uma vez só) |
| `make esp-compilar` | Compila o código do ESP-01 sem gravar |
| `make esp-gravar` | Compila e grava o ESP-01 |
| `make docs` | Gera a documentação em `build/doxygen/html/index.html` |

A porta padrão é `/dev/ttyUSB0`. Para outra: `make gravar PORTA=/dev/ttyACM0`
ou `make esp-gravar PORTA_ESP=/dev/ttyUSB1`.

## Gravar o ATmega

O ATmega328P é gravado pelo ISP, usando um Arduino com ArduinoISP como
gravador. Ordem: **assinatura → firmware → fuses**.

```bash
make assinatura
make gravar
make fuses      # só uma vez por chip, com o cristal de 16 MHz soldado
```

Ligações (Arduino → ATmega): D10 → pino 1 (RESET), D11 → pino 17 (MOSI),
D12 → pino 18 (MISO), D13 → pino 19 (SCK), GND → GND. **Não ligue o 5 V do
Arduino**: a placa usa a bateria dela. **Tire o L293D** antes de gravar.

Detalhes, diagnóstico de erros e calibração: [`docs/gravacao-atmega.md`](docs/gravacao-atmega.md).
Para gravar pela Arduino IDE: [`docs/gravacao-atmega-ide.pdf`](docs/gravacao-atmega-ide.pdf).

## Gravar o ESP-01

1. Copie `config_wifi.exemplo.h` para `config_wifi.h` na mesma pasta e troque a
   senha (mínimo de 8 caracteres). A gravação recusa a senha de exemplo.
2. Ponha o ESP-01 no adaptador de 3,3 V em modo de gravação (GPIO0 no GND ao
   ligar).
3. `make esp-gravar`
4. Solte o GPIO0, religue o ESP-01 e conecte-se à rede dele: o nome e a senha
   são os de `WIFI_NOME` e `WIFI_SENHA` no seu `config_wifi.h`. A página de
   controle fica em `http://192.168.4.1`.

A rede aceita **um aparelho por vez**. Se o celular disser que a senha está
incorreta, desconecte os outros aparelhos e use "Esquecer rede" antes de
tentar de novo.

## Controle

Na página `http://192.168.4.1`, o robô anda **enquanto o botão ou a tecla
estiver pressionado** e para ao soltar.

| Botão | Teclado | Movimento |
|---|---|---|
| ▲ | `W` ou ↑ | Frente |
| ◀ | `A` ou ← | Esquerda (gira no próprio eixo) |
| ▼ | `S` ou ↓ | Ré |
| ▶ | `D` ou → | Direita (gira no próprio eixo) |

Os LEDs mostram as vidas e apagam do LED3 para o LED1 a cada acerto. O botão
restaura as 3 vidas. Se o ATmega fica 500 ms sem receber comando, ele para os
motores.

## Documentação

```bash
make docs
```

A documentação do código é gerada com o Doxygen a partir dos comentários dos
fontes e publicada automaticamente (GitHub Pages a cada push no `main`, e
Vercel).

## Cuidados

- **Nunca faça commit do `config_wifi.h`**: ele guarda a senha real e o
  repositório é público. Ele já está no `.gitignore`.
- **ESP-01 é 3,3 V.** Nunca ligue direto nos 5 V do conector J1.
- **Fuses só com o cristal funcionando.** Sem o cristal, o ATmega para de
  responder depois do `make fuses`.
