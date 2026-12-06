from __future__ import annotations

import numpy as np
import pandas as pd

import comum as c

NOTA_TEMPO = ("Tempos em milissegundos (ms), por chamada. Cada amostra é a média de um lote de chamadas; " "média, mediana e desvio padrão (amostral) são calculados sobre as amostras.")


def salvar(nome: str, numerica: pd.DataFrame, apresentacao: pd.DataFrame, titulo: str, nota: str, csv: bool = True) -> None:
    if csv:
        numerica.to_csv(c.DADOS / f"{nome}.csv", index=False, encoding="utf-8")
    
    md = f"### {titulo}\n\n{c.tabela_markdown(apresentacao)}\n\n*{nota}*\n"
    (c.TABELAS / f"{nome}.md").write_text(md, encoding="utf-8")
    c.tabela_png(apresentacao, c.TABELAS / f"{nome}.png", titulo, nota)
    print(f"  {nome}: CSV/MD/PNG")


#  busca
def tabela_geral(df: pd.DataFrame) -> None:
    est = c.estatisticas(df, ["algoritmo", "tamanho_texto"])
    est["algoritmo"] = pd.Categorical(est["algoritmo"], c.ALGORITMOS, ordered=True)
    est = est.sort_values(["algoritmo", "tamanho_texto"]).reset_index(drop=True)
    est["algoritmo"] = est["algoritmo"].astype(str)
    numerica = est[["algoritmo", "tamanho_texto", "n_amostras", "tempo_medio_ms", "mediana_ms", "desvio_padrao_ms"]]
    
    apres = pd.DataFrame({
        "Algoritmo": est["algoritmo"],
        "Tamanho do texto": est["tamanho_texto"].map(c.fmt_int),
        "Tempo médio (ms)": est["tempo_medio_ms"].map(c.fmt_ms),
        "Mediana (ms)": est["mediana_ms"].map(c.fmt_ms),
        "Desvio padrão (ms)": est["desvio_padrao_ms"].map(c.fmt_ms),
    })

    nota = ("Reúne as amostras dos dois cenários (padrão encontrado e não encontrado) em cada linha; " "por isso o desvio padrão inclui a diferença entre cenários. Veja a Tabela 2 para o detalhe. " + NOTA_TEMPO)
    salvar("tabela_geral", numerica, apres, "Tabela 1 — Comparação geral dos algoritmos", nota)


def tabela_ocorrencia(df: pd.DataFrame) -> None:
    est = c.estatisticas_busca(df)
    blocos_md = []
    for cod, rotulo in c.CENARIOS.items():
        sub = est[est["padrao_encontrado"] == cod]
        k = sub[sub.algoritmo == "KMP"].set_index("tamanho_texto")
        b = sub[sub.algoritmo == "BMH"].set_index("tamanho_texto")
        
        numerica = pd.DataFrame({
            "tamanho_texto": k.index,
            "kmp_tempo_medio_ms": k["tempo_medio_ms"].values,
            "kmp_mediana_ms": k["mediana_ms"].values,
            "kmp_desvio_padrao_ms": k["desvio_padrao_ms"].values,
            "bmh_tempo_medio_ms": b["tempo_medio_ms"].values,
            "bmh_mediana_ms": b["mediana_ms"].values,
            "bmh_desvio_padrao_ms": b["desvio_padrao_ms"].values,
        })

        numerica["razao_kmp_sobre_bmh"] = numerica["kmp_tempo_medio_ms"] / numerica["bmh_tempo_medio_ms"]
        numerica["menor_tempo_medio"] = np.where(numerica["kmp_tempo_medio_ms"] < numerica["bmh_tempo_medio_ms"], "KMP", "BMH")
        
        apres = pd.DataFrame({
            "Tamanho do texto": numerica["tamanho_texto"].map(c.fmt_int),
            "KMP médio (ms)": numerica["kmp_tempo_medio_ms"].map(c.fmt_ms),
            "KMP desvio (ms)": numerica["kmp_desvio_padrao_ms"].map(c.fmt_ms),
            "BMH médio (ms)": numerica["bmh_tempo_medio_ms"].map(c.fmt_ms),
            "BMH desvio (ms)": numerica["bmh_desvio_padrao_ms"].map(c.fmt_ms),
            "KMP/BMH": numerica["razao_kmp_sobre_bmh"].map(c.fmt_razao),
            "Menor tempo médio": numerica["menor_tempo_medio"],
        })

        nome = "tabela_encontrado" if cod == "sim" else "tabela_nao_encontrado"
        nota = ("KMP/BMH é a razão entre os tempos médios (valores > 1: KMP mais lento). " "As medianas completas estão no CSV. " + NOTA_TEMPO)
        titulo = f"Tabela 2 — {rotulo}"

        salvar(nome, numerica, apres, titulo, nota)
        blocos_md.append(f"### {titulo}\n\n{c.tabela_markdown(apres)}\n")
    
    (c.TABELAS / "tabela_ocorrencia.md").write_text("## Tabela 2 — Comparação por ocorrência\n\n" + "\n".join(blocos_md) + f"\n*KMP/BMH: razão entre tempos médios. {NOTA_TEMPO}*\n", encoding="utf-8")
    print("  tabela_ocorrencia: MD (junta os dois cenários)")


