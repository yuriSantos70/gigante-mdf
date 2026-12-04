# Gigantes de MDF — controle Android

Controle mobile em React, Vite e Capacitor, com movimentação atraves de HTTP. Parte do codigo responsavel por gerar o apk foi extraido de um aplicativo mobile que fiz recentemente "Thrive", entao este nome pode aparecer em alguns trechos ou modelos de execução, mas não necessariamente representa um erro. 

# AVISOS:
    NECESSITA SER TESTADO COM O HARDWARE

## Requisitos:
Node 22+, Android Studio compatível com Capacitor 8 e SDK Android instalado.

## Executar

Node 22+ e Android Studio configurado.

```sh
npm install
npm run android:init
npm run android:open
```

Se android/ já existir, use `npm run android:prepare` em vez de init. Compile e execute no Android Studio. O script paisagem configura a orientação e permite HTTP local sem TLS no Android. `npm run dev` serve para visualizar a interface; o envio HTTP é nativo e não funciona no navegador comum por causa do hardware (o ESP não fornece CORS).

## Conectar

1. Ligue o carrinho, com as rodas suspensas e o emissor laser sem energia
2. No celular ANDROID, conecte-se ao Wi-Fi GigantesMDF, usando a senha gravada no ESP (trocar-esta-senha (Alguem vai realmente trocar essa senha ?)). Aceite permanecer na rede mesmo sem internet. >>>>>APENAS UM APARELHO POR VEZ<<<<<
3. Abra o app. O indicador Conectado significa que o ESP respondeu HTTP 204, não confirma que o ATmega recebeu a mensagem.
4. Pressione uma seta e solte para parar. Se a conexão cair, os direcionais ficam desabilitados até nova resposta ( Vamos torcer para não ocorrer ).

## Protocolo

GET http://192.168.4.1/cmd?c=X
- W frente
- A esquerda 
- S ré
- D direita

 UMA REQUISIÇÃO POR VEZ, repetição a cada 150 ms quando visível. O ESP para após 500 ms sem pedidos e transmite o comando serial a cada 100 ms. O timeout nativo de conexão e leitura é 400 ms cada. A segurança depende também do firmware e da eletrônica; teste a parada ANTES de usar no chão.

O firmware não oferece quantia de vidas, os corações estão lá por pura estetica.

## Arquivos

- src/services/esp.js: HTTP e mapeamento de comandos
- src/hooks/useControle.js: repetição, parada e conexão
- src/components/: controles e corações
- src/screens/Controle.jsx: tela principal
- src/styles/controle.css: aparência
- scripts/paisagem.mjs: configuração do Android

## Limitações

Não há confirmação serial do ATmega.
HTTP não é criptografado; use apenas a rede local do carrinho.
