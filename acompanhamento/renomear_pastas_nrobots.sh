#!/bin/bash
# Renomeia subpastas no padrão n_<N> para nRobots<N>.
#
# Uso:
#   ./renomear_pastas_nrobots.sh [--dry-run] [pasta1 pasta2 ...]
#
# Exemplos:
#   ./renomear_pastas_nrobots.sh --dry-run          # simula em ../SQF_* e ../SQL_*
#   ./renomear_pastas_nrobots.sh                    # aplica em ../SQF_* e ../SQL_*
#   ./renomear_pastas_nrobots.sh ../SQF_s3          # aplica apenas em ../SQF_s3

set -euo pipefail

DRY_RUN=0
ALVOS=()

for arg in "$@"; do
    if [ "$arg" == "--dry-run" ] || [ "$arg" == "-n" ]; then
        DRY_RUN=1
    else
        ALVOS+=("$arg")
    fi
done

# Se nenhuma pasta foi informada, busca SQF_* e SQL_* na pasta pai (raiz do projeto)
if [ ${#ALVOS[@]} -eq 0 ]; then
    SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
    RAIZ="$(dirname "$SCRIPT_DIR")"
    shopt -s nullglob
    for dir in "$RAIZ"/SQF_* "$RAIZ"/SQL_*; do
        [ -d "$dir" ] && ALVOS+=("$dir")
    done
    shopt -u nullglob
fi

if [ ${#ALVOS[@]} -eq 0 ]; then
    echo "Nenhuma pasta SQF_* ou SQL_* encontrada."
    exit 0
fi

total_renomeadas=0
total_ignoradas=0

for base in "${ALVOS[@]}"; do
    if [ ! -d "$base" ]; then
        echo "[AVISO] Pasta não encontrada: $base"
        continue
    fi

    echo "Processando: $base"
    shopt -s nullglob
    for sub in "$base"/n_*; do
        [ -d "$sub" ] || continue
        nome="$(basename "$sub")"

        if [[ "$nome" =~ ^n_([0-9]+)$ ]]; then
            num="${BASH_REMATCH[1]}"
            destino="$base/nRobots${num}"

            if [ -e "$destino" ]; then
                echo "  [PULADO] $sub -> $destino (destino já existe)"
                total_ignoradas=$((total_ignoradas + 1))
                continue
            fi

            if [ "$DRY_RUN" -eq 1 ]; then
                echo "  [DRY-RUN] mv \"$sub\" \"$destino\""
            else
                mv "$sub" "$destino"
                echo "  [OK] $nome -> nRobots${num}"
            fi
            total_renomeadas=$((total_renomeadas + 1))
        fi
    done
    shopt -u nullglob
done

echo ""
if [ "$DRY_RUN" -eq 1 ]; then
    echo "Simulação concluída: $total_renomeadas pasta(s) seriam renomeadas ($total_ignoradas pulada(s))."
else
    echo "Concluído: $total_renomeadas pasta(s) renomeada(s) ($total_ignoradas pulada(s))."
fi
