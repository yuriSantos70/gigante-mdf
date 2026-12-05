import React from 'react';
import { ArrowUp, ArrowDown, ArrowLeft, ArrowRight } from 'lucide-react';
const botoes = [['frente', ArrowUp], ['esquerda', ArrowLeft], ['direita', ArrowRight], ['tras', ArrowDown]];
export default function Direcional({ direcao, mover, soltar, impedido }) {
  return <div className="direcional">{botoes.map(([nome, Icone]) => <button key={nome} aria-label={nome} disabled={impedido} className={`${nome} ${direcao === nome ? 'ativo' : ''}`} onPointerDown={e => {e.currentTarget.setPointerCapture(e.pointerId); mover(nome);}} onPointerUp={() => soltar(nome)} onPointerCancel={() => soltar(nome)} onLostPointerCapture={() => soltar(nome)} onKeyDown={e => {if(e.key === ' ' || e.key === 'Enter') mover(nome);}} onKeyUp={e => {if(e.key === ' ' || e.key === 'Enter') soltar(nome);}}><Icone /></button>)}</div>;
}
