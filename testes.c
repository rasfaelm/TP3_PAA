#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "kmp.h"
#include "bmh.h"
#include "cifra.h"
#include "Frequencia.h"

int main(void) {
    size_t pos[16];
    const char *texto = "aaaaa";

    long n1 = kmp_buscar(texto, strlen(texto), "aa", 2, pos, 16);
    assert(n1 == 4 && pos[0] == 0 && pos[3] == 3);

    long n2 = bmh_buscar(texto, strlen(texto), "aa", 2, pos, 16);
    assert(n2 == 4 && pos[0] == 0 && pos[3] == 3);

    assert(kmp_buscar("abcdef", 6, "xyz", 3, NULL, 0) == 0);
    assert(bmh_buscar("abcdef", 6, "xyz", 3, NULL, 0) == 0);
    assert(cifra_char(cifra_char('a', 5, MODO_LETRAS), -5, MODO_LETRAS) == 'a');
    assert(cifra_char(cifra_char('Z', 29, MODO_LETRAS), -29, MODO_LETRAS) == 'Z');

    {
        double padrao[26], observado[26] = {0};
        int chave = 7;
        InicializaFreqP(padrao);

        /* Cria distribuicao cifrada coerente com deslocamento +7. */
        for (int i = 0; i < 26; i++) 
            observado[(i + chave) % 26] = padrao[i];

        assert(PossivelChave(observado, padrao) == chave);
    }
    
    puts("Todos os testes automatizados passaram.");
    return 0;
}
