#!/bin/bash

#valores default que podemos passar na bash
BIN="" # caminho no executavel
DATA="" # caminho do csv de entrada wdbc
METRICS="time" # métricas que queremos medir, time/F
OUT="results.csv" # .csv de output
RUNS=33 # numero de runs totais
WARMUP=2 # numero de runs de warmup dentre as 33 totais
PAUSE=3 # segundos em pause
SEED=0 # equivalente a --seed do original
FORCE=0
EXTRA=()

# busca os parametros de entrada
while [ $# -gt 0 ]; do
    case "$1" in
        --bin)     BIN="$2";     shift 2 ;;
        --data)    DATA="$2";    shift 2 ;;
        --metrics) METRICS="$2"; shift 2 ;;
        --out)     OUT="$2";     shift 2 ;;
        --runs)    RUNS="$2";    shift 2 ;;
        --warmup)  WARMUP="$2";  shift 2 ;;
        --pause)   PAUSE="$2";   shift 2 ;;
        --seed)    SEED="$2";    shift 2 ;;
        --force)   FORCE=1;      shift 1 ;;
        --)        shift; EXTRA=("$@"); break ;;
        *)         echo "Opção desconhecida: $1"; exit 1 ;;
    esac
done

# valida os parametros de entrada stdout stderr
if [ -z "$BIN" ]; then
    echo "Erro: indique o executável com --bin"
    exit 1
fi
if [ "$METRICS" != "time" ] && [ "$METRICS" != "time,F" ]; then
    echo "Erro: --metrics deve ser 'time' ou 'time,F'"
    exit 1
fi
if [ -z "$DATA" ]; then
    DATA="$(dirname "$BIN")/wdbc.csv"
fi
if [ ! -x "$BIN" ]; then
    echo "Erro: '$BIN' não existe ou não é executável"
    exit 1
fi
if [ ! -f "$DATA" ]; then
    echo "Erro: dataset '$DATA' não encontrado"
    exit 1
fi
if [ -e "$OUT" ]; then
    echo "Erro: '$OUT' já existe. Apague-o ou escolha outro nome com --out."
    exit 1
fi

# load avg para verificar se o node do rocks está ocioso
LOAD=$(cut -d ' ' -f1 /proc/loadavg)
echo "load average (1 min): $LOAD"
if awk -v l="$LOAD" 'BEGIN { exit !(l >= 0.5) }'; then
    if [ "$FORCE" -eq 0 ]; then
        echo "Erro: o nó não está ocioso (load >= 0.5). Veja com htop. Use --force para ignorar."
        exit 1
    fi
    echo "Aviso: load >= 0.5, a continuar por causa do --force"
fi

# como via bash o $(command) só pega o stdout, capturamos os dois outputs 
# stdout e stderr em ficheiros temporarios para guardá-los
TMP_OUT=$(mktemp)
TMP_ERR=$(mktemp)
trap 'rm -f "$TMP_OUT" "$TMP_ERR"' EXIT

run_once() {
    "$BIN" "$DATA" --seed "$SEED" "${EXTRA[@]}" > "$TMP_OUT" 2> "$TMP_ERR"
    if [ $? -ne 0 ]; then
        echo "Erro: o programa terminou com erro. stderr:"
        cat "$TMP_ERR"
        exit 1
    fi

    # captura o total time do stdout
    TIME=$(cat "$TMP_OUT")
    if [[ ! "$TIME" =~ ^[0-9]+\.[0-9]+$ ]]; then
        echo "Erro: stdout não é um único número (esperava o total time). Recebi:"
        echo "$TIME"
        exit 1
    fi

    # captura o F do stderr
    F=""
    if [ "$METRICS" = "time,F" ]; then
        F=$(cat "$TMP_ERR")
        if [[ ! "$F" =~ ^(0\.[0-9]+|1\.0+)$ ]]; then
            echo "Erro: stderr não parece um F entre 0 e 1. Recebi:"
            echo "$F"
            exit 1
        fi
    fi
}

# guarda no csv as metricas pedidas
if [ "$METRICS" = "time,F" ]; then
    echo "run,time,F" > "$OUT"
else
    echo "run,time" > "$OUT"
fi

echo "executável: $BIN ${EXTRA[*]} | dataset: $DATA | métricas: $METRICS | saída: $OUT"
echo "$RUNS execuções, $WARMUP de aquecimento, pausa de ${PAUSE}s"

# loop de execução conforme o numero de runs
for (( i=1; i<=RUNS; i++ )); do
    run_once

    if [ "$i" -le "$WARMUP" ]; then
        echo "[$i/$RUNS] aquecimento (descartado): time=$TIME $F"
    else
        n=$(( i - WARMUP ))
        if [ "$METRICS" = "time,F" ]; then
            echo "$n,$TIME,$F" >> "$OUT"
        else
            echo "$n,$TIME" >> "$OUT"
        fi
        echo "[$i/$RUNS] amostra $n: time=$TIME $F"
    fi

    if [ "$i" -lt "$RUNS" ]; then
        sleep "$PAUSE"
    fi
done

echo "Concluído: $(( RUNS - WARMUP )) amostras gravadas em $OUT"