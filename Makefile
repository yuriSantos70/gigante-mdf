# Makefile - compilar e gravar o ATmega328P usando um Arduino Uno como gravador (ISP)
#
# ANTES DE GRAVAR
#  1. Grave o exemplo "ArduinoISP" no Uno pela Arduino IDE
#     (Arquivo > Exemplos > 11.ArduinoISP > ArduinoISP).
#  2. Retire o L293D da placa.
#  3. Ligue os fios do Uno nos pinos do ATmega:
#       Uno D10 -> pino 1  (RESET)
#       Uno D11 -> pino 17 (MOSI)
#       Uno D12 -> pino 18 (MISO)
#       Uno D13 -> pino 19 (SCK)
#       Uno GND -> GND da placa
#     NAO ligue o 5 V do Uno. A placa usa a alimentacao dela.
#  4. Se der erro de sincronizacao, ponha um capacitor de 10 uF entre RESET e GND
#     do Uno (o + no RESET), depois de gravar o ArduinoISP.
#
# ORDEM
#   make assinatura   -> le a assinatura. Precisa dar 0x1e950f, sem erros.
#   make gravar       -> compila e grava o firmware do robo.
#   make fuses        -> grava os fuses do cristal de 16 MHz (so uma vez por chip).
#
# Outra porta:  make gravar PORTA=/dev/ttyACM0
# Ajuda:        make help
#
# GRAVAR PELA USB (ATmega com bootloader, encaixado no soquete do Uno)
#   make gravar-serial -> grava pelo bootloader, sem segundo Arduino nem fios.
#   So funciona depois do "Gravar bootloader" da Arduino IDE (placa Arduino Uno).
#   NAO rode make fuses depois: o hfuse 0xD9 desliga o bootloader. Os fuses do
#   "Gravar bootloader" ja ligam o cristal de 16 MHz.
#   make gravar (ISP) apaga o bootloader; depois disso so o ISP grava o chip.
# Documentacao: make docs (Doxygen; abre em build/doxygen/html/index.html)
#
# Ferramentas: tudo vem da Arduino IDE 1.8 instalada pelo snap (a oficial):
# avr-gcc, avr-objcopy e avrdude do ATmega, e a propria IDE para o ESP-01.
#
# ESP-01 (ESP8266) - usa a Arduino IDE 1.8 (snap) pela linha de comando
#  1. make esp-preparar (so uma vez): instala o pacote ESP8266 na Arduino IDE.
#  2. Troque a senha em config_wifi.h. A gravacao recusa a senha de exemplo.
#  3. Ponha o ESP-01 em um adaptador USB com regulador de 3,3 V, em modo de gravacao
#     (GPIO0 no GND ao ligar). NAO use o 5 V direto no ESP-01.
#  4. make esp-gravar (porta padrao /dev/ttyUSB0; outra: PORTA_ESP=/dev/ttyUSB1).
#  5. Volte o adaptador para o modo normal (GPIO0 solto) e religue o ESP-01.

PORTA   ?= /dev/ttyUSB0
MCU      = atmega328p
F_CPU    = 16000000UL

# Ferramentas AVR que vem dentro do snap da Arduino IDE
AVR_DIR ?= /snap/arduino/current/hardware/tools/avr

CC       = $(AVR_DIR)/bin/avr-gcc
OBJCOPY  = $(AVR_DIR)/bin/avr-objcopy
CFLAGS   = -mmcu=$(MCU) -DF_CPU=$(F_CPU) -std=c11 -Os -Wall -Wextra

AVRDUDE  = $(AVR_DIR)/bin/avrdude -C $(AVR_DIR)/etc/avrdude.conf -c stk500v1 -P $(PORTA) -b 19200 -p m328p

# Pelo bootloader (optiboot) do Uno, pela USB. -D: nao apaga o chip inteiro,
# o bootloader apaga pagina por pagina e se preserva.
AVRDUDE_SERIAL = $(AVR_DIR)/bin/avrdude -C $(AVR_DIR)/etc/avrdude.conf -c arduino -P $(PORTA) -b 115200 -p m328p -D

