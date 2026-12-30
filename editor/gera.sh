#!/bin/bash
# Gera os cabeçalhos a partir dos .xml do editor (só é preciso se algum .xml mudar). Precisa da tinyxml2 do sistema.
set -e; cd "$(dirname "$0")"; cmake -S gen -B compila-gen; cmake --build compila-gen; G=compila-gen/gen; F=fonte
for w in $F/data/widgets/*.xml; do n=$(basename $w .xml); $G --input $w --widgetid $n > ger/app/$n.xml.h; done
$G --input $F/data/pref.xml --pref-h > ger/app/pref.xml.h; $G --input $F/data/pref.xml --pref-cpp > ger/app/pref.xml.cpp
$G --input $F/data/skins/default/skin.xml --skin > ger/app/skin.xml.h
