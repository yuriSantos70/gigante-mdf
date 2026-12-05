## ADDED Requirements

### Requirement: Compilação do ATmega a partir do fonte

O Makefile SHALL oferecer um alvo que compile o firmware do ATmega328P a partir
do `.c`, em toda invocação, sem depender da data de nenhum arquivo e sem
depender de artefato versionado.

#### Scenario: O .hex versionado está atualizado
- **WHEN** o usuário roda o alvo de compilação com `firmware/atmega/src/gigantes_atmega.hex` já presente e com data igual ou mais nova que a do `.c`
- **THEN** o avr-gcc é invocado de novo, o `.hex` é regerado e a saída não é `Nada a ser feito`

#### Scenario: O fonte tem erro de compilação
- **WHEN** o usuário roda o alvo de compilação e o `.c` contém erro
- **THEN** a mensagem do compilador é exibida e o make termina com código de saída diferente de zero

#### Scenario: O teste de hardware tem alvo próprio
- **WHEN** o usuário roda o alvo de compilação do teste
- **THEN** `firmware/atmega/testes/teste_hardware.c` é compilado e seu `.hex` é gerado, sem recompilar o firmware do robô

### Requirement: Relatório de tamanho

Ao terminar uma compilação do ATmega, o Makefile SHALL relatar a ocupação de
memória do binário, em bytes e em percentual dos limites do ATmega328P, que são
32768 bytes de flash e 2048 bytes de RAM.

#### Scenario: Compilação bem-sucedida
- **WHEN** a compilação do firmware do robô termina sem erro
- **THEN** a saída informa os bytes de flash e de RAM ocupados e o percentual de cada um em relação a 32768 e 2048

#### Scenario: O binário não cabe
- **WHEN** a compilação produz um binário maior que a flash ou que a RAM disponível
- **THEN** o relatório evidencia o estouro, com percentual acima de 100

### Requirement: Verificação sem avisos

O Makefile SHALL oferecer um alvo de verificação que compile os dois fontes do
ATmega com os avisos tratados como erro, para servir de porta de qualidade
antes da entrega.

#### Scenario: Código sem avisos
- **WHEN** o usuário roda o alvo de verificação com os fontes atuais, que compilam limpos sob `-Wall -Wextra`
- **THEN** o alvo termina com sucesso e código de saída zero

#### Scenario: Código com aviso
- **WHEN** um dos fontes passa a produzir qualquer aviso do compilador
- **THEN** o alvo de verificação falha, com código de saída diferente de zero

### Requirement: Artefatos de compilação fora da árvore de fontes

Os arquivos intermediários da compilação do ATmega SHALL ser gravados em um
diretório de compilação dedicado, e não ao lado dos fontes. O `.hex` usado para
gravação e pela simulação SHALL permanecer em
`firmware/atmega/src/gigantes_atmega.hex`.

#### Scenario: Depois de compilar
- **WHEN** a compilação do firmware do robô termina
- **THEN** os intermediários estão no diretório de compilação, `firmware/atmega/src/` não contém `.elf` nem `.o`, e `firmware/atmega/src/gigantes_atmega.hex` existe

#### Scenario: Caminho esperado pela simulação
- **WHEN** a simulação `sim/gigantes_atmega.sim1` ou um alvo de gravação procura o `.hex`
- **THEN** o arquivo está no mesmo caminho de antes desta mudança

### Requirement: Limpeza previsível

O alvo de limpeza SHALL apagar os artefatos de compilação e preservar o `.hex`
do robô. Um alvo separado SHALL apagar também esse `.hex`, para quem quiser
partir do zero.

#### Scenario: Limpeza comum
- **WHEN** o usuário roda o alvo de limpeza
- **THEN** o diretório de compilação e os `.elf` são removidos, e `firmware/atmega/src/gigantes_atmega.hex` continua existindo

#### Scenario: Limpeza total
- **WHEN** o usuário roda o alvo de limpeza total
- **THEN** o `.hex` do robô também é removido, e uma compilação seguinte o regenera

### Requirement: Compatibilidade dos alvos existentes

Esta mudança SHALL NOT alterar o nome nem o comportamento dos alvos de gravação
do ATmega e dos alvos do ESP-01, que já estão em uso e documentados.

#### Scenario: Gravação do ATmega
- **WHEN** o usuário roda os alvos de assinatura, gravação, gravação do teste ou fuses
- **THEN** eles se comportam como antes, usando a mesma variável de porta e o mesmo `.hex`

#### Scenario: Compilação do ESP-01
- **WHEN** o usuário roda o alvo de compilação do ESP-01
- **THEN** ele compila com a FQBN completa e o nível de aviso já configurados, sem mudança de comportamento

### Requirement: Ajuda atualizada

O alvo de ajuda SHALL listar os alvos novos de compilação, verificação e
limpeza, com uma linha de descrição cada.

#### Scenario: Pedido de ajuda
- **WHEN** o usuário roda o alvo de ajuda
- **THEN** a saída lista os alvos de compilação do ATmega, de verificação e de limpeza total, junto com os alvos já existentes
