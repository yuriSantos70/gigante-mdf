/**
 * @file config_wifi.h
 * @brief Rede Wi-Fi criada pelo robô. Arquivo local, fora do repositório.
 *
 * Está no .gitignore: a senha real não vai para o GitHub. O arquivo
 * publicado é o config_wifi.exemplo.h, com a senha de exemplo.
 *
 * O celular precisa entrar nesta rede antes de abrir o aplicativo de
 * controle. O robô responde em 192.168.4.1.
 */
#pragma once

#define WIFI_NOME  "GigantesMDF9"  ///< Nome da rede criada pelo ESP-01.
#define WIFI_SENHA "senha1234"     ///< Mínimo de 8 caracteres.
#define WIFI_CANAL 6               ///< Canal de 1 a 11 (1, 6 ou 11 são os mais usados).
