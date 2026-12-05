import React from 'react';
import Coracoes from '../components/Coracoes.jsx';
import Direcional from '../components/Direcional.jsx';
import BotaoLaser from '../components/BotaoLaser.jsx';
import useControle from '../hooks/useControle.js';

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
