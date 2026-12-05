/**
 * @file esp.js
 * @brief Comunicação HTTP com o ESP-01.
 *
 * O objeto comandos traduz o movimento do app para a letra enviada:
 * frente = W, esquerda = A, tras = S, direita = D e '' (parado) = X.
 */
import { Capacitor, CapacitorHttp } from '@capacitor/core';

/** @brief Endereço do ESP-01 na rede Wi-Fi do robô. */
const endereco = 'http://192.168.4.1';
/** @brief Movimento do app para a letra do comando ('' = parar, X). */
export const comandos = { frente: 'W', esquerda: 'A', tras: 'S', direita: 'D', '': 'X' };

// HTTP nativo evita a restrição de origem do navegador (CORS).
/**
 * @brief Envia um comando ao ESP-01: GET /cmd?c=comando.
 *
 * Usa o HTTP nativo do Capacitor, com 400 ms de limite para conectar e 400 ms
 * para ler.
 * @param comando Letra do comando: W, A, S, D ou X.
 * @return Promise que se cumpre quando o ESP-01 responde 204.
 * @throws Error Comando inválido, app fora do Android ou resposta diferente de 204.
 */
export async function enviarComando(comando) {
  if (!Object.values(comandos).includes(comando)) throw new Error('Comando inválido');
  if (!Capacitor.isNativePlatform()) throw new Error('Use o aplicativo Android');
  const resposta = await CapacitorHttp.get({
    url: `${endereco}/cmd`, params: { c: comando },
    connectTimeout: 400, readTimeout: 400,
    headers: { 'Cache-Control': 'no-cache' },
  });
  if (resposta.status !== 204) throw new Error('ESP recusou o comando');
}
