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
# ESP-01 (ESP8266) - usa a Arduino IDE 1.8 pela linha de comando
#  1. make esp-preparar (so uma vez): instala o pacote ESP8266 na Arduino IDE.
#  2. Troque a senha em config_wifi.h. A gravacao recusa a senha de exemplo.
#  3. Ponha o ESP-01 em um adaptador USB com regulador de 3,3 V, em modo de gravacao
#     (GPIO0 no GND ao ligar). NAO use o 5 V direto no ESP-01.
#  4. make esp-gravar (porta padrao /dev/ttyUSB0; outra: PORTA_ESP=/dev/ttyUSB1).
#  5. Volte o adaptador para o modo normal (GPIO0 solto) e religue o ESP-01.

PORTA   ?= /dev/ttyUSB0
MCU      = atmega328p
F_CPU    = 16000000UL

CC       = avr-gcc
OBJCOPY  = avr-objcopy
CFLAGS   = -mmcu=$(MCU) -DF_CPU=$(F_CPU) -std=c11 -Os -Wall -Wextra

AVRDUDE  = avrdude -c stk500v1 -P $(PORTA) -b 19200 -p m328p

FIRMWARE = firmware/atmega/src/gigantes_atmega
TESTE    = firmware/atmega/testes/teste_hardware

# ESP-01
PORTA_ESP ?= /dev/ttyUSB0
ARDUINO    = arduino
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

# Fuses: cristal externo de 16 MHz, sem dividir por 8 e BOD em 2,7 V
LFUSE    = 0xFF
HFUSE    = 0xD9
EFUSE    = 0xFD

.PHONY: all teste assinatura ler-fuses gravar gravar-teste fuses limpar help ajuda esp-preparar esp-compilar esp-senha esp-gravar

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
	@if [ -d "$(HOME)/.arduino15/packages/esp8266" ]; then \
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
	@echo "  make fuses        Grava os fuses de 16 MHz (so com o cristal soldado)"
	@echo "  make limpar       Apaga os arquivos gerados (.elf e .hex do teste)"
	@echo "  make help         Mostra esta ajuda (ou: make ajuda)"
	@echo ""
	@echo "Ordem: make assinatura -> make gravar -> make fuses"
	@echo "Outra porta: make gravar PORTA=/dev/ttyACM0"
	@echo "Ligacoes: Uno D10->pino 1, D11->17, D12->18, D13->19, GND->GND. Sem o 5 V do Uno."
	@echo ""
	@echo "ESP-01 (porta: $(PORTA_ESP))"
	@echo "  make esp-preparar Instala o pacote ESP8266 na Arduino IDE (so uma vez)"
	@echo "  make esp-compilar Compila o codigo do ESP-01 sem gravar"
	@echo "  make esp-gravar   Compila e grava o ESP-01 (recusa a senha de exemplo)"
	@echo ""
	@echo "ESP-01: adaptador USB com 3,3 V, GPIO0 no GND ao ligar para gravar."
	@echo "Depois solte o GPIO0 e religue. Outra porta: make esp-gravar PORTA_ESP=/dev/ttyUSB1"

ajuda: help
