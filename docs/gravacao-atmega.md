# Gravar o ATmega328P usando um Arduino Uno como gravador (ISP)

Guia do projeto Gigantes de MDF. O ATmega328P-PU fica soldado na placa do robô;
o Uno serve apenas de gravador. A placa continua sendo alimentada pela bateria
dela, nunca pelo Uno.

Ordem de tudo: **preparar o Uno -> ligar os 5 fios -> ler a assinatura -> gravar
o firmware -> gravar os fuses**. Não pule a assinatura e não antecipe os fuses.

---

## 1. O que é a assinatura

A assinatura são 3 bytes gravados de fábrica dentro do chip, que dizem qual
modelo ele é. No ATmega328P valem `0x1E 95 0F`.

O comando `make assinatura` roda o avrdude sem nenhuma operação de leitura ou
escrita de memória: ele só conecta, lê esses 3 bytes e sai. É o teste de ligação
do ISP. Se a assinatura sai certa, o caminho RESET/MOSI/MISO/SCK/GND e a
alimentação do chip estão bons, e aí sim vale tentar gravar. Se não sai, gravar
não vai funcionar — o problema é fio, solda ou alimentação.

---

## 2. Preparar o Uno (uma vez só)

O Uno precisa ter o sketch **ArduinoISP** gravado nele. Sem isso não existe
ninguém falando o protocolo STK500v1, e o avrdude responde `not in sync`.

Pela interface da Arduino IDE: `Arquivo > Exemplos > 11.ArduinoISP > ArduinoISP`,
placa "Arduino Uno", e grave.

Pela linha de comando:

```bash
mkdir -p ~/Arduino/ArduinoISP
cp /usr/share/doc/arduino/examples/11.ArduinoISP/ArduinoISP/ArduinoISP.ino ~/Arduino/ArduinoISP/
arduino --upload --board arduino:avr:uno --port /dev/ttyUSB0 \
        --pref "build.extra_flags=-DDECIMAL_DIG=17" \
        ~/Arduino/ArduinoISP/ArduinoISP.ino
```

### O erro do DECIMAL_DIG

O core AVR do pacote `arduino` da distro é antigo e não compila com o avr-gcc
novo. O erro aparece assim:

```
WString.cpp:29:47: error: 'DECIMAL_DIG' was not declared in this scope
```

Não é problema do seu código: quebra em qualquer sketch AVR, porque o core é
sempre compilado junto. O contorno é a flag `-DDECIMAL_DIG=17` mostrada acima.
Isso só afeta compilação para AVR; o core do ESP8266 tem o `WString` dele e não
sofre disso.

---

## 3. Descobrir a porta serial

```bash
ls /dev/ttyACM* /dev/ttyUSB*
```

| O que aparece | O que é | Comando |
|---|---|---|
| `/dev/ttyACM0` | Uno original (USB nativo) | `make assinatura` |
| `/dev/ttyUSB0` | clone com CH340 | `make assinatura PORTA=/dev/ttyUSB0` |
| nada | Uno não conectado, cabo só de carga ou porta USB morta | trocar cabo e porta |

Dois atalhos de diagnóstico:

- `lsusb` tem que listar o conversor (Arduino, CH340, FTDI ou CP210x).
- Seu usuário precisa estar no grupo `dialout`. Confira com `id -nG`.

Para saber se o **Uno** está vivo, sem envolver a placa do robô, leia o chip do
próprio Uno pelo bootloader dele:

```bash
avrdude -c arduino -P /dev/ttyUSB0 -b 115200 -p m328p
```

Saindo `device signature = 0x1e950f`, o cabo, a porta e o conversor estão todos
bons — o que falta é o ArduinoISP ou as ligações até a placa.

---

## 4. As ligações

Cinco fios. O ATmega328P-PU é DIP-28: com o chanfro para cima, o pino 1 é o de
cima à esquerda, a numeração desce pela esquerda até o 14 e sobe pela direita do
15 ao 28.

| Uno | Sinal | ATmega328P |
|---|---|---|
| D10 | RESET | pino 1 |
| D11 | MOSI | pino 17 |
| D12 | MISO | pino 18 |
| D13 | SCK | pino 19 |
| GND | GND | pino 8 (e confira o 22) |

**Não ligue o 5 V do Uno.** Ele brigaria com o 7805 da placa. A placa é
alimentada pela bateria de 12 V dela.

```
        ATmega328P-PU (DIP-28), chanfro para cima
                  +---U---+
   RESET  pino 1 -|1    28|
                  |2    27|
                  |3    26|
                  |4    25|
                  |5    24|
                  |6    23|
     VCC  pino 7 -|7    22|- pino 22  GND
     GND  pino 8 -|8    21|
                  |9    20|- pino 20  AVCC (5 V)
                  |10   19|- pino 19  SCK   <- D13
                  |11   18|- pino 18  MISO  <- D12
                  |12   17|- pino 17  MOSI  <- D11
                  |13   16|
                  |14   15|
                  +-------+
```

Como prender os fios, já que a placa não tem header ISP: solde 5 fios finos nos
pads dos pinos 1, 17, 18, 19 e em um ponto de GND, ou use garra de teste nas
pernas do CI. Não tente enfiar jumper no socket com o CI encaixado.

---

## 4.1 Alternativa: gravar na protoboard

Dá para tirar o ATmega da placa e gravar na protoboard. Vale a pena por dois
motivos: isola o problema (se a assinatura sai na protoboard, o chip está bom e
o defeito está na placa) e evita mexer em solda.

O edital proíbe protoboard **no robô** — a placa do robô tem que ser fabricada.
Usar protoboard como bancada de gravação é outra coisa. Confirme com o professor
junto com as outras perguntas da lista.

Antes de tirar o chip:

