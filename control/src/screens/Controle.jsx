/**
 * @file Controle.jsx
 * @brief Tela principal do controle.
 */
import React from 'react';
import Coracoes from '../components/Coracoes.jsx';
import Direcional from '../components/Direcional.jsx';
import BotaoLaser from '../components/BotaoLaser.jsx';
import useControle from '../hooks/useControle.js';

/**
 * @brief Tela única do app.
 *
 * Mostra o estado da conexão, o título, os corações (vidas desconhecidas), o
 * botão Reiniciar desabilitado (o firmware não tem comando de reinício), o
 * direcional e o botão do laser. O controle vem do hook useControle().
 * @return Tela de controle.
 */
export default function Controle() {
  const c = useControle();
  return (
    <main className="tela">
      <header>
        <span className="conexao" role="status">{c.conectado ? '● Conectado' : '○ Sem conexão'}</span>
        <h1>Gigantes de MDF</h1>
        <Coracoes vidas={null}/>
        <button className="reiniciar" disabled title="Firmware sem comando de reinício">Reiniciar</button>
      </header>
      <section className="controles">
        <Direcional {...c}/>
        <BotaoLaser/>
      </section>
    </main>
  );
}
