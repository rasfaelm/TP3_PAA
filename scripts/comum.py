from __future__ import annotations

import math
import sys
from pathlib import Path

import numpy as np
import pandas as pd

RAIZ = Path(__file__).resolve().parent.parent
DADOS = RAIZ / "dados"
RESULTADOS = RAIZ / "resultados"
TABELAS = RESULTADOS / "tabelas"

CSV_BUSCA = DADOS / "benchmark_busca.csv"
CSV_CIFRA = DADOS / "benchmark_cifra.csv"

ALGORITMOS = ["KMP", "BMH"]
CENARIOS = {"sim": "Padrão encontrado", "nao": "Padrão não encontrado"}

COLUNAS_BUSCA = {
    "algoritmo", "tamanho_texto", "tamanho_padrao", "padrao_encontrado",
    "amostra", "repeticoes_por_amostra", "ocorrencias", "tempo_ms",
}

COLUNAS_CIFRA = {
    "experimento", "modo", "inclui_es_arquivo", "tamanho_texto", "amostra",
    "repeticoes_por_amostra", "tempo_ms", "chave_real", "chave_estimada",
}

def configurar_saida() -> None:
    for fluxo in (sys.stdout, sys.stderr):
        try:
            fluxo.reconfigure(encoding="utf-8")
        except (AttributeError, ValueError):
            pass

def criar_pastas() -> None:
    for pasta in (DADOS, RESULTADOS, TABELAS):
        pasta.mkdir(parents=True, exist_ok=True)

def _ler(caminho: Path, colunas: set[str], comando: str) -> pd.DataFrame:
    
    if not caminho.exists():
        raise SystemExit(f"Arquivo não encontrado: {caminho}\nExecute `{comando}` primeiro.")
    
    df = pd.read_csv(caminho)
    faltando = colunas - set(df.columns)
    
    if faltando:
        raise SystemExit(f"{caminho.name}: colunas ausentes {sorted(faltando)}. " f"O CSV foi gerado por uma versão antiga do benchmark? Rode `{comando}`.")
    
    return df

def carregar_busca() -> pd.DataFrame:
    df = _ler(CSV_BUSCA, COLUNAS_BUSCA, "make benchmark")
    validar_busca(df)
    return df

def carregar_cifra() -> pd.DataFrame | None:
    if not CSV_CIFRA.exists():
        return None
    
    return _ler(CSV_CIFRA, COLUNAS_CIFRA, "make benchmark-cifra")

def validar_busca(df: pd.DataFrame) -> None:
    chaves = ["tamanho_texto", "padrao_encontrado"]
    
    for nome, grupo in df.groupby(chaves):
        por_alg = grupo.groupby("algoritmo")
        
        if set(por_alg.groups) != set(ALGORITMOS):
            raise SystemExit(f"Configuração {nome} não tem os dois algoritmos.")
       
        if por_alg["amostra"].count().nunique() != 1:
            raise SystemExit(f"Configuração {nome}: número de amostras difere entre algoritmos.")
        
        if por_alg["repeticoes_por_amostra"].first().nunique() != 1:
            raise SystemExit(f"Configuração {nome}: repetições por amostra diferem entre algoritmos.")
        
        if por_alg["ocorrencias"].first().nunique() != 1:
            raise SystemExit(f"Configuração {nome}: KMP e BMH acharam números diferentes de ocorrências.")
    
    if (df["tempo_ms"] <= 0).any():
        raise SystemExit("Há medições com tempo <= 0 (resolução do relógio insuficiente).")

def estatisticas(df: pd.DataFrame, chaves: list[str]) -> pd.DataFrame:
    g = df.groupby(chaves, sort=True)["tempo_ms"]
   
    res = pd.DataFrame({
        "n_amostras": g.count(),
        "tempo_medio_ms": g.mean(),
        "mediana_ms": g.median(),
        "minimo_ms": g.min(),
        "maximo_ms": g.max(),
        "desvio_padrao_ms": g.std(ddof=1),
    })
   
    res["repeticoes_por_amostra"] = df.groupby(chaves)["repeticoes_por_amostra"].first()
    res["total_chamadas"] = res["n_amostras"] * res["repeticoes_por_amostra"]
    res["coef_variacao"] = res["desvio_padrao_ms"] / res["tempo_medio_ms"]
   
    return res.reset_index()