def tabela_escalabilidade(df: pd.DataFrame) -> None:
    est = c.estatisticas_busca(df)
    linhas = []
    for cod in c.CENARIOS:
        for alg in c.ALGORITMOS:
            sub = est[(est.padrao_encontrado == cod) & (est.algoritmo == alg)].sort_values("tamanho_texto")
            n, t = sub["tamanho_texto"].to_numpy(float), sub["tempo_medio_ms"].to_numpy()
            for i in range(len(sub)):
                linhas.append({
                    "padrao_encontrado": cod, "algoritmo": alg,
                    "tamanho_texto": int(n[i]), "tempo_medio_ms": t[i],
                    "ns_por_caractere": t[i] * 1e6 / n[i],
                    "fator_tamanho": n[i] / n[i - 1] if i else np.nan,
                    "fator_tempo": t[i] / t[i - 1] if i else np.nan,
                    "expoente_local": (np.log(t[i] / t[i - 1]) / np.log(n[i] / n[i - 1])) if i else np.nan,
                })
    
    numerica = pd.DataFrame(linhas)
    
    apres = pd.DataFrame({
        "Cenário": numerica["padrao_encontrado"].map({"sim": "Encontrado", "nao": "Não encontrado"}),
        "Algoritmo": numerica["algoritmo"],
        "Tamanho": numerica["tamanho_texto"].map(c.fmt_int),
        "Tempo médio (ms)": numerica["tempo_medio_ms"].map(c.fmt_ms),
        "ns/caractere": numerica["ns_por_caractere"].map(lambda v: f"{v:.3f}"),
        "Fator do tempo": numerica["fator_tempo"].map(lambda v: "—" if np.isnan(v) else f"{v:.2f}×"),
        "Expoente local": numerica["expoente_local"].map(lambda v: "—" if np.isnan(v) else f"{v:.2f}"),
    })

    nota = ("Fator do tempo: tempo médio ÷ tempo médio do tamanho anterior (o texto cresce 10× a cada linha). " "Expoente local: log(fator do tempo)/log(fator do tamanho); ≈ 1 indica crescimento aproximadamente linear. " "É uma observação empírica, não uma prova de complexidade.")
    salvar("tabela_escalabilidade", numerica, apres, "Tabela 3 — Escalabilidade (crescimento do tempo com o tamanho do texto)", nota)


def resumo_estatistico(df: pd.DataFrame) -> None:
    est = c.estatisticas_busca(df)
    est["algoritmo"] = pd.Categorical(est["algoritmo"], c.ALGORITMOS, ordered=True)
    est = est.sort_values(["padrao_encontrado", "tamanho_texto", "algoritmo"], ascending=[False, True, True])
    est["algoritmo"] = est["algoritmo"].astype(str)
    est.to_csv(c.DADOS / "resumo_estatistico.csv", index=False, encoding="utf-8")
    
    apres = pd.DataFrame({
        "Cenário": est["padrao_encontrado"].map({"sim": "Encontrado", "nao": "Não encontrado"}),
        "Algoritmo": est["algoritmo"],
        "Tamanho": est["tamanho_texto"].map(c.fmt_int),
        "Médio": est["tempo_medio_ms"].map(c.fmt_ms),
        "Mediana": est["mediana_ms"].map(c.fmt_ms),
        "Mínimo": est["minimo_ms"].map(c.fmt_ms),
        "Máximo": est["maximo_ms"].map(c.fmt_ms),
        "Desvio": est["desvio_padrao_ms"].map(c.fmt_ms),
        "Amostras": est["n_amostras"].map(int),
        "Rep./amostra": est["repeticoes_por_amostra"].map(c.fmt_int),
        "Chamadas": est["total_chamadas"].map(c.fmt_int),
    })

    md = ("### Resumo estatístico completo (busca)\n\n" + c.tabela_markdown(apres) + f"\n\n*Tempos em ms. Chamadas = amostras × repetições por amostra. {NOTA_TEMPO}*\n")
    (c.TABELAS / "resumo_estatistico.md").write_text(md, encoding="utf-8")
    c.tabela_png(apres, c.TABELAS / "resumo_estatistico.png", "Resumo estatístico completo (busca)", "Tempos em ms. Chamadas = amostras × repetições por amostra.")
    print("  resumo_estatistico: CSV/MD/PNG")


