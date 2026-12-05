import React from 'react';
import { Heart } from 'lucide-react';
export default function Coracoes({ vidas }) {
  return <div className="coracoes" aria-label={vidas === null ? 'Vidas desconhecidas' : `${vidas} vidas`}>{[1,2,3].map(n => <Heart key={n} className={vidas !== null && n <= vidas ? 'cheio' : 'vazio'} />)}</div>;
}
