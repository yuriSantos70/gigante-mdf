# Log do projeto

Registro do que foi concluído, com a evidência de cada conclusão e o que ficou
pendente. Entradas mais recentes no topo.

---

## 2026-12-04

### ESP-01 gravado — CONCLUÍDO

O firmware do ESP-01 foi compilado com o core ESP8266 real e gravado no módulo.

Evidência da saída do esptool:

```
Chip is ESP8266EX
Crystal is 26MHz
MAC: 98:f4:ab:f5:bd:77
Auto-detected Flash size: 1MB
Wrote 306000 bytes (222053 compressed) at 0x00000000 in 19.5 seconds
Hash of data verified.
```

Ocupação: RAM 28540/80192 (35%), IRAM 59855/65536 (91%), flash 272244/1048576 (25%).
A IRAM a 91% deixa pouca folga: acrescentar código ao ESP pode estourar.

A flash detectada de 1 MB confirma que `eesz=1M64` no Makefile está correto.

Falta: soltar o GPIO0, religar e confirmar que a rede Wi-Fi sobe e que a página
responde em `192.168.4.1`.

### Compilação do ESP destravada — CONCLUÍDO

`make esp-compilar` e `make esp-gravar` estavam quebrados por dois motivos
somados, ambos corrigidos no Makefile:

1. **FQBN incompleta.** A Arduino IDE 1.8 por linha de comando não aplica os
   valores padrão dos menus da placa. Sem a opção de lwIP, o core 3.x não acha
   o `lwip/init.h`. O Makefile agora passa a FQBN inteira, com `ip=lm2f`.
2. **Nível de aviso ausente.** O core define
   `compiler.warning_flags=@{runtime.platform.path}/tools/warnings/none`, um
   arquivo de resposta do gcc. O `arduino-builder` zera essa propriedade quando
   o nível não é informado, e o gcc recebia o literal `-cppflags`. O Makefile
   agora passa `--pref compiler.warning_level=none`.

Core instalado: esp8266 3.1.2.

### `make esp-preparar` idempotente — CONCLUÍDO

O alvo saía com erro 255 quando o pacote já estava instalado
(`java.lang.Exception: Platform is already installed!`). Agora ele testa a
existência de `~/.arduino15/packages/esp8266` antes de tentar instalar.

### `config_wifi.h` protegido — PARCIAL

O repositório é público e o arquivo guarda a senha da rede do robô.

- Criado `firmware/esp8266/gigantes_esp01/config_wifi.exemplo.h`, que é o
  arquivo a ser versionado, com a senha de exemplo.
- O caminho do `config_wifi.h` foi adicionado ao `.gitignore`.
- O que está no `origin/develop` tem a senha **de exemplo**. Nada vazou.

Pendente: o `config_wifi.h` já está rastreado pelo git, e `.gitignore` não tem
efeito sobre arquivo rastreado. Falta rodar, uma vez:

```bash
git rm --cached firmware/esp8266/gigantes_esp01/config_wifi.h
```

---

## 2026-12-03 e 12-02

### ATmega328P não grava — EM ABERTO

Causa identificada, correção pendente de peça.

O que está provado funcionando:

- Cadeia USB: `/dev/ttyUSB0`, conversor CH340 `1a86:7523`, usuário no grupo
  `dialout`.
- Gravador: o avrdude leu `device signature = 0x1e950f` do chip do **próprio
  Uno** pela mesma porta.
- Ferramentas: `avr-gcc`, `avr-objcopy` e `avrdude` instalados.
- Firmware: `gigantes_atmega.hex` válido — 104 registros, 1634 bytes de flash
  (5% dos 32 KB), sem erro de checksum, com registro de fim de arquivo.

O que não funciona, e o que cada sintoma significou:

| Onde | Resposta | Significado |
|---|---|---|
| Na placa do robô | `0xffffff` | MISO sempre alto: ninguém respondeu |
| Na protoboard | `0x000000` | MISO sempre baixo, ou o chip nunca entrou em modo de programação |

**Causa:** o fuse do chip está em cristal externo (`lfuse 0xFF`, *Low Power
Crystal Oscillator* 8–16 MHz). Nesse estado o ATmega não funciona nem responde
ao ISP sem um oscilador nos pinos 9 e 10, e a protoboard não tem cristal.

