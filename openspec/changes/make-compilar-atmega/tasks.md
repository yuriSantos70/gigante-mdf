## 1. Preparar o Makefile

- [ ] 1.1 Adicionar as variáveis `BUILD_ATMEGA = build/atmega` e `SIZE = avr-size`, junto das variáveis já existentes `MCU`, `F_CPU`, `CC`, `OBJCOPY` e `CFLAGS`, sem duplicar nenhuma delas
- [ ] 1.2 Declarar os alvos novos em `.PHONY`: `compilar`, `compilar-teste`, `verificar`, `limpar-tudo`
- [ ] 1.3 Conferir que `build/` já está no `.gitignore`, para os intermediários não aparecerem como arquivos não rastreados

## 2. Alvos de compilação do ATmega

- [ ] 2.1 Criar o alvo `compilar`: cria `build/atmega/`, compila `firmware/atmega/src/gigantes_atmega.c` para `build/atmega/gigantes_atmega.elf` e converte para `firmware/atmega/src/gigantes_atmega.hex` com `avr-objcopy -O ihex -R .eeprom`
- [ ] 2.2 Criar o alvo `compilar-teste`: o mesmo para `firmware/atmega/testes/teste_hardware.c`, gerando `firmware/atmega/testes/teste_hardware.hex`
- [ ] 2.3 Garantir que os dois alvos sejam `.PHONY` e chamem o compilador na receita, sem depender do `.hex` como arquivo — é isso que elimina o `Nada a ser feito`
- [ ] 2.4 Fazer `all` e `teste` apontarem para `compilar` e `compilar-teste`, para não invalidar o que `docs/gravacao-atmega.md` já documenta

## 3. Relatório de tamanho

- [ ] 3.1 Acrescentar `$(SIZE) -C --mcu=$(MCU)` ao final das receitas de `compilar` e `compilar-teste`, usando o `.elf` do diretório de compilação
- [ ] 3.2 Rodar `make compilar` e conferir que a saída traz `Program:` e `Data:` com o percentual cheio
- [ ] 3.3 Conferir que o valor relatado bate com o já medido: 1634 bytes de flash e 33 de RAM para o firmware do robô, 1390 e 11 para o teste

## 4. Alvo de verificação

- [ ] 4.1 Criar o alvo `verificar`: compila os dois fontes com `$(CFLAGS) -Werror`, para `/dev/null` ou para o diretório de compilação, sem gerar `.hex`
- [ ] 4.2 Rodar `make verificar` e confirmar que passa com os fontes atuais, que hoje compilam sem nenhum aviso
- [ ] 4.3 Confirmar que o alvo falha de propósito: introduzir temporariamente uma variável não usada em um dos fontes, rodar, ver o código de saída diferente de zero, e desfazer

## 5. Limpeza

- [ ] 5.1 Ajustar `limpar` para remover `build/atmega/` e os `.elf`, mantendo `firmware/atmega/src/gigantes_atmega.hex` e o `build/esp01` que ele já apaga
- [ ] 5.2 Criar `limpar-tudo`: faz o que `limpar` faz e remove também o `.hex` do robô
- [ ] 5.3 Rodar `make limpar` e conferir que o `.hex` do robô sobreviveu; rodar `make limpar-tudo` e conferir que foi removido; rodar `make compilar` e conferir que ele volta

## 6. Ajuda e documentação

- [ ] 6.1 Atualizar o alvo `help`/`ajuda` com uma linha para `compilar`, `compilar-teste`, `verificar` e `limpar-tudo`, mantendo a ordem de uso e o formato das linhas existentes
- [ ] 6.2 Atualizar o cabeçalho de comentários do Makefile, onde está a ordem `assinatura → gravar → fuses`, para mencionar a compilação antes
- [ ] 6.3 Registrar a mudança em `docs/log.md`, com a causa do `Nada a ser feito` e os tamanhos medidos
- [ ] 6.4 Anotar, para o README pendente, que quem clonar o repositório precisa rodar `make compilar` antes de gravar ou simular, porque `*.hex` está no `.gitignore`

## 7. Não regressão

- [ ] 7.1 Rodar `make esp-compilar` e confirmar que continua compilando com a FQBN completa, sem mudança de comportamento
- [ ] 7.2 Rodar `make assinatura` e confirmar que o erro é o mesmo de antes, de hardware, e não de Makefile
- [ ] 7.3 Conferir que `gravar`, `gravar-teste` e `fuses` continuam usando `PORTA` e o mesmo caminho de `.hex`
- [ ] 7.4 Conferir que `firmware/atmega/src/gigantes_atmega.hex` não mudou de lugar, para a simulação do SimulIDE e os alvos de gravação continuarem achando o arquivo
