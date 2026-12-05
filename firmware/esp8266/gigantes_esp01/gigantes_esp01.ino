/**
 * @file gigantes_esp01.ino
 * @brief Controle por Wi-Fi do robô Gigantes de MDF (ESP8266 ESP-01).
 *
 * O ESP-01 cria a própria rede Wi-Fi e mostra a página de controle em
 * http://192.168.4.1
 *
 * Comunicação com o ATmega328P: 38400 baud, 8N1, só do ESP para o ATmega.
 * Cada comando é um quadro de 3 bytes: 0xAA, comando, complemento do comando.
 *
 * IMPORTANTE: não use Serial.print() neste código. A serial é exclusiva dos
 * comandos do robô.
 */
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include "config_wifi.h"

static_assert(sizeof(WIFI_SENHA) - 1 >= 8, "A senha do Wi-Fi precisa ter pelo menos 8 caracteres");

const uint32_t BAUD_ATMEGA = 38400;          ///< Igual ao BAUD_RATE do ATmega.
const uint8_t INICIO_QUADRO = 0xAA;          ///< Primeiro byte de cada quadro.
const uint32_t INTERVALO_ENVIO_MS = 100;     ///< Repetição do comando para o ATmega.
const uint32_t LIMITE_SEM_PAGINA_MS = 500;   ///< Sem pedidos da página por este tempo: parar.

ESP8266WebServer servidor{80};  ///< Servidor HTTP da página de controle, na porta 80.

char comandoAtual = 'X';     ///< W, A, S, D ou X (parar).
uint32_t ultimoPedido = 0;   ///< Momento do último comando vindo da página.
uint32_t ultimoEnvio = 0;    ///< Momento do último quadro enviado ao ATmega.

/** @brief Página de controle: teclado (WASD ou setas) e botões na tela. */
static const char PAGINA[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="pt-BR">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,user-scalable=no">
<title>Gigantes de MDF</title>
<style>
body{margin:0;padding:20px 16px;font-family:Arial,sans-serif;text-align:center;background:#f4f6f3;color:#17231c;user-select:none;-webkit-user-select:none}
.grade{display:grid;grid-template-columns:repeat(3,90px);gap:10px;justify-content:center;margin:24px 0}
button{height:90px;border:0;border-radius:12px;font-size:30px;background:#1e6b47;color:#fff;touch-action:none;-webkit-user-select:none}
button.ativo{background:#e08a1e}
</style>
</head>
<body>
<h1>Gigantes de MDF</h1>
<p id="estado">Conectando...</p>
<div class="grade">
<span></span><button data-c="W">&#9650;</button><span></span>
<button data-c="A">&#9664;</button><button data-c="S">&#9660;</button><button data-c="D">&#9654;</button>
</div>
<p>Teclado: W, A, S, D ou setas. Solte para parar.</p>
<script>
const teclas={w:'W',a:'A',s:'S',d:'D',arrowup:'W',arrowleft:'A',arrowdown:'S',arrowright:'D'};
const estado=document.getElementById('estado');
const botoes=document.querySelectorAll('button');
let comando='X',enviando=false;

// Um pedido por vez. O comando atual é repetido, então um pedido atrasado é corrigido logo.
async function enviar(){
  if(enviando)return;
  enviando=true;
  const corte=new AbortController();
  const limite=setTimeout(()=>corte.abort(),400);
  try{
    const r=await fetch('/cmd?c='+comando,{cache:'no-store',signal:corte.signal});
    estado.textContent=r.ok?'Conectado':'Comando recusado';
  }catch(e){
    estado.textContent='Sem resposta do robô';
  }
  clearTimeout(limite);
  enviando=false;
}

function definir(c){
  if(c===comando)return;
  comando=c;
  botoes.forEach(b=>b.classList.toggle('ativo',b.dataset.c===c));
  enviar();
}
function soltar(c){if(c===comando)definir('X');}

document.addEventListener('keydown',e=>{
  const c=teclas[e.key.toLowerCase()];
  if(c){e.preventDefault();if(!e.repeat)definir(c);}
});
document.addEventListener('keyup',e=>{
  const c=teclas[e.key.toLowerCase()];
  if(c)soltar(c);
});
botoes.forEach(b=>{
  const c=b.dataset.c;
  b.addEventListener('pointerdown',e=>{e.preventDefault();b.setPointerCapture(e.pointerId);definir(c);});
  ['pointerup','pointercancel','lostpointercapture'].forEach(n=>b.addEventListener(n,()=>soltar(c)));
  b.addEventListener('contextmenu',e=>e.preventDefault());
});
window.addEventListener('blur',()=>definir('X'));
document.addEventListener('visibilitychange',()=>{if(document.hidden)definir('X');});
setInterval(enviar,150);
</script>
</body>
</html>)rawliteral";

/** @brief Envia o comando atual ao ATmega em um quadro de 3 bytes. */
void enviarQuadro() {
  const uint8_t c = static_cast<uint8_t>(comandoAtual);
  const uint8_t quadro[3] = {INICIO_QUADRO, c, static_cast<uint8_t>(~c)};
  Serial.write(quadro, sizeof(quadro));
  ultimoEnvio = millis();
}

/**
 * @brief Informa se a letra é um comando conhecido.
 * @param c Letra recebida da página.
 * @return true para W, A, S, D ou X; false para qualquer outra.
 */
bool comandoValido(char c) {
  return c == 'W' || c == 'A' || c == 'S' || c == 'D' || c == 'X';
}

/** @brief Entrega a página de controle. */
void tratarPagina() {
  servidor.send_P(200, "text/html; charset=utf-8", PAGINA);
}

/** @brief Recebe /cmd?c=LETRA, guarda o comando e avisa o ATmega se ele mudou. */
void tratarComando() {
  const String valor = servidor.arg("c");
  if (valor.length() != 1 || !comandoValido(valor[0])) {
    servidor.send(400, "text/plain", "Comando invalido");
    return;
  }
  ultimoPedido = millis();
  if (valor[0] != comandoAtual) {
    comandoAtual = valor[0];
    enviarQuadro();
  }
  servidor.send(204);
}

/** @brief Configura a serial, a rede Wi-Fi própria e o servidor da página. */
void setup() {
  Serial.begin(BAUD_ATMEGA);
  Serial.setDebugOutput(false);  // Sem mensagens do sistema na serial

  WiFi.persistent(false);        // Não grava a configuração na flash a cada início
  WiFi.mode(WIFI_AP);
  WiFi.softAP(WIFI_NOME, WIFI_SENHA, WIFI_CANAL, 0, 1);  // Rede visível, só 1 aparelho

  servidor.on("/", HTTP_GET, tratarPagina);
  servidor.on("/cmd", HTTP_GET, tratarComando);
  servidor.begin();
}

/** @brief Atende a página, para o robô se ela sumir e repete o comando ao ATmega. */
void loop() {
  servidor.handleClient();

  const uint32_t agora = millis();
  if (comandoAtual != 'X' && agora - ultimoPedido >= LIMITE_SEM_PAGINA_MS) {
    comandoAtual = 'X';
    enviarQuadro();
  }
  if (agora - ultimoEnvio >= INTERVALO_ENVIO_MS) {
    enviarQuadro();
  }
}
