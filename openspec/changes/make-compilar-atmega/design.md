## Context

O Makefile já cobre bem a gravação: `assinatura`, `gravar`, `gravar-teste`,
`fuses`, e o lado do ESP-01 com `esp-compilar` e `esp-gravar`. A compilação do
ATmega é o ponto cego.

Estado atual, medido:

- `make all` responde `Nada a ser feito para 'all'`, mesmo sem nenhum `.elf` no
  disco. A cadeia é `all → %.hex → %.elf → %.c`; o make trata o `.elf` como
  arquivo intermediário e compara a data do alvo final com a do fonte real. Com
  `.hex` e `.c` gravados no mesmo minuto, o avr-gcc nunca roda.
- `make limpar` preserva o `.hex` do robô de propósito, então não existe
  caminho pelo make que force a recompilação.
- Os dois fontes compilam limpos: `avr-gcc -Wall -Wextra` sem nenhum aviso.
  `gigantes_atmega` ocupa 1634 bytes de flash e 33 de RAM; `teste_hardware`,
  1390 e 11. O `.hex` versionado corresponde ao fonte.
- **O `.hex` não está no repositório.** O `.gitignore` tem `*.hex`, e
  `git check-ignore` confirma que `firmware/atmega/src/gigantes_atmega.hex` é
  ignorado. Quem clonar o repositório não tem binário nenhum: compilar deixa de
  ser conveniência e passa a ser o único caminho para gravar ou simular.

Restrições:

- O caminho `firmware/atmega/src/gigantes_atmega.hex` é referenciado pela
  simulação do SimulIDE e pelos alvos de gravação. Não pode mudar de lugar
  nesta alteração.
- O edital proíbe API Arduino e bibliotecas no firmware do ATmega. Nada disso
  muda: a alteração é só no Makefile.
- Entrega M3 em 05/12/2026. A alteração tem que ser pequena e verificável.

## Goals / Non-Goals

**Goals:**

- Um comando que compile o firmware do ATmega do zero, sempre, e que falhe de
  forma visível quando o fonte não compilar.
- Relatório de ocupação de flash e RAM, para a documentação da entrega e para
  perceber estouro antes de gravar.
- Paridade com o lado do ESP: existe `esp-compilar`, passa a existir o
  equivalente do ATmega.
- Um alvo de verificação com aviso tratado como erro, para usar antes de
  entregar.
- Nenhuma quebra nos alvos de gravação nem nos do ESP.

**Non-Goals:**

- Não resolve a gravação do ATmega, travada por falta de oscilador. Isso é
  hardware e está registrado em `docs/log.md`.
- Não mexe em uma linha de firmware.
- Não muda o local do `.hex`.
- Não troca o sistema de build por CMake nem por script próprio. O make basta.
- Não decide se o `.hex` passa a ser versionado; isso fica como pergunta
  aberta.

## Decisions

### Alvo de compilação como receita direta, não como dependência de arquivo

O alvo novo é `.PHONY` e chama o compilador na receita, em vez de depender do
`.hex`. É isso que elimina a lógica de arquivo intermediário do make, que é a
causa raiz do `Nada a ser feito`.

Alternativas consideradas:

- `make -B`: funciona, mas depende de o usuário lembrar da flag, e a
  documentação já publicada diz `make`.
- `touch` no `.c` antes de compilar: altera a data de um arquivo de código para
  resolver um problema de build. Sujo, e confunde o git.
- `.SECONDARY` ou `.PRECIOUS` no `.elf`: muda se o intermediário é apagado, não
  a comparação de datas. Não resolve.
- Apagar o `.hex` no `limpar`: resolveria por efeito colateral, mas tira do
  usuário um arquivo que ele pode querer guardar, e ainda depende de lembrar de
  limpar antes.

`all` e `teste` continuam existindo, como apelidos dos alvos novos, para não
invalidar o que já está escrito em `docs/gravacao-atmega.md`.

### Intermediários em `build/atmega/`

Os `.elf` e `.o` saem para `build/atmega/`, e não ao lado do fonte. O `build/`
já está no `.gitignore` por causa da compilação do ESP, então nada novo aparece
como arquivo não rastreado. O `.hex` final continua em
`firmware/atmega/src/`, porque é de onde a simulação e a gravação o leem.

### Ocupação relatada pelo próprio avr-size

`avr-size -C --mcu=atmega328p` já imprime `Program:` e `Data:` com o percentual
cheio, calculado contra os limites reais do chip. Preferido a calcular
percentual na mão no Makefile, que seria mais uma coisa para manter errada.

### `-Werror` isolado no alvo de verificação

Compilar o dia a dia com `-Werror` trava o trabalho por um aviso irrelevante, e
o avr-gcc muda de comportamento entre versões. Então o `-Werror` fica só no
alvo de verificação, que é o que se roda antes de entregar. Hoje ele passa: os
dois fontes compilam sem avisos.

### Nada de variável nova de porta nem de MCU duplicada

`MCU`, `F_CPU` e `CFLAGS` já existem no Makefile e passam a ser usados também
pelos alvos novos. Sem segunda fonte de verdade.

## Risks / Trade-offs

- **O binário regenerado pode não ser idêntico ao `.hex` que o grupo já gravou**
  → Já conferido: o fonte produz 1634 bytes de flash, o mesmo tamanho do `.hex`
  atual, com as mesmas flags. O risco real é baixo, e some de vez quando o
  `.hex` passar a ser sempre gerado.
- **Quem clonar o repositório não tem `.hex`, porque `*.hex` está ignorado**
  → É exatamente o que esta mudança conserta: um comando gera. Precisa constar
  no README, que ainda está pendente.
- **`avr-size -C` depende de `--mcu` para o percentual**
  → Fixado em `atmega328p`, a partir da variável `MCU` que já existe.
- **Mais alvos no Makefile aumentam a chance de alguém rodar o errado**
  → A ajuda passa a listar todos, em ordem de uso, e os nomes seguem o padrão
  já existente no arquivo.
- **O `-Werror` pode falhar numa máquina com avr-gcc diferente**
  → Fica num alvo opcional; nenhum outro alvo depende dele.

## Migration Plan

1. Alterar o Makefile: alvos novos, `limpar` ajustado, ajuda atualizada.
2. Rodar os alvos novos e conferir que o `.hex` é regerado e que o tamanho
   relatado bate com o que já medimos: 1634 bytes de flash.
3. Conferir que `assinatura`, `gravar`, `gravar-teste`, `fuses`, `esp-compilar`
   e `esp-gravar` continuam com o mesmo comportamento.
4. Registrar em `docs/log.md` e mencionar os comandos no README quando ele for
   escrito.

Reversão: a mudança é um arquivo só. `git checkout -- Makefile` desfaz, e
nenhum artefato gerado é necessário para voltar atrás.

## Open Questions

- **O `.hex` deveria ser versionado?** Hoje `*.hex` está no `.gitignore`. Para
  a simulação do SimulIDE funcionar num clone sem compilar, valeria abrir uma
  exceção para `firmware/atmega/src/gigantes_atmega.hex`. Decisão do grupo.
- **A pasta `hw/` está ignorada inteira.** O `.gitignore` tem `hw/`, então o
  projeto KiCad, o esquemático e os gerbers não estão no GitHub. Isso é
  exigência de entrega e está fora do escopo desta mudança, mas precisa de
  decisão antes da M3.
