from __future__ import annotations

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
from matplotlib.ticker import FuncFormatter

import comum as c

DPI = 300

ESTILO = {
    "KMP": dict(color="#1f5fa8", marker="o", linestyle="-"),
    "BMH": dict(color="#d9731a", marker="s", linestyle="--"),
}

JUSTIFICATIVA_LOG = ("Escalas logarítmicas nos dois eixos: o tamanho do texto e o tempo variam por várias ordens de " "grandeza, e em escala linear os tamanhos menores seriam ilegíveis. Os valores plotados são os " "medidos; na escala log–log, crescimento linear aparece como reta de inclinação ≈ 1.")

plt.rcParams.update({
    "font.size": 10, "axes.titlesize": 11, "axes.labelsize": 10, "legend.fontsize": 9,
    "axes.grid": True, "axes.grid.which": "both", "grid.alpha": 0.35, "grid.linewidth": 0.5,
    "figure.dpi": 100, "savefig.dpi": DPI, "font.family": "DejaVu Sans",
})

def fmt_milhar(v, _pos=None):
    return c.fmt_int(v) if v >= 1 else f"{v:g}"

def fmt_tempo_eixo(v, _pos=None):
    return f"{v:g}"

def rodape(fig, texto: str) -> None:
    import textwrap
    fig.text(0.5, 0.01, textwrap.fill(texto, 105), ha="center", va="bottom", fontsize=7.5, style="italic")

def preparar_eixo_loglog(ax, tamanhos) -> None:
    ax.set_xscale("log")
    ax.set_yscale("log")
    ax.set_xticks(tamanhos)
    ax.xaxis.set_major_formatter(FuncFormatter(fmt_milhar))
    ax.xaxis.set_minor_formatter(FuncFormatter(lambda *_: ""))
    ax.yaxis.set_major_formatter(FuncFormatter(fmt_tempo_eixo))
    ax.set_xlabel("Tamanho do texto (número de caracteres)")
    ax.set_ylabel("Tempo médio por busca (ms)")

def sub(est, cod, alg):
    return est[(est.padrao_encontrado == cod) & (est.algoritmo == alg)].sort_values("tamanho_texto")

def grafico_cenario(est, cod: str, arquivo: str, titulo: str) -> None:
    tamanhos = sorted(est.tamanho_texto.unique())
    fig, ax = plt.subplots(figsize=(7.0, 4.9))

    for alg in c.ALGORITMOS:
        s = sub(est, cod, alg)
        ax.plot(s.tamanho_texto, s.tempo_medio_ms, label=alg, linewidth=1.8, markersize=6, **ESTILO[alg])
   
    preparar_eixo_loglog(ax, tamanhos)
    
    ax.set_title(titulo)
    ax.legend(title="Algoritmo", loc="upper left")
    n_am = int(est.n_amostras.iloc[0])
    ax.text(0.98, 0.04, f"média de {n_am} amostras por ponto", transform=ax.transAxes, ha="right", fontsize=8, color="#444444")
    fig.tight_layout(rect=[0, 0.09, 1, 1])
    
    rodape(fig, JUSTIFICATIVA_LOG)
    
    fig.savefig(c.RESULTADOS / arquivo, dpi=DPI)
    plt.close(fig)
    
    print(f"  {arquivo}")


def grafico_comparacao_geral(est) -> None:
    tamanhos = sorted(est.tamanho_texto.unique())
    
    x = np.arange(len(tamanhos))
    larg = 0.38
    fig, axes = plt.subplots(1, 2, figsize=(10.0, 4.9), sharey=True)
    
    for ax, (cod, rotulo) in zip(axes, c.CENARIOS.items()):
        for i, alg in enumerate(c.ALGORITMOS):

            s = sub(est, cod, alg)
            barras = ax.bar(x + (i - 0.5) * larg, s.tempo_medio_ms, larg, label=alg, color=ESTILO[alg]["color"], edgecolor="black", linewidth=0.5, hatch="" if alg == "KMP" else "//")
            
            for b, v in zip(barras, s.tempo_medio_ms):
                ax.annotate(c.fmt_ms(v, 3), (b.get_x() + b.get_width() / 2, v), xytext=(0, 2), textcoords="offset points", ha="center", va="bottom", fontsize=6.5, rotation=90)
        
        ax.set_yscale("log")
        ax.set_xticks(x)
        ax.set_xticklabels([c.fmt_int(t) for t in tamanhos])
        ax.set_xlabel("Tamanho do texto (caracteres)")
        ax.set_title(rotulo)
        ax.yaxis.set_major_formatter(FuncFormatter(fmt_tempo_eixo))
        ax.set_axisbelow(True)
        ax.grid(axis="x", visible=False)
    
    axes[0].set_ylabel("Tempo médio por busca (ms)")
    axes[0].legend(title="Algoritmo", loc="upper left")
    
    ymin, ymax = axes[0].get_ylim()
    
    axes[0].set_ylim(ymin, ymax * 4)  # folga para os rótulos
    
    fig.suptitle("Comparação geral: tempo médio de KMP e BMH por tamanho de texto", fontweight="bold")
    fig.tight_layout(rect=[0, 0.09, 1, 0.96])
    
    rodape(fig, "Eixo y em escala logarítmica (os tempos cobrem quatro ordens de grandeza); por isso o comprimento " "das barras não é proporcional ao valor — consulte os rótulos numéricos. Os dois painéis usam o mesmo eixo y.")
    
    fig.savefig(c.RESULTADOS / "comparacao_geral.png", dpi=DPI)
    plt.close(fig)
    
    print("  comparacao_geral.png")


