/**
 * @file BotaoLaser.jsx
 * @brief Botão do laser (sem função: o firmware não tem comando para o laser).
 */
import React from 'react';
import { CircleDot } from 'lucide-react';
/**
 * @brief Botão do laser, sempre desabilitado.
 *
 * O laser pisca sozinho no ATmega (1 s ligado, 1 s desligado) e o firmware não
 * tem comando para ele. O botão fica na tela só para reservar o lugar.
 * @return Botão desabilitado com o ícone do laser.
 */
export default function BotaoLaser() {
  return <button className="laser" aria-label="Laser indisponível" disabled><CircleDot /></button>;
}
