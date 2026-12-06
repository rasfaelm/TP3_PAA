#include <stdlib.h>
#include "kmp.h"

/*
 * Tabela de falha (LPS): lps[i] e o tamanho do maior prefixo proprio de
 * padrao[0..i] que tambem e sufixo desse trecho.
 */
static void calcular_lps(const char *padrao, size_t m, size_t *lps)
{
    size_t k = 0; /* tamanho do prefixo casado ate agora */

    lps[0] = 0;
    for (size_t i = 1; i < m; i++) {
        while (k > 0 && padrao[i] != padrao[k])
            k = lps[k - 1];
        if (padrao[i] == padrao[k])
            k++;
        lps[i] = k;
    }
}

long kmp_buscar(const char *texto, size_t n,
                const char *padrao, size_t m,
                size_t *posicoes, size_t max_posicoes)
{
    if (m == 0 || m > n)
        return 0;

    size_t *lps = malloc(m * sizeof *lps);
    if (lps == NULL)
        return -1;
    calcular_lps(padrao, m, lps);

    long total = 0;
    size_t q = 0; /* quantos caracteres do padrao ja casaram */

    /* o indice i do texto nunca volta atras */
    for (size_t i = 0; i < n; i++) {
        while (q > 0 && texto[i] != padrao[q])
            q = lps[q - 1];
        if (texto[i] == padrao[q])
            q++;
        if (q == m) {
            if (posicoes != NULL && (size_t)total < max_posicoes)
                posicoes[total] = i + 1 - m;
            total++;
            q = lps[q - 1]; /* permite ocorrencias sobrepostas */
        }
    }

    free(lps);
    return total;
}
