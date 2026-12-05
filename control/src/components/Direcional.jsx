/**
 * @file Direcional.jsx
 * @brief Setas de movimento do robô.
 */
import React from 'react';
import { ArrowUp, ArrowDown, ArrowLeft, ArrowRight } from 'lucide-react';
/** @brief Os quatro botões: nome do movimento (chave de comandos em esp.js) e ícone. */
const botoes = [['frente', ArrowUp], ['esquerda', ArrowLeft], ['direita', ArrowRight], ['tras', ArrowDown]];
/**
 * @brief Direcional com quatro setas: anda enquanto a seta estiver pressionada.
 *
 * Ao tocar, captura o ponteiro e chama mover(). Ao soltar, cancelar o toque ou
 * perder a captura, chama soltar(). No teclado, Espaço e Enter fazem o mesmo.
 * @param props Propriedades do componente:
 *   - direcao: movimento ativo ('frente', 'esquerda', 'direita', 'tras' ou '');
 *   - mover: função que inicia um movimento pelo nome;
 *   - soltar: função que para o movimento, se ainda for o ativo;
 *   - impedido: true desabilita as setas (sem conexão com o ESP-01).
 * @return Grupo com as quatro setas.
 */
export default function Direcional({ direcao, mover, soltar, impedido }) {
  return <div className="direcional">{botoes.map(([nome, Icone]) => <button key={nome} aria-label={nome} disabled={impedido} className={`${nome} ${direcao === nome ? 'ativo' : ''}`} onPointerDown={e => {e.currentTarget.setPointerCapture(e.pointerId); mover(nome);}} onPointerUp={() => soltar(nome)} onPointerCancel={() => soltar(nome)} onLostPointerCapture={() => soltar(nome)} onKeyDown={e => {if(e.key === ' ' || e.key === 'Enter') mover(nome);}} onKeyUp={e => {if(e.key === ' ' || e.key === 'Enter') soltar(nome);}}><Icone /></button>)}</div>;
}
