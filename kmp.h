#ifndef KMP_H
#define KMP_H

#include <stddef.h>

/*
 * Busca todas as ocorrencias de padrao[0..m-1] em texto[0..n-1].
 *
 * posicoes: vetor onde sao guardados os indices (base 0) das ocorrencias.
 *           Pode ser NULL se max_posicoes for 0.
 * max_posicoes: capacidade do vetor posicoes.
 *
 * Retorna o total de ocorrencias (pode ser maior que max_posicoes),
 * ou -1 se faltar memoria.
 */
long kmp_buscar(const char *texto, size_t n,
                const char *padrao, size_t m,
                size_t *posicoes, size_t max_posicoes);

#endif
