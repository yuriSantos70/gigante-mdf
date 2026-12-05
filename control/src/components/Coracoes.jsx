/**
 * @file Coracoes.jsx
 * @brief Indicador de vidas em forma de corações (só visual).
 */
import React from 'react';
import { Heart } from 'lucide-react';
/**
 * @brief Mostra três corações, cheios até o número de vidas.
 *
 * O firmware não informa as vidas ao app, então a tela passa null e os três
 * corações ficam vazios.
 * @param props Propriedades do componente:
 *   - vidas: número de vidas (0 a 3), ou null quando desconhecido.
 * @return Grupo com os três corações.
 */
export default function Coracoes({ vidas }) {
  return <div className="coracoes" aria-label={vidas === null ? 'Vidas desconhecidas' : `${vidas} vidas`}>{[1,2,3].map(n => <Heart key={n} className={vidas !== null && n <= vidas ? 'cheio' : 'vazio'} />)}</div>;
}
