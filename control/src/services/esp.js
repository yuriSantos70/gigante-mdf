import { Capacitor, CapacitorHttp } from '@capacitor/core';

const endereco = 'http://192.168.4.1';
export const comandos = { frente: 'W', esquerda: 'A', tras: 'S', direita: 'D', '': 'X' };

// HTTP nativo evita a restrição de origem do navegador (CORS).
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
