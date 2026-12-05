import { useState, useRef, useEffect } from 'react';
import { comandos, enviarComando } from '../services/esp.js';

export default function useControle() {
  const [direcao, setDirecao] = useState('');
  const [conectado, setConectado] = useState(false);
  const atual = useRef('');
  const ocupado = useRef(false);
  const disponivel = useRef(false);
  const visivel = useRef(true);

  function parar() {
    atual.current = '';
    setDirecao('');
    enviar();
  }

  async function enviar() {
    if (ocupado.current) return;
    ocupado.current = true;
    const enviado = atual.current;
    try {
      await enviarComando(comandos[enviado]);
      disponivel.current = true;
      setConectado(true);
    } catch {
      disponivel.current = false;
      setConectado(false);
      atual.current = '';
      setDirecao('');
    } finally {
      ocupado.current = false;
      // Se o usuário soltou enquanto o pedido estava em trânsito, envie a parada.
      if (enviado !== atual.current) enviar();
    }
  }

  function mover(nome) {
    if (!disponivel.current || !visivel.current) return;
    atual.current = nome;
    setDirecao(nome);
    enviar();
  }
  function soltar(nome) {
    if (atual.current === nome) parar();
  }

  useEffect(() => {
    function ocultar() {
      visivel.current = !document.hidden;
      if (document.hidden) parar();
      else enviar();
    }
    function perderFoco() { visivel.current = false; parar(); }
    function recuperarFoco() { visivel.current = !document.hidden; }
    const intervalo = setInterval(() => {
      if (visivel.current) enviar();
    }, 150);
    enviar();
    window.addEventListener('blur', perderFoco);
    window.addEventListener('focus', recuperarFoco);
    document.addEventListener('visibilitychange', ocultar);
    return () => {
      clearInterval(intervalo);
      parar();
      window.removeEventListener('blur', perderFoco);
      window.removeEventListener('focus', recuperarFoco);
      document.removeEventListener('visibilitychange', ocultar);
    };
  }, []);

  return { direcao, conectado, mover, soltar, impedido: !conectado };
}