# cifra (complementar)
ROTULO_EXP = {
    "criptografia_memoria": "Criptografia (memória)",
    "descriptografia_memoria": "Descriptografia (memória)",
    "criptografia_arquivo": "Criptografia (arquivo, com E/S)",
    "descriptografia_arquivo": "Descriptografia (arquivo, com E/S)",
    "analise_frequencia_arquivo": "Análise de frequência (arquivo, com E/S)",
    "frequencias_memoria": "Cálculo das frequências (memória)",
    "estimativa_chave": "Estimativa da chave (memória)",
}
GRUPOS_CIFRA = {
    "tabela_cifra_memoria": ("Tabela C1 — Cifra em memória (sem E/S) [complementar]", ["criptografia_memoria", "descriptografia_memoria"]),
    "tabela_cifra_arquivo": ("Tabela C2 — Cifra com arquivos (inclui E/S) [complementar]", ["criptografia_arquivo", "descriptografia_arquivo"]),
    "tabela_cifra_frequencia": ("Tabela C3 — Análise de frequência e estimativa da chave [complementar]", ["analise_frequencia_arquivo", "frequencias_memoria", "estimativa_chave"]),
}


def tabelas_cifra(df: pd.DataFrame) -> None:
    est = c.estatisticas(df, ["experimento", "modo", "inclui_es_arquivo", "tamanho_texto"])
    est["ns_por_caractere"] = est["tempo_medio_ms"] * 1e6 / est["tamanho_texto"]
    est.to_csv(c.DADOS / "resumo_cifra.csv", index=False, encoding="utf-8")
    
    print("  resumo_cifra: CSV")
    acertos = df[df.experimento == "estimativa_chave"].groupby("tamanho_texto")[["chave_real", "chave_estimada"]].first()

    for nome, (titulo, exps) in GRUPOS_CIFRA.items():
        sub = est[est.experimento.isin(exps)].copy()
        sub["ordem"] = sub["experimento"].map({e: i for i, e in enumerate(exps)})
        sub = sub.sort_values(["ordem", "modo", "tamanho_texto"]).reset_index(drop=True)
        
        apres = pd.DataFrame({
            "Experimento": sub["experimento"].map(ROTULO_EXP),
            "Modo": sub["modo"].map({"letras": "letras", "ascii": "ASCII estendido", "nao_se_aplica": "—"}),
            "Tamanho": sub["tamanho_texto"].map(c.fmt_int),
            "Tempo médio (ms)": sub["tempo_medio_ms"].map(c.fmt_ms),
            "Mediana (ms)": sub["mediana_ms"].map(c.fmt_ms),
            "Desvio (ms)": sub["desvio_padrao_ms"].map(c.fmt_ms),
            "ns/caractere": sub["ns_por_caractere"].map(lambda v: f"{v:.3f}"),
        })

        nota = ("EXPERIMENTO COMPLEMENTAR (não exigido pelo enunciado). " + NOTA_TEMPO)
        
        if nome == "tabela_cifra_arquivo" or "arquivo" in " ".join(exps):
            nota += (" Linhas “com E/S” incluem leitura/escrita de arquivos, pois as funções existentes " "só operam sobre arquivos.")
        
        if nome == "tabela_cifra_frequencia":
            ok = int((acertos.chave_real == acertos.chave_estimada).sum())
            nota += (f" A chave estimada coincidiu com a real em {ok} de {len(acertos)} tamanhos de texto " "(texto sintético com frequências portuguesas; não é garantia geral).")
        
        salvar(nome, sub.drop(columns=["ordem"]), apres, titulo, nota, csv=False)


def main() -> None:

    c.configurar_saida()
    c.criar_pastas()

    print("Gerando tabelas da busca (obrigatórias)...")
    busca = c.carregar_busca()

    tabela_geral(busca)
    tabela_ocorrencia(busca)
    tabela_escalabilidade(busca)
    resumo_estatistico(busca)

    cifra = c.carregar_cifra()
    if cifra is None:
        print("Experimento complementar da cifra: dados/benchmark_cifra.csv não encontrado " "(rode `make benchmark-cifra`); tabelas da cifra puladas.")
    
    else:
        print("Gerando tabelas complementares da cifra...")
        tabelas_cifra(cifra)
    
    print(f"Pronto. CSVs em {c.DADOS}, Markdown/PNG em {c.TABELAS}")


if __name__ == "__main__":
    main()