FIRMWARE = firmware/atmega/src/gigantes_atmega
TESTE    = firmware/atmega/testes/teste_hardware

# ESP-01
PORTA_ESP ?= /dev/ttyUSB0
ARDUINO    = /snap/bin/arduino
# Pasta de configuracao da IDE do snap (o snap nao usa ~/.arduino15)
ARDUINO15  = $(HOME)/snap/arduino/current/.arduino15
ESP_URL    = https://arduino.esp8266.com/stable/package_esp8266com_index.json
# FQBN completa: a IDE 1.8 por linha de comando nao aplica os valores padrao
# dos menus da placa, e sem eles o core 3.x nao acha o lwip.
ESP_PLACA  = esp8266:esp8266:generic:xtal=80,vt=flash,exception=disabled,stacksmash=disabled,ssl=all,mmu=3232,non32xfer=fast,ResetMethod=nodemcu,CrystalFreq=26,FlashFreq=40,FlashMode=dout,eesz=1M64,led=2,sdk=nonosdk_190703,ip=lm2f,dbg=Disabled,lvl=None____,wipe=none,baud=115200
# Sem o nivel de aviso, o arduino-builder zera compiler.warning_flags e o gcc
# recebe o literal -cppflags.
ESP_PREFS  = --pref "compiler.warning_level=none"
ESP_INO    = firmware/esp8266/gigantes_esp01/gigantes_esp01.ino
ESP_CONFIG = firmware/esp8266/gigantes_esp01/config_wifi.h
ESP_BUILD  = build/esp01

# Documentacao (Doxygen). Sem o Graphviz: make docs DOT=NO
DOXYGEN    = doxygen
DOCS_DIR   = build/doxygen
DOT       ?= YES

# Fuses: cristal externo de 16 MHz, sem dividir por 8 e BOD em 2,7 V
LFUSE    = 0xFF
HFUSE    = 0xD9
EFUSE    = 0xFD

.PHONY: all teste assinatura ler-fuses gravar gravar-teste gravar-serial fuses limpar help ajuda esp-preparar esp-compilar esp-senha esp-gravar docs docs-limpar

## Compila o firmware do robo (.hex)
all: $(FIRMWARE).hex

## Compila o teste de hardware (.hex)
teste: $(TESTE).hex

%.elf: %.c
	$(CC) $(CFLAGS) $< -o $@

%.hex: %.elf
	$(OBJCOPY) -O ihex -R .eeprom $< $@

## Le a assinatura do ATmega para conferir as ligacoes
assinatura:
	$(AVRDUDE)

## Le os fuses atuais
ler-fuses:
	$(AVRDUDE) -U lfuse:r:-:h -U hfuse:r:-:h -U efuse:r:-:h

## Grava o firmware do robo
gravar: $(FIRMWARE).hex
	$(AVRDUDE) -U flash:w:$<:i

## Grava o teste de hardware
gravar-teste: $(TESTE).hex
	$(AVRDUDE) -U flash:w:$<:i

## Grava o firmware do robo pela USB, pelo bootloader (ATmega no soquete do Uno)
gravar-serial: $(FIRMWARE).hex
	$(AVRDUDE_SERIAL) -U flash:w:$<:i

## Grava os fuses de 16 MHz. Precisa do cristal e de C2/C3 soldados.
## Sem o cristal, o ATmega para de responder ate receber um clock externo.
fuses:
	$(AVRDUDE) -U lfuse:w:$(LFUSE):m -U hfuse:w:$(HFUSE):m -U efuse:w:$(EFUSE):m

## Apaga os arquivos gerados na compilacao (o .hex do robo fica)
limpar:
	rm -f $(FIRMWARE).elf $(TESTE).elf $(TESTE).hex
	rm -rf "$(CURDIR)/$(ESP_BUILD)"

## Instala o pacote ESP8266 na Arduino IDE (so uma vez)
esp-preparar:
	@if [ -d "$(ARDUINO15)/packages/esp8266" ]; then \
		echo "Pacote ESP8266 ja instalado. Nada a fazer."; \
	else \
		$(ARDUINO) --pref "boardsmanager.additional.urls=$(ESP_URL)" --save-prefs --install-boards esp8266:esp8266; \
	fi

