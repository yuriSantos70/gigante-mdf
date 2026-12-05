/**
 * @file config_wifi.exemplo.h
 * @brief Modelo do config_wifi.h. Este é o arquivo que vai para o GitHub.
 *
 * O config_wifi.h de verdade está no .gitignore, porque o repositório é
 * público e a senha real não pode ser publicada. Para montar o seu:
 *
 *     cp config_wifi.exemplo.h config_wifi.h
 *
 * e troque a senha. O `make esp-gravar` recusa gravar enquanto a senha for
 * a de exemplo.
 */
#pragma once

#define WIFI_NOME  "GigantesMDF"        ///< Nome da rede criada pelo ESP-01.
#define WIFI_SENHA "trocar-esta-senha"  ///< TROQUE. Mínimo de 8 caracteres.
#define WIFI_CANAL 6                    ///< Canal de 1 a 11 (1, 6 ou 11 são os mais usados).
