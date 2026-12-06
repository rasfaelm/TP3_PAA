#include "cronometro.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kmp.h"
#include "bmh.h"

#define AMOSTRAS_PADRAO 30

typedef long (*FuncaoBusca)(const char *, size_t, const char *, size_t, size_t *, size_t);

/* Evita que o compilador descarte as chamadas cujo resultado nao e usado. */
static volatile long sumidouro;

static char *gerar_texto(size_t n)
{
    static const char alfabeto[] = "aabccddeefghiiijkllmnoooprrsstuuv";
    char *texto = (char *)malloc(n + 1);
    unsigned int estado = 123456789u;
    size_t i;

    if (!texto)
        return NULL;

    for (i = 0; i < n; i++) {
        estado = estado * 1103515245u + 12345u;
        texto[i] = alfabeto[(estado >> 16) % (sizeof alfabeto - 1)];
    }

    texto[n] = '\0';
    return texto;
}

/* Tempo medio por chamada (ms) de um lote de 'repeticoes' chamadas. */
static double medir_lote(FuncaoBusca f, const char *t, size_t n, const char *p, size_t m, int repeticoes)
{
    Marca ini, fim;
    long acumulado = 0;
    int i;

    ini = marca_agora();
    for (i = 0; i < repeticoes; i++)
        acumulado += f(t, n, p, m, NULL, 0);
    fim = marca_agora();

    sumidouro += acumulado;
    return marca_decorrido_ms(ini, fim) / repeticoes;
}

int main(int argc, char **argv)
{
    const size_t tamanhos[] = {1000, 10000, 100000, 1000000};
    const char *padrao_encontrado = "algoritmo";
    const char *padrao_ausente = "ZZZPADRAO";
    const char *caminho = argc > 1 ? argv[1] : "dados/benchmark_busca.csv";
    int amostras = argc > 2 ? atoi(argv[2]) : AMOSTRAS_PADRAO;
    FILE *csv;
    size_t s;

    if (amostras < 2) {
        fprintf(stderr, "Use pelo menos 2 amostras (necessario para o desvio padrao).\n");
        return 1;
    }

    csv = fopen(caminho, "w");
    if (!csv) {
        perror(caminho);
        fprintf(stderr, "O diretorio do arquivo existe? (make benchmark o cria)\n");
        return 1;
    }

    fprintf(csv, "algoritmo,tamanho_texto,tamanho_padrao,padrao_encontrado," "amostra,repeticoes_por_amostra,ocorrencias,tempo_ms\n");

    for (s = 0; s < sizeof tamanhos / sizeof tamanhos[0]; s++) {
        size_t n = tamanhos[s];
        int repeticoes = n <= 1000 ? 1000 : n <= 10000 ? 200 : n <= 100000 ? 30 : 5;
        char *texto = gerar_texto(n);
        double *t_kmp, *t_bmh;
        int caso;

        if (!texto) {
            fclose(csv);
            return 1;
        }

        /* Insere o padrao no fim para garantir um caso positivo reproduzivel. */
        if (n >= strlen(padrao_encontrado))
            memcpy(texto + n - strlen(padrao_encontrado), padrao_encontrado, strlen(padrao_encontrado));

        t_kmp = (double *)malloc((size_t)amostras * sizeof *t_kmp);
        t_bmh = (double *)malloc((size_t)amostras * sizeof *t_bmh);
        if (!t_kmp || !t_bmh) {
            free(t_kmp); free(t_bmh); free(texto); fclose(csv);
            return 1;
        }

        for (caso = 0; caso < 2; caso++) {
            const char *p = caso == 0 ? padrao_encontrado : padrao_ausente;
            size_t m = strlen(p);
            long oc_kmp = kmp_buscar(texto, n, p, m, NULL, 0);
            long oc_bmh = bmh_buscar(texto, n, p, m, NULL, 0);
            int a;

            if (oc_kmp != oc_bmh) {
                fprintf(stderr, "ERRO: KMP (%ld) e BMH (%ld) discordam (n=%zu, padrao=%s)\n",
                        oc_kmp, oc_bmh, n, p);
                free(t_kmp); free(t_bmh); free(texto); fclose(csv);
                return 1;
            }

            /* Aquecimento: um lote por algoritmo, descartado. */
            (void)medir_lote(kmp_buscar, texto, n, p, m, repeticoes);
            (void)medir_lote(bmh_buscar, texto, n, p, m, repeticoes);

            for (a = 0; a < amostras; a++) {
                if (a % 2 == 0) {
                    t_kmp[a] = medir_lote(kmp_buscar, texto, n, p, m, repeticoes);
                    t_bmh[a] = medir_lote(bmh_buscar, texto, n, p, m, repeticoes);
                } else {
                    t_bmh[a] = medir_lote(bmh_buscar, texto, n, p, m, repeticoes);
                    t_kmp[a] = medir_lote(kmp_buscar, texto, n, p, m, repeticoes);
                }
            }

            for (a = 0; a < amostras; a++)
                fprintf(csv, "KMP,%zu,%zu,%s,%d,%d,%ld,%.9f\n",
                        n, m, caso == 0 ? "sim" : "nao", a + 1, repeticoes, oc_kmp, t_kmp[a]);
            for (a = 0; a < amostras; a++)
                fprintf(csv, "BMH,%zu,%zu,%s,%d,%d,%ld,%.9f\n",
                        n, m, caso == 0 ? "sim" : "nao", a + 1, repeticoes, oc_bmh, t_bmh[a]);
        }

        free(t_kmp);
        free(t_bmh);
        free(texto);
    }

    fclose(csv);
    printf("Benchmark concluido (%d amostras por configuracao). Resultados salvos em %s\n",
           amostras, caminho);
    return 0;
}
