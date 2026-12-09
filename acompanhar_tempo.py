#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Script de acompanhamento do tempo de execução (em segundos) a partir dos logs do FinalLog.

Por padrão lê a linha 10 (1-based, índice 9: maxReachingTargetTime) em microssegundos
e converte para segundos (÷ 1e6), gerando tabela de progresso no terminal e gráfico PNG/PDF.
Também permite selecionar outra linha temporal via --linha (ex.: 9=minReachingTargetTime,
10=maxReachingTargetTime, 11=simTime).
"""

import argparse
import math
import re
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np


NOMES_LINHAS = {
    9: "minReachingTargetTime (linha 9)",
    10: "maxReachingTargetTime (linha 10)",
    11: "simTime (linha 11)",
}

ESTILOS = [
    ("#1f77b4", "o", "-"),
    ("#d62728", "s", "--"),
    ("#2ca02c", "^", "-."),
    ("#ff7f0e", "D", ":"),
    ("#9467bd", "v", "-"),
    ("#8c564b", "P", "--"),
    ("#17becf", "X", "-."),
    ("#e377c2", "*", ":"),
]


def descobrir_pastas(raiz: Path):
    """Encontra subpastas diretas que possuam diretórios nRobots<N>."""
    pastas = []
    for item in sorted(raiz.iterdir()):
        if not item.is_dir():
            continue
        if any(p.is_dir() and re.match(r"^nRobots\d+$", p.name) for p in item.iterdir()):
            pastas.append(item)
    return pastas


def ler_tempos_pasta(pasta: Path, linha_1based: int):
    """
    Lê todos os arquivos logs_<exp> / log_<exp> em <pasta>/nRobots<N>/
    seguindo a especificação de docs/GERAR_GRAFICOS.md (19 linhas, tempo ÷ 1e6).
    Retorna (dict[int, list[float]], int_descartados).
    """
    idx = linha_1based - 1
    dados = {}
    descartados = 0

    for sub in sorted(pasta.iterdir()):
        if not sub.is_dir():
            continue
        m = re.match(r"^(?:nRobots|robots_|n_)(\d+)$", sub.name)
        if not m:
            continue
        n_robots = int(m.group(1))
        tempos = []

        arquivos = sorted(set(list(sub.glob("logs_*")) + list(sub.glob("log_*"))))
        for arq in arquivos:
            if not arq.is_file() or arq.suffix in (".log", ".world"):
                continue
            try:
                with arq.open("r", encoding="utf-8") as f:
                    linhas = [l.strip() for l in f if l.strip()]
                if len(linhas) < 19 or len(linhas) <= idx:
                    descartados += 1
                    continue
                val = float(linhas[idx])
                if math.isnan(val) or math.isinf(val):
                    descartados += 1
                    continue
                tempos.append(val / 1e6)
            except (ValueError, OSError):
                descartados += 1
                continue

        if tempos:
            dados[n_robots] = tempos

    return dados, descartados


def imprimir_resumo(series: dict, linha_1based: int):
    titulo = NOMES_LINHAS.get(linha_1based, f"Linha {linha_1based}")
    print(f"\n=== Acompanhamento: {titulo} (em segundos) ===")
    for nome, dados in series.items():
        print(f"\n[{nome}]")
        if not dados:
            print("  (nenhum log válido encontrado)")
            continue
        print(f"  {'nRobots':>8} | {'Exps':>4} | {'Média (s)':>10} | {'Desvio (s)':>10} | {'Mín (s)':>9} | {'Máx (s)':>9}")
        print("  " + "-" * 63)
        for n in sorted(dados.keys()):
            vals = np.array(dados[n], dtype=float)
            print(
                f"  {n:>8d} | {len(vals):>4d} | {vals.mean():>10.2f} | "
                f"{vals.std():>10.2f} | {vals.min():>9.2f} | {vals.max():>9.2f}"
            )


def gerar_grafico(series: dict, linha_1based: int, saida_dir: Path, sem_erro: bool):
    saida_dir.mkdir(parents=True, exist_ok=True)
    titulo_metrica = NOMES_LINHAS.get(linha_1based, f"Linha {linha_1based}")

    fig, ax = plt.subplots(figsize=(10, 6))
    plotou = False

    for i, (nome, dados) in enumerate(series.items()):
        if not dados:
            continue
        xs = sorted(dados.keys())
        medias = [float(np.mean(dados[n])) for n in xs]
        desvios = [float(np.std(dados[n])) for n in xs]
        cor, marcador, estilo = ESTILOS[i % len(ESTILOS)]

        if sem_erro:
            ax.plot(xs, medias, label=nome, color=cor, marker=marcador, linestyle=estilo, linewidth=2, markersize=6)
        else:
            ax.errorbar(
                xs, medias, yerr=desvios, label=nome, color=cor,
                marker=marcador, linestyle=estilo, linewidth=2, markersize=6, capsize=4
            )
        plotou = True

    if not plotou:
        plt.close(fig)
        print("\nNenhum dado disponível para gerar o gráfico.")
        return None

    ax.set_title(f"Tempo de Execução — {titulo_metrica}", fontsize=13, fontweight="bold")
    ax.set_xlabel("Número de Robôs", fontsize=11)
    ax.set_ylabel("Tempo (segundos)", fontsize=11)
    ax.grid(True, linestyle="--", alpha=0.4)
    ax.legend(frameon=True)
    fig.tight_layout()

    base = saida_dir / f"tempo_execucao_linha{linha_1based}"
    png_path = base.with_suffix(".png")
    pdf_path = base.with_suffix(".pdf")
    fig.savefig(png_path, dpi=300)
    fig.savefig(pdf_path)
    plt.close(fig)
    return png_path, pdf_path


def main():
    parser = argparse.ArgumentParser(
        description="Acompanha a linha de tempo do FinalLog (em segundos) e gera gráfico comparativo."
    )
    parser.add_argument(
        "-p", "--pastas", nargs="+",
        help="Pastas de saída específicas (ex.: saida_pccee saida_v2). Padrão: descoberta automática na raiz."
    )
    parser.add_argument(
        "-r", "--raiz", default=".",
        help="Diretório raiz para descoberta automática de pastas (padrão: .)."
    )
    parser.add_argument(
        "-l", "--linha", type=int, default=10,
        help="Linha 1-based do arquivo logs_<exp> a ler (padrão: 10 = maxReachingTargetTime; 11 = simTime)."
    )
    parser.add_argument(
        "-o", "--saida", default="acompanhamento",
        help="Diretório de saída dos gráficos (padrão: acompanhamento)."
    )
    parser.add_argument(
        "--sem-erro", action="store_true",
        help="Oculta as barras de erro (± desvio padrão) no gráfico."
    )
    args = parser.parse_args()

    if args.pastas:
        pastas = [Path(p) for p in args.pastas if Path(p).is_dir()]
    else:
        pastas = descobrir_pastas(Path(args.raiz))

    if not pastas:
        print("Nenhuma pasta com subdiretórios nRobots<N> encontrada.")
        return

    series = {}
    total_descartados = 0
    for p in pastas:
        dados, desc = ler_tempos_pasta(p, args.linha)
        series[p.name] = dados
        total_descartados += desc

    if total_descartados > 0:
        print(f"[AVISO] {total_descartados} arquivo(s) descartado(s) (< 19 linhas ou valor inválido).")
    imprimir_resumo(series, args.linha)

    res = gerar_grafico(series, args.linha, Path(args.saida), args.sem_erro)
    if res:
        png_path, pdf_path = res
        print(f"\nGráficos salvos em:\n  - {png_path}\n  - {pdf_path}")


if __name__ == "__main__":
    main()
