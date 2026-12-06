#include "bmh.h"

#define TAM_ALFABETO 256

// Monta a tabela de deslocamentos
static void calcular_deslocamentos(const char *padrao, size_t m,
                                   size_t *tabela)
{
    // Comeca com o tamanho do padrao
    for (size_t i = 0; i < TAM_ALFABETO; i++)
        tabela[i] = m;

    // Ajusta os valores sem incluir a ultima letra
    for (size_t i = 0; i < m - 1; i++)
        tabela[(unsigned char)padrao[i]] = m - 1 - i;
}

long bmh_buscar(const char *texto, size_t n,
                const char *padrao, size_t m,
                size_t *posicoes, size_t max_posicoes)
{
    if (m == 0 || m > n)
        return 0;

    size_t tabela[TAM_ALFABETO];
    calcular_deslocamentos(padrao, m, tabela);

    long total = 0;
    size_t i = 0; // Inicio da busca

    while (i <= n - m) {
        size_t j = m;

        // Compara de tras para frente
        while (j > 0 && texto[i + j - 1] == padrao[j - 1])
            j--;

        // Guarda a posicao encontrada
        if (j == 0) {
            if (posicoes != NULL && (size_t)total < max_posicoes)
                posicoes[total] = i;
            total++;
        }

        // Avanca de acordo com a tabela
        i += tabela[(unsigned char)texto[i + m - 1]];
    }

    return total;
}
