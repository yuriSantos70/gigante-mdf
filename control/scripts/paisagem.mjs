/**
 * @file paisagem.mjs
 * @brief Ajusta o AndroidManifest.xml gerado pelo Capacitor.
 *
 * - MainActivity em paisagem (sensorLandscape);
 * - usesCleartextTraffic="true", para o HTTP sem TLS do ESP-01;
 * - permissão INTERNET.
 *
 * Roda nos scripts android:init e android:prepare do package.json.
 */
import { readFileSync, writeFileSync } from 'node:fs';
/** @cond */
const caminho = 'android/app/src/main/AndroidManifest.xml';
const xml = readFileSync(caminho, 'utf8');
let novo = xml.replace(/<activity\b[^>]*>/g, tag => {
  if (!/android:name="(?:\.MainActivity|[^" ]+\.MainActivity)"/.test(tag)) return tag;
  return tag.replace(/\s+android:screenOrientation="[^"]*"/g, '').replace(/>$/, ' android:screenOrientation="sensorLandscape">');
});
if (!novo.includes('android:screenOrientation="sensorLandscape"')) throw new Error('MainActivity não encontrada');
novo = novo.replace(/<application\b[^>]*>/, tag => tag.replace(/\s+android:usesCleartextTraffic="[^"]*"/g, '').replace(/>$/, ' android:usesCleartextTraffic="true">'));
if (!novo.includes('android.permission.INTERNET')) novo = novo.replace('</manifest>', '    <uses-permission android:name="android.permission.INTERNET" />\n</manifest>');
writeFileSync(caminho, novo);
console.log('Orientação horizontal configurada.');
/** @endcond */
