#ifndef BMH_H
#define BMH_H

#include <stddef.h>

// Busca o padrao e retorna o total de ocorrencias.
// Guarda as posicoes a partir de 0, ate max_posicoes.
// posicoes pode ser NULL se max_posicoes for 0.
long bmh_buscar(const char *texto, size_t n,
                const char *padrao, size_t m,
                size_t *posicoes, size_t max_posicoes);

#endif
