# Gigantes de MDF {#mainpage}

Documentação do código do robô Gigantes de MDF, gerada com o Doxygen a partir
dos comentários dos arquivos-fonte.

## Visão geral

O robô tem dois microcontroladores:

| Placa      | Arquivo                                     | Função                                              |
|------------|---------------------------------------------|-----------------------------------------------------|
| ATmega328P | `firmware/atmega/src/gigantes_atmega.c`     | Motores, laser, receptor (LDR), vidas e botão       |
| ATmega328P | `firmware/atmega/testes/teste_hardware.c`   | Teste da placa, um periférico por vez               |
| ESP-01     | `firmware/esp8266/gigantes_esp01/gigantes_esp01.ino` | Rede Wi-Fi própria e página de controle    |
| ESP-01     | `firmware/esp8266/gigantes_esp01/config_wifi.exemplo.h` | Modelo do nome, senha e canal da rede   |
| Android    | `control/src/screens/Controle.jsx`          | Tela do app de controle (React + Capacitor)         |
| Android    | `control/src/hooks/useControle.js`          | Repetição dos comandos e parada de segurança        |
| Android    | `control/src/services/esp.js`               | Envio HTTP dos comandos ao ESP-01                   |

```
App Android ou página do ESP-01
            |
Celular/PC  --Wi-Fi (HTTP)-->  ESP-01  --serial 38400 8N1-->  ATmega328P  -->  L293D, laser, LEDs
                                                                  ^
                                                                  LDR, botão
```

Há duas formas de controlar o robô: o **app Android** (`control/`) ou a
**página** que o próprio ESP-01 serve em `http://192.168.4.1`. As duas mandam
os mesmos comandos.

## Comunicação app → ESP-01

O app manda `GET http://192.168.4.1/cmd?c=<comando>`, com `W`, `A`, `S`, `D`
ou `X`, e espera a resposta `204`. Ele repete o comando atual a cada 150 ms,
um pedido por vez, com 400 ms de limite para conectar e para ler. Se um pedido
falha, as setas ficam desabilitadas até o ESP-01 responder de novo. O app para
o robô quando perde o foco ou vai para segundo plano.

A resposta `204` só confirma que o ESP-01 recebeu o comando: não há
confirmação do ATmega. Como montar e instalar o app: veja o README do controle
Android em Páginas relacionadas.

## Comunicação ESP-01 → ATmega

A serial só vai do ESP-01 para o ATmega (o TX do ATmega fica desligado).
Cada comando é um quadro de 3 bytes:

| Byte | Valor                 | Uso                                      |
|------|-----------------------|------------------------------------------|
| 1    | `0xAA`                | Início do quadro                         |
| 2    | `W`, `A`, `S`, `D`, `X` | Frente, esquerda, ré, direita, parar   |
| 3    | complemento do byte 2 | Conferência: byte 2 XOR byte 3 = `0xFF`  |

O ESP-01 repete o comando a cada 100 ms. Se o ATmega fica 500 ms sem um quadro
válido, ele para os motores.

## Máquina de estados do robô

\dot
digraph estados {
  rankdir=LR;
  bgcolor="transparent";
  node [shape=box, style="rounded,filled", fillcolor="#E3D9B8", color="#4B5320", penwidth=1.5, fontcolor="#23261A", fontname="Helvetica", fontsize=10];
  edge [color="#4B5320", fontcolor="#4B5320", fontname="Helvetica", fontsize=9];
  NORMAL    [label="ESTADO_NORMAL\ncontrole e receptor ativos"];
  GIRANDO   [label="ESTADO_GIRANDO\ngiro de 180 graus"];
  PARADO    [label="ESTADO_PARADO\nmotores e receptor desativados"];
  ELIMINADO [label="ESTADO_ELIMINADO\nsem vidas", fillcolor="#4B5320", fontcolor="#F1E9CF"];
  NORMAL    -> GIRANDO   [label="laser atingiu o LDR"];
  GIRANDO   -> PARADO    [label="TEMPO_GIRO_MS\n(ainda tem vidas)"];
  GIRANDO   -> ELIMINADO [label="TEMPO_GIRO_MS\n(0 vidas)"];
  PARADO    -> NORMAL    [label="TEMPO_PARADO_MS"];
  ELIMINADO -> NORMAL    [label="botão"];
}
\enddot

O botão restaura as 3 vidas em qualquer estado.

## Gerar esta documentação

```
make docs
```

A saída fica em `build/doxygen/html/index.html`. O `config_wifi.h` (senha real)
fica fora da documentação; as macros do Wi-Fi estão documentadas no modelo
`config_wifi.exemplo.h`.

O guia de gravação do ATmega (`docs/gravacao-atmega.md`) e o README do app de
controle (`control/README.md`) também entram na documentação, em Páginas
relacionadas.