def estatisticas_busca(df: pd.DataFrame) -> pd.DataFrame:
    return estatisticas(df, ["padrao_encontrado", "tamanho_texto", "algoritmo"])

def expoente_empirico(tamanhos, tempos) -> float:
    return float(np.polyfit(np.log(np.asarray(tamanhos, float)), np.log(np.asarray(tempos, float)), 1)[0])

# formatação
def fmt_ms(v: float, sig: int = 4) -> str:
    if v is None or (isinstance(v, float) and math.isnan(v)):
        return "—"
    if v == 0:
        return "0"
    
    casas = max(0, sig - 1 - math.floor(math.log10(abs(v))))
    
    return f"{v:.{casas}f}"

def fmt_int(v) -> str:
    return f"{int(v):,}".replace(",", ".")

def fmt_razao(v: float) -> str:
    return f"{v:.2f}×"

def fmt_pct(v: float) -> str:
    return f"{100 * v:.1f}%"

# saída de tabelas
def tabela_markdown(df: pd.DataFrame, alinhar_direita: set[str] | None = None) -> str:
    if alinhar_direita is None:
        # colunas numéricas (valores começam com dígito, "—" ou "-") ficam à direita
        def numerica(col) -> bool:
            return all(str(x)[:1].isdigit() or str(x)[:1] in "—-" for x in df[col])
        alinhar_direita = {col for col in df.columns if numerica(col)}
    
    cab = "| " + " | ".join(str(c) for c in df.columns) + " |"
    sep = "|" + "|".join("---:" if c in alinhar_direita else "---" for c in df.columns) + "|"
    linhas = ["| " + " | ".join(str(x) for x in linha) + " |" for linha in df.itertuples(index=False)]
    
    return "\n".join([cab, sep, *linhas])


def tabela_png(df: pd.DataFrame, caminho: Path, titulo: str, nota: str = "") -> None:
    import textwrap

    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt

    n_lin, n_col = df.shape
    largura = max(6.5, 1.35 * n_col)
    nota_fmt = textwrap.fill(nota, width=int(largura * 16)) if nota else ""
    n_linhas_nota = nota_fmt.count("\n") + 1 if nota else 0
    altura = 0.7 + 0.27 * (n_lin + 1) + 0.16 * n_linhas_nota
    fig, ax = plt.subplots(figsize=(largura, altura))
    
    ax.axis("off")
    ax.set_title(titulo, fontsize=10, fontweight="bold", pad=6)
    
    tab = ax.table(cellText=df.values.tolist(), colLabels=list(df.columns), loc="upper center", cellLoc="right", colLoc="center")
    tab.auto_set_font_size(False)
    tab.set_fontsize(8)
    tab.auto_set_column_width(list(range(n_col)))
    tab.scale(1, 1.3)

    # colunas de texto (valores que não começam com dígito ou "—") alinhadas à esquerda
    texto = [j for j, col in enumerate(df.columns) if not all(str(x)[:1].isdigit() or str(x)[:1] == "—" for x in df[col])]
    
    for (lin, col), cel in tab.get_celld().items():
        cel.set_edgecolor("#999999")
        cel.set_linewidth(0.5)
        
        if lin == 0:
            cel.set_facecolor("#E6E6E6") 
            cel.set_text_props(fontweight="bold")
        
        else:
            if lin % 2 == 0:
                cel.set_facecolor("#F7F7F7")
            
            if col in texto:
                cel.set_text_props(ha="left")
                cel._loc = "left"
    if nota:
        
        # posiciona a nota logo abaixo da tabela, alinhada à sua borda esquerda
        fig.canvas.draw()
        caixa = tab.get_window_extent(fig.canvas.get_renderer()).transformed(fig.transFigure.inverted())
        fig.text(caixa.x0, caixa.y0 - 0.02, nota_fmt, fontsize=6.5, ha="left", va="top")
    
    fig.savefig(caminho, dpi=300, bbox_inches="tight", pad_inches=0.1)
    plt.close(fig)
