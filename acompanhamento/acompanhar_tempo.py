#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Script de acompanhamento de métricas do FinalLog (tempo em segundos e colisões/stalls).

Baseado na especificação de docs/GERAR_GRAFICOS.md (arquivos logs_<exp> / log_<exp> com 19 linhas):
  - Linha 8  (índice 7):  numTotalStalls (colisões / travamentos)
  - Linha 9  (índice 8):  minReachingTargetTime (µs -> s)
  - Linha 10 (índice 9):  maxReachingTargetTime (µs -> s)
  - Linha 11 (índice 10): simTime (µs -> s)
"""

import argparse
import math
import re
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np


# (titulo_metrica, label_y, unidade_curta, divisor_escala, prefixo_arquivo)
CONFIG_LINHAS = {
    8: ("Colisões / Stalls (linha 8)", "Colisões (média)", "colisões", 1.0, "colisoes"),
    9: ("minReachingTargetTime (linha 9)", "Tempo (segundos)", "s", 1e6, "tempo_execucao"),
    10: ("maxReachingTargetTime (linha 10)", "Tempo (segundos)", "s", 1e6, "tempo_execucao"),
    11: ("simTime (linha 11)", "Tempo (segundos)", "s", 1e6, "tempo_execucao"),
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


def obter_config_linha(linha_1based: int):
    return CONFIG_LINHAS.get(
        linha_1based,
        (f"Linha {linha_1based}", f"Valor (linha {linha_1based})", "", 1.0, "metrica"),
    )


def descobrir_pastas(raiz: Path):
    """Encontra subpastas diretas que possuam diretórios nRobots<N>."""
    pastas = []
    for item in sorted(raiz.iterdir()):
        if not item.is_dir():
            continue
        if any(p.is_dir() and re.match(r"^nRobots\d+$", p.name) for p in item.iterdir()):
            pastas.append(item)
    return pastas


def ler_metrica_pasta(pasta: Path, linha_1based: int, divisor: float):
    """
    Lê todos os arquivos logs_<exp> / log_<exp> em <pasta>/nRobots<N>/
    seguindo a especificação de docs/GERAR_GRAFICOS.md (19 linhas).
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
        valores = []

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
                valores.append(val / divisor)
            except (ValueError, OSError):
                descartados += 1
                continue

        if valores:
            dados[n_robots] = valores

    return dados, descartados


def imprimir_resumo(series: dict, linha_1based: int):
    titulo, _, unid, _, _ = obter_config_linha(linha_1based)
    sufixo = f" ({unid})" if unid else ""
    print(f"\n=== Acompanhamento: {titulo} ===")
    for nome, dados in series.items():
        print(f"\n[{nome}]")
        if not dados:
            print("  (nenhum log válido encontrado)")
            continue
        print(
            f"  {'nRobots':>8} | {'Exps':>4} | {'Média' + sufixo:>16} | "
            f"{'Desvio':>10} | {'Mín':>9} | {'Máx':>9}"
        )
        print("  " + "-" * 70)
        for n in sorted(dados.keys()):
            vals = np.array(dados[n], dtype=float)
            print(
                f"  {n:>8d} | {len(vals):>4d} | {vals.mean():>16.2f} | "
                f"{vals.std():>10.2f} | {vals.min():>9.2f} | {vals.max():>9.2f}"
            )


def gerar_grafico(series: dict, linha_1based: int, saida_dir: Path, sem_erro: bool):
    saida_dir.mkdir(parents=True, exist_ok=True)
    titulo_metrica, label_y, _, _, prefixo = obter_config_linha(linha_1based)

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

    ax.set_title(f"Acompanhamento — {titulo_metrica}", fontsize=13, fontweight="bold")
    ax.set_xlabel("Número de Robôs", fontsize=11)
    ax.set_ylabel(label_y, fontsize=11)
    ax.grid(True, linestyle="--", alpha=0.4)
    ax.legend(frameon=True)
    fig.tight_layout()

    base = saida_dir / f"{prefixo}_linha{linha_1based}"
    png_path = base.with_suffix(".png")
    pdf_path = base.with_suffix(".pdf")
    fig.savefig(png_path, dpi=300)
    fig.savefig(pdf_path)
    plt.close(fig)
    return png_path, pdf_path


def main():
    script_dir = Path(__file__).resolve().parent
    default_raiz = str(script_dir.parent)
    default_saida = str(script_dir)

    parser = argparse.ArgumentParser(
        description="Acompanha métricas do FinalLog (tempo em segundos e colisões) e gera gráficos comparativos."
    )
    parser.add_argument(
        "-p", "--pastas", nargs="+",
        help="Pastas de saída específicas (ex.: ../saida_pccee ../saida_v2). Padrão: descoberta automática na raiz."
    )
    parser.add_argument(
        "-r", "--raiz", default=default_raiz,
        help=f"Diretório raiz para descoberta automática de pastas (padrão: {default_raiz})."
    )
    parser.add_argument(
        "-l", "--linha", type=int, default=10,
        help="Linha 1-based do arquivo logs_<exp> (8=colisões/stalls, 9=minReach, 10=maxReach, 11=simTime)."
    )
    parser.add_argument(
        "-o", "--saida", default=default_saida,
        help=f"Diretório de saída dos gráficos (padrão: {default_saida})."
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

    _, _, _, divisor, _ = obter_config_linha(args.linha)
    series = {}
    total_descartados = 0
    for p in pastas:
        dados, desc = ler_metrica_pasta(p, args.linha, divisor)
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