- Confira que ele está em socket. Se estiver soldado direto na placa, não tente
  tirar.
- Desligue a bateria.
- Levante o CI alternando os dois lados, com uma chave de fenda fina. Pino torto
  entorta fácil e trinca.

Na protoboard muda uma coisa importante: agora o **5 V do Uno é usado**, porque
não existe mais o 7805 alimentando o chip.

| Uno | ATmega |
|---|---|
| 5V | pino 7 (VCC) e pino 20 (AVCC) |
| GND | pino 8 e pino 22 |
| D10 | pino 1 (RESET) |
| D11 | pino 17 (MOSI) |
| D12 | pino 18 (MISO) |
| D13 | pino 19 (SCK) |

Mais dois componentes:

- Resistor de 10 kΩ do pino 1 (RESET) para o 5 V.
- Capacitor de 100 nF entre o pino 7 e o GND, o mais perto possível do CI.

### Cristal: depende do que você vai gravar

O ATmega de fábrica roda no oscilador interno. Para **ler a assinatura e gravar
o firmware** você não precisa de cristal na protoboard.

Os **fuses** são outra história. O `lfuse 0xFF` manda o chip usar clock externo;
no instante seguinte ele fica mudo se não houver cristal. Escolha um caminho:

- **Com cristal na protoboard:** 16 MHz entre os pinos 9 e 10, com um capacitor
  de 22 pF de cada um desses pinos para o GND. Aí você grava firmware e fuses na
  protoboard e devolve o chip pronto para a placa.
- **Sem cristal na protoboard:** grave só o firmware e deixe os fuses para
  depois, com o chip de volta na placa (que já tem o cristal soldado) e o GND da
  placa corrigido.

Ao recolocar o chip na placa, confira a posição do chanfro antes de pressionar.
---

## 5. Passo a passo da gravação

1. Desligue a bateria da placa.
2. **Tire o L293D do socket.** No nosso circuito o pino 17 (MOSI) é o mesmo PB3
   que vai para o 2A do L293D. Com o L293D encaixado, ele carrega a linha e o
   SPI não fecha.
3. Ligue os 5 fios da tabela acima. Sem o 5 V do Uno.
4. Religue a bateria. Meça 5 V no pino 7 (VCC) e no pino 20 (AVCC) antes de
   seguir.
5. Plugue o Uno no USB.
6. Leia a assinatura. Tem que sair `0x1e950f`:

   ```bash
   make assinatura PORTA=/dev/ttyUSB0
   ```

7. Grave o firmware:

   ```bash
   make gravar PORTA=/dev/ttyUSB0
   ```

8. Só depois que a assinatura saiu limpa, grave os fuses do cristal de 16 MHz:

   ```bash
   make fuses PORTA=/dev/ttyUSB0
   ```

   `lfuse 0xFF`, `hfuse 0xD9`, `efuse 0xFD`. **Só faça isso com o cristal de
   16 MHz e os dois capacitores já soldados.** Esses fuses mandam o chip usar
   clock externo; sem o cristal funcionando ele fica mudo e só volta a responder
   se você injetar um clock externo no pino 9.

9. Recoloque o L293D e tire os fios do ISP antes de rodar o robô.

---

## 6. Tabela de erros

| Mensagem | Significado | O que fazer |
|---|---|---|
| `cannot open port /dev/ttyACM0: No such file or directory` | o avrdude nem achou a porta; não chegou no chip | plugue o Uno, veja `ls /dev/ttyACM* /dev/ttyUSB*` e passe `PORTA=` |
| `not in sync: resp=0x00` (10 tentativas) | a porta abriu mas o Uno não fala STK500v1 | grave o ArduinoISP no Uno; se persistir, capacitor de 10 µF entre RESET e GND **do Uno**, positivo no RESET |
| `device signature = 0xffffff` | o programador funciona, o alvo não respondeu: MISO ficou sempre alto | 1) alimentação do ATmega (5 V nos pinos 7 e 20); 2) GND comum entre Uno e placa; 3) D11/D12 trocados |
| `device signature = 0x000000` | MISO sempre baixo | curto na linha de MISO, ou chip em curto/invertido no socket |
| assinatura certa mas `verification error` | gravou e conferiu diferente | alimentação instável, fio comprido demais, ou fuse de clock errado |

Permissão de porta quase nunca é o motivo se você já está no grupo `dialout`.

---

## 7. Específico da nossa placa

- **GND em 4 ilhas.** O KiCad deixou o GND dividido em 4 ilhas e a placa física
  tem 3 jumpers que não estão no projeto. Antes de gravar, confira continuidade
  do GND do Uno até os pinos 8 e 22 do ATmega. Essa é a causa mais provável de
  `0xffffff` aqui.
- **Enables do L293D.** Os pinos 1 e 9 do L293D precisam ir para +5 V. Não
  atrapalha a gravação, mas sem isso os motores não giram.
- **D1 e D2 não devem ser soldados.**
- **ESP-01 nunca direto no J1.** O J1 tem 5 V e isso queima o ESP-01. Use
  adaptador com regulador de 3,3 V: J1.1 = GND, J1.2 = +5 V do adaptador,
  J1.3 = TX do ESP, J1.4 sem ligar.

---

## 8. Calibração depois de gravar

Dois valores do firmware só fecham na bancada:

- `TEMPO_GIRO_MS` (hoje 600) — tempo de giro de 180° no próprio eixo. Depende de
  roda, piso e carga da bateria. Reafira se mudar qualquer um dos três.
- `QUEDA_LASER` (hoje 150) — quanto a leitura do LDR precisa variar para contar
  como tiro recebido. Meça com a iluminação do ringue, não com a da bancada.

Também vale medir cerca de 6 V na saída do LM338T (U3) e ajustar o trimpot R9 se
estiver fora.
