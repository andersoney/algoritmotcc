#!/bin/bash
# Uso: bash analise.sh [EXPERIMENTOS] [pasta_saida] [holo|diff] [PCCEEV2|PCCEE]
# Os parâmetros opcionais ($3 e $4) podem ser passados em qualquer ordem.

if [ $# -ge 1 ]; then
    EXPERIMENTOS=$1
else
    EXPERIMENTOS=40
fi
if [ $# -ge 2 ]; then
    pasta_saida="$2"
else
    pasta_saida="PCCEEV2_SAIDA"
fi

extra_params=()
if [ $# -ge 3 ]; then
    extra_params+=("$3")
fi
if [ $# -ge 4 ]; then
    extra_params+=("$4")
fi

#make clean
make
max_concorrentes=30
for ((nRobos=20;nRobos<=500;nRobos+=20))
do
    for i in $(seq 0 $((EXPERIMENTOS-1)));
    do
        log_file="$pasta_saida/nRobots$nRobos/logs_$i"
        if [ -f "$log_file" ]; then
            echo "$nRobos $i - Log já existe, pulando..."
            continue
        fi

        while [ "$(jobs -rp | wc -l)" -ge "$max_concorrentes" ]; do
            sleep 1
        done

        mkdir -p "$pasta_saida/nRobots$nRobos"
        mkdir -p "$pasta_saida/saidas/cout/nRobots$nRobos"

        echo "$nRobos $i - Executando para $nRobos $i pois o arquivo $pasta_saida/nRobots$nRobos/logs_$i n existe"
        ./testar.sh "$nRobos" "$i" -gui "$pasta_saida" "${extra_params[@]}" &>>"$pasta_saida/saidas/cout/nRobots$nRobos/logs_$i.log" &

    done
    echo "Todas as execuções finalizaram ${nRobos}"
done
wait
echo "Todas as execuções finalizaram"