Tentativa de contorno, sem sucesso: o Uno foi preparado para gerar 8 MHz no D9
(cópia do sketch em `~/Arduino/ArduinoISP_clock/`, com o LED de batimento
movido do D9 para o D6 porque o `analogWrite` dele usava o mesmo Timer1). O
clock foi confirmado com multímetro — cerca de 2,5 V no D9, que é a média de
uma onda quadrada — e o chip continuou em `0x000000`. Explicação provável: no
modo *Low Power Crystal* o XTAL1 é a entrada de um amplificador analógico, e o
datasheet não prevê excitá-lo por sinal externo. A próxima tentativa sem peça
nova é acoplar o clock por um capacitor de 100 nF em série.

Caminhos que resolvem:

1. Cristal de 8 a 16 MHz entre os pinos 9 e 10, com 22 pF de cada um para o
   GND. Ressonador cerâmico de três pernas dispensa os capacitores.
2. Voltar o chip para a placa do robô, que já tem cristal soldado, e conferir
   lá: solda do cristal e dos dois capacitores, continuidade do GND até os
   pinos 8 e 22, 5 V nos pinos 7 e 20, e o L293D fora do soquete.

### ArduinoISP gravado no Uno — CONCLUÍDO

O erro inicial era `not in sync: resp=0x00`: o Uno não tinha o sketch
ArduinoISP. Gravado por linha de comando, 4402 bytes.

Para isso foi necessário contornar um defeito do pacote `arduino` da distro: o
core AVR 1.8.19 não compila com o avr-gcc atual
(`error: 'DECIMAL_DIG' was not declared in this scope`, em `WString.cpp`). O
contorno é compilar com `--pref "build.extra_flags=-DDECIMAL_DIG=17"`. Isso
afeta qualquer sketch AVR, porque o core é sempre compilado junto; não afeta o
ESP8266, que tem o `WString` próprio.

### Porta padrão do Makefile — CONCLUÍDO

`PORTA` era `/dev/ttyACM0`, que só existe em Uno original. O Uno do projeto é
clone com CH340 e aparece em `/dev/ttyUSB0`. O padrão foi trocado, e
`PORTA=/dev/ttyACM0` continua funcionando como argumento.

### Repositório reorganizado — CONCLUÍDO

- `hw/kicad/` — os quatro arquivos do KiCad, `sym-lib-table`, `fp-lib-table` e
  `LM338T/` no mesmo nível, porque as tabelas apontam para
  `${KIPRJMOD}/LM338T/...`.
- `hw/gerbers/` — antes `gerbers 02.12.2026`; a data já está no nome de cada
  arquivo.
- Removidas `control/` e `firmware/atmega/inc/`, pastas vazias da estrutura
  antiga. O controle hoje é a página servida pelo ESP, e o firmware do ATmega é
  um único `.c`.

### Documentação de gravação — CONCLUÍDO

`docs/gravacao-atmega.md`: o que é a assinatura, preparar o Uno, achar a porta,
as ligações na placa e na protoboard, passo a passo, tabela de erros, as manhas
da nossa placa e a calibração.

---

## Pendências

- [ ] Gravar o ATmega: depende de cristal na protoboard ou da placa corrigida.
- [ ] Confirmar a rede Wi-Fi do ESP-01 e a página em `192.168.4.1`.
- [ ] `git rm --cached` do `config_wifi.h`.
- [ ] Corrigir na placa: GND em 4 ilhas, enables (pinos 1 e 9) do L293D em
      +5 V, D1 e D2 não soldados.
- [ ] Calibrar `TEMPO_GIRO_MS` (hoje 600) e `QUEDA_LASER` (hoje 150).
- [ ] Medir ~6 V na saída do LM338T (U3) e ajustar o trimpot R9.
- [ ] Perguntar ao professor, por escrito, sobre `ESP8266WiFi`/`ESP8266WebServer`
      e sobre o uso de IA. Guardar as respostas em `docs/aprovacoes/`.
- [ ] README na página principal e documentação Doxygen.