def grafico_variabilidade(df, est) -> None:

    tamanhos = sorted(est.tamanho_texto.unique())
    x = np.arange(len(tamanhos))
    desloc = {"KMP": -0.12, "BMH": 0.12}
    fig, axes = plt.subplots(1, 2, figsize=(10.0, 4.9), sharey=True)

    for ax, (cod, rotulo) in zip(axes, c.CENARIOS.items()):
        for alg in c.ALGORITMOS:

            s = sub(est, cod, alg)
            ns = 1e6 / s.tamanho_texto.to_numpy()
            media, dp = s.tempo_medio_ms.to_numpy() * ns, s.desvio_padrao_ms.to_numpy() * ns
            bruto = df[(df.padrao_encontrado == cod) & (df.algoritmo == alg)]
            pos = x[[tamanhos.index(t) for t in bruto.tamanho_texto]] + desloc[alg]

            ax.scatter(pos, bruto.tempo_ms * 1e6 / bruto.tamanho_texto, s=9, alpha=0.28, color=ESTILO[alg]["color"], linewidths=0, zorder=2)
            ax.errorbar(x + desloc[alg], media, yerr=dp, label=f"{alg} (média ± desvio padrão)", fmt=ESTILO[alg]["marker"], color=ESTILO[alg]["color"], capsize=5, elinewidth=1.6, markersize=7, markeredgecolor="black", markeredgewidth=0.6, zorder=3)
       
        ax.set_xticks(x)
        ax.set_xticklabels([c.fmt_int(t) for t in tamanhos])
        ax.set_xlabel("Tamanho do texto (caracteres)")
        ax.set_title(rotulo)
        ax.set_ylim(bottom=0)

    axes[0].set_ylabel("Tempo médio por caractere (ns)")
    axes[0].legend(loc="lower right", fontsize=8)
    fig.suptitle("Variabilidade das medições: média ± 1 desvio padrão (KMP e BMH)", fontweight="bold")
    
    cv = est.coef_variacao

    texto = ("Pontos claros: amostras individuais (cada uma é a média de um lote de chamadas). Barras: desvio padrão "
             f"amostral entre as amostras (coeficiente de variação de {100 * cv.min():.1f}% a {100 * cv.max():.1f}%). "
             "Eixo y linear, com o tempo normalizado pelo tamanho do texto (tempo ÷ n): em escala log–log as barras "
             "ficariam menores que os marcadores. A normalização não altera a comparação entre os algoritmos.")
    
    fig.tight_layout(rect=[0, 0.1, 1, 0.96])
    
    rodape(fig, texto)
    
    fig.savefig(c.RESULTADOS / "variabilidade.png", dpi=DPI)
    plt.close(fig)
    
    print("  variabilidade.png")


def main() -> None:
    c.configurar_saida()
    c.criar_pastas()
    df = c.carregar_busca()
    est = c.estatisticas_busca(df)
    print("Gerando gráficos (300 DPI)...")
    grafico_cenario(est, "sim", "busca_encontrado.png", "Busca com padrão encontrado: tempo médio de KMP e BMH")
    grafico_cenario(est, "nao", "busca_nao_encontrado.png", "Busca com padrão não encontrado: tempo médio de KMP e BMH")
    grafico_comparacao_geral(est)
    grafico_variabilidade(df, est)
    print(f"Pronto. Gráficos em {c.RESULTADOS}")


if __name__ == "__main__":
    main()
