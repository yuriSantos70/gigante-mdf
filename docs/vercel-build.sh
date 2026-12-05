#!/bin/sh
# Gera a documentacao (Doxygen) no build da Vercel. Chamado pelo vercel.json.
#
# A Vercel clona o repositorio e a pasta build/ nao vem junto (esta no
# .gitignore), entao a documentacao e gerada aqui, a cada deploy.
# Para gerar no seu computador, use: make docs
set -e

# Mesma versao do Debian 12 (apt install doxygen): o tema militar foi feito
# e conferido nela. Versoes 1.9.5+ tem modo escuro e outro CSS.
VERSAO=1.9.4
URL="https://github.com/doxygen/doxygen/releases/download/Release_$(echo $VERSAO | tr . _)/doxygen-$VERSAO.linux.bin.tar.gz"

# Doxygen: binario oficial, baixado a cada build (a imagem da Vercel nao tem)
mkdir -p build/ferramentas
curl -fsSL "$URL" | tar -xz -C build/ferramentas
DOXYGEN="build/ferramentas/doxygen-$VERSAO/bin/doxygen"
"$DOXYGEN" --version

# Graphviz: desenha os graficos de chamadas e a maquina de estados.
# Se nao der para instalar, gera a documentacao sem os graficos.
if command -v dot >/dev/null 2>&1 || dnf install -y graphviz >/dev/null 2>&1; then
    DOT=YES
else
    DOT=NO
    echo "AVISO: Graphviz indisponivel, documentacao gerada sem graficos."
fi

( cat Doxyfile; echo "HAVE_DOT = $DOT" ) | "$DOXYGEN" -
echo "Documentacao gerada: build/doxygen/html/index.html"
