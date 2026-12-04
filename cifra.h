#ifndef CIFRA_H
#define CIFRA_H

/* Modos da cifra de deslocamento */
typedef enum {
    MODO_LETRAS = 0,  /* so letras a-z / A-Z, modulo 26 (modo principal)      */
    MODO_ASCII  = 1   /* ASCII estendido (modo extra): ASCII imprimivel (32-126)
                         + Latin-1 (160-255: acentos, cedilha, etc.), modulo 191 */
} Modo;

/* Tamanho do "alfabeto" de cada modo (26 ou 191) */
int tamanho_alfabeto(Modo modo);

/* Desloca um caractere (codigo Unicode/Latin-1, nao byte) em x posicoes.
   Caracteres fora do alfabeto do modo (\n, \t, emojis, etc.) voltam iguais. */
unsigned int cifra_char(unsigned int c, int x, Modo modo);

/* Criptografa 'entrada' com a chave x e grava em 'saida'.*/
int criptografar_arquivo(const char *entrada, const char *saida, int x, Modo modo);

/* Descriptografa 'entrada' com a chave x e grava em 'saida'*/
int descriptografar_arquivo(const char *entrada, const char *saida, int x, Modo modo);

/* sorteia uma chave grande (ate ~1 bilhao) que nao equivale a 0 no modo.
   O efeito real da chave e (chave mod tamanho_alfabeto). */
int gerar_chave_aleatoria(Modo modo);

/* Imprime o conteudo de um arquivo na tela.*/
int exibir_arquivo(const char *caminho);

#endif