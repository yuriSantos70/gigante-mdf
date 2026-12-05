## Why

O `make all` do ATmega não compila nada. O `.hex` versionado em
`firmware/atmega/src/` tem a mesma data do `.c`, e o encadeamento de regras do
make trata o `.elf` como arquivo intermediário: com o alvo final já tão novo
quanto o fonte, o avr-gcc nunca é chamado e a resposta é
`make: Nada a ser feito para 'all'`. Pior, o `make limpar` preserva esse `.hex`
de propósito, então não existe caminho pelo make que force a recompilação.

O lado do ESP tem o `make esp-compilar`, que compila e relata o tamanho sem
gravar. O ATmega não tem equivalente. O efeito prático é que o grupo não tem
como provar, por um comando, que o firmware do robô compila a partir do fonte
publicado — e isso é exigência de entrega, com a M3 em 05/12/2026.

A compilação em si está sã: os dois fontes compilam com `-Wall -Wextra` sem
nenhum aviso, e o `.hex` do repositório corresponde ao `.c` (1634 bytes).
O que falta é o Makefile expor isso.

## What Changes

- Novo alvo **`compilar`**: compila o firmware do ATmega a partir do fonte,
  sempre, sem depender de data de arquivo, e termina mostrando o tamanho.
- Novo alvo **`compilar-teste`**: o mesmo para `firmware/atmega/testes/`.
- **Relatório de tamanho** com `avr-size`, em flash e RAM, com o percentual dos
  32 KB de flash e dos 2 KB de RAM, no mesmo espírito do que o core do ESP8266
  já imprime.
- Os objetos de compilação do AVR passam a sair em **`build/atmega/`**, e não
  ao lado do fonte. O `.hex` de gravação continua em
  `firmware/atmega/src/gigantes_atmega.hex`, porque a simulação do SimulIDE e
  os alvos de gravação apontam para lá.
- **`limpar`** passa a apagar `build/atmega/` e os `.elf`; o `.hex` do robô
  continua preservado, e quem quiser removê-lo usa o novo **`limpar-tudo`**.
- Novo alvo **`verificar`**: compila os dois fontes com os avisos tratados como
  erro (`-Werror`), para servir de porta de qualidade antes de entregar.
- `make ajuda` atualizada com os alvos novos.
- Nenhuma linha de firmware muda.

## Capabilities

### New Capabilities
- `compilacao-firmware`: compilar, verificar e medir o firmware do projeto a
  partir do fonte, por um único comando e de forma reproduzível, tanto para o
  ATmega328P quanto para o ESP-01, sem depender de artefato versionado nem de
  data de arquivo.

### Modified Capabilities

Nenhuma. O diretório `openspec/specs/` está vazio: não há especificação
anterior cujos requisitos mudem.

## Impact

- **`Makefile`**: alvos do ATmega, `limpar`, `help`/`ajuda`. Os alvos de
  gravação (`assinatura`, `gravar`, `gravar-teste`, `fuses`) e os do ESP
  (`esp-preparar`, `esp-compilar`, `esp-senha`, `esp-gravar`) continuam com o
  mesmo nome e o mesmo comportamento.
- **`.gitignore`**: incluir `build/`, que hoje aparece como pasta não
  rastreada depois de qualquer compilação do ESP.
- **Caminhos preservados**: `firmware/atmega/src/gigantes_atmega.hex` não muda
  de lugar. `sim/gigantes_atmega.sim1` carrega o `.hex` por caminho, e os
  alvos `gravar` e `gravar-teste` também.
- **Ferramentas**: `avr-gcc`, `avr-objcopy` e `avr-size`, todos já instalados.
  O `avr-size` passa a ser requisito dos alvos novos.
- **Nenhum impacto em hardware.** Isso não resolve a gravação do ATmega, que
  está travada por falta de oscilador e é assunto separado, registrado em
  `docs/log.md`.
