/**
 * @file main.jsx
 * @brief Ponto de entrada do app: monta a tela Controle no elemento root do index.html.
 */
import React from 'react';
import { createRoot } from 'react-dom/client';
import Controle from './screens/Controle.jsx';
import './styles/controle.css';
/** @cond */
createRoot(document.getElementById('root')).render(<Controle />);
/** @endcond */