## Compila o codigo do ESP-01 (confere erros sem gravar)
esp-compilar:
	mkdir -p "$(CURDIR)/$(ESP_BUILD)"
	$(ARDUINO) --verify --board "$(ESP_PLACA)" $(ESP_PREFS) --pref "build.path=$(CURDIR)/$(ESP_BUILD)" "$(CURDIR)/$(ESP_INO)"

## Confere se a senha do Wi-Fi foi trocada
esp-senha:
	@if grep -q '"trocar-esta-senha"' $(ESP_CONFIG); then \
		echo "ERRO: troque WIFI_SENHA em $(ESP_CONFIG) antes de gravar (minimo de 8 caracteres)."; \
		echo "Nao faca commit da senha real: o repositorio e publico."; \
		exit 1; \
	fi

## Compila e grava o ESP-01
esp-gravar: esp-senha
	mkdir -p "$(CURDIR)/$(ESP_BUILD)"
	$(ARDUINO) --upload --board "$(ESP_PLACA)" --port $(PORTA_ESP) $(ESP_PREFS) --pref "build.path=$(CURDIR)/$(ESP_BUILD)" "$(CURDIR)/$(ESP_INO)"

## Gera a documentacao do codigo com o Doxygen
docs:
	@command -v $(DOXYGEN) >/dev/null || { echo "ERRO: instale o Doxygen: sudo apt install doxygen graphviz"; exit 1; }
	( cat Doxyfile; echo "HAVE_DOT = $(DOT)" ) | $(DOXYGEN) -
	@echo "Documentacao gerada: $(DOCS_DIR)/html/index.html"

## Apaga a documentacao gerada
docs-limpar:
	rm -rf "$(CURDIR)/$(DOCS_DIR)"

## Mostra os comandos
help:
	@echo "Gravacao do ATmega328P com Arduino Uno (ArduinoISP). Porta: $(PORTA)"
	@echo ""
	@echo "  make              Compila o firmware do robo (.hex)"
	@echo "  make teste        Compila o teste de hardware (.hex)"
	@echo "  make assinatura   Le a assinatura (precisa dar 0x1e950f)"
	@echo "  make ler-fuses    Le os fuses atuais"
	@echo "  make gravar       Compila e grava o firmware do robo"
	@echo "  make gravar-teste Compila e grava o teste de hardware"
	@echo "  make gravar-serial Grava pela USB, pelo bootloader (ATmega no soquete do Uno)"
	@echo "  make fuses        Grava os fuses de 16 MHz (so com o cristal soldado)"
	@echo "  make limpar       Apaga os arquivos gerados (.elf e .hex do teste)"
	@echo "  make help         Mostra esta ajuda (ou: make ajuda)"
	@echo ""
	@echo "Ordem: make assinatura -> make gravar -> make fuses"
	@echo "Outra porta: make gravar PORTA=/dev/ttyACM0"
	@echo "Ligacoes: Uno D10->pino 1, D11->17, D12->18, D13->19, GND->GND. Sem o 5 V do Uno."
	@echo "gravar-serial: so com bootloader gravado; nao rode make fuses depois (desliga o bootloader)."
	@echo ""
	@echo "ESP-01 (porta: $(PORTA_ESP))"
	@echo "  make esp-preparar Instala o pacote ESP8266 na Arduino IDE (so uma vez)"
	@echo "  make esp-compilar Compila o codigo do ESP-01 sem gravar"
	@echo "  make esp-gravar   Compila e grava o ESP-01 (recusa a senha de exemplo)"
	@echo ""
	@echo "ESP-01: adaptador USB com 3,3 V, GPIO0 no GND ao ligar para gravar."
	@echo "Depois solte o GPIO0 e religue. Outra porta: make esp-gravar PORTA_ESP=/dev/ttyUSB1"
	@echo ""
	@echo "Documentacao (Doxygen)"
	@echo "  make docs         Gera a documentacao em $(DOCS_DIR)/html/index.html"
	@echo "  make docs-limpar  Apaga a documentacao gerada"
	@echo "Sem o Graphviz instalado: make docs DOT=NO"

ajuda: help
