#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <sys/stat.h>
#include "cifra.h"

/* Alfabeto do MODO_ASCII (estendido), numerado de 0 a 190:
     indices  0..94  -> U+0020..U+007E  (ASCII imprimivel)
     indices 95..190 -> U+00A0..U+00FF  (Latin-1: á é ã ç ñ ü ... e simbolos)  */
#define ASCII_INI  32
#define ASCII_FIM  126
#define LATIN_INI  160
#define LATIN_FIM  255
#define N_ASCII    (ASCII_FIM - ASCII_INI + 1)    /* 95  */
#define N_LATIN    (LATIN_FIM - LATIN_INI + 1)    /* 96  */

/* módulo para normalizar valores negativos */
static int mod(int a, int n) {
    int r = a % n;
    return (r < 0) ? r + n : r;
}

int tamanho_alfabeto(Modo modo) {
    return (modo == MODO_LETRAS) ? 26 : (N_ASCII + N_LATIN);
}

/* codigo do caractere -> posicao no alfabeto (ou -1 se nao pertence) */
static int cp_para_indice(unsigned int cp) {
    if (cp >= ASCII_INI && cp <= ASCII_FIM) return (int)(cp - ASCII_INI);
    if (cp >= LATIN_INI && cp <= LATIN_FIM) return N_ASCII + (int)(cp - LATIN_INI);
    return -1;
}

/* posicao no alfabeto -> codigo do caractere */
static unsigned int indice_para_cp(int i) {
    return (i < N_ASCII) ? (unsigned int)(ASCII_INI + i)
                         : (unsigned int)(LATIN_INI + (i - N_ASCII));
}

unsigned int cifra_char(unsigned int c, int x, Modo modo) {
    int n = tamanho_alfabeto(modo);
    int d = mod(x, n);   /* deslocamento ja normalizado em 0..n-1 */

    if (modo == MODO_LETRAS) {
        if (c >= 'a' && c <= 'z') return 'a' + (c - 'a' + d) % n;
        if (c >= 'A' && c <= 'Z') return 'A' + (c - 'A' + d) % n;
        return c;
    }

    /* MODO_ASCII: desloca dentro do alfabeto estendido */
    int i = cp_para_indice(c);
    if (i < 0) return c;
    return indice_para_cp((i + d) % n);
}

/* Grava um codigo (0..255) na saida como UTF-8 (1 ou 2 bytes). */
static void escrever_cp(FILE *f, unsigned int cp) {
    if (cp < 0x80) {
        fputc((int)cp, f);
    } else {
        fputc(0xC0 | (cp >> 6), f);      /* byte inicial: 110xxxxx */
        fputc(0x80 | (cp & 0x3F), f);    /* continuacao:  10xxxxxx */
    }
}

/* Funcao interna: aplica o deslocamento 'x' em todo o arquivo.
   O arquivo e lido como UTF-8: letras acentuadas ocupam 2 bytes (0xC2/0xC3 +
   continuacao), entao juntamos os 2 bytes em UM caractere antes de deslocar.
   Qualquer byte que nao se encaixe nisso (emojis, outras codificacoes...)
   e copiado sem alteracao. */
static int processar_arquivo(const char *entrada, const char *saida, int x, Modo modo) {
    struct stat st_in, st_out;
    FILE *fin, *fout;
    int erro = 0;
    if (!entrada || !saida || strcmp(entrada, saida) == 0) return -1;
    /* Tambem impede sobrescrita quando caminhos diferentes apontam ao mesmo arquivo. */
    if (stat(entrada, &st_in) == 0 && stat(saida, &st_out) == 0 && st_in.st_ino != 0 && st_out.st_ino != 0 && st_in.st_dev == st_out.st_dev && st_in.st_ino == st_out.st_ino) {
        return -1;
    }
    fin = fopen(entrada, "rb");
    if (!fin) return -1;

    fout = fopen(saida, "wb");
    if (!fout) { fclose(fin); return -1; }

    int c;
    while ((c = fgetc(fin)) != EOF) {
        unsigned int cp;

        if (c < 0x80) {
            cp = (unsigned int)c;                       /* ASCII puro */
        } else if (c == 0xC2 || c == 0xC3) {            /* U+0080..U+00FF */
            int c2 = fgetc(fin);
            if (c2 != EOF && (c2 & 0xC0) == 0x80) {
                cp = ((unsigned int)(c & 0x1F) << 6) | (unsigned int)(c2 & 0x3F);
            } else {                                    /* sequencia invalida */
                if (c2 != EOF) ungetc(c2, fin);
                if (fputc(c, fout) == EOF) erro = 1;
                continue;
            }
        } else {
            if (fputc(c, fout) == EOF) erro = 1;         /* fora do alfabeto: copia */
            continue;
        }

        escrever_cp(fout, cifra_char(cp, x, modo));
        if (ferror(fout)) erro = 1;
    }
    if (ferror(fin)) erro = 1;
    if (fclose(fin) != 0) erro = 1;
    if (fclose(fout) != 0) erro = 1;
    return erro ? -1 : 0;
}

int criptografar_arquivo(const char *entrada, const char *saida, int x, Modo modo) {
    return processar_arquivo(entrada, saida, x, modo);
}

int descriptografar_arquivo(const char *entrada, const char *saida, int x, Modo modo) {
    /* descriptografar = deslocar no sentido contrario.
       Usa mod antes de negar para evitar problema com INT_MIN. */
    int d = mod(x, tamanho_alfabeto(modo));
    return processar_arquivo(entrada, saida, -d, modo);
}

int gerar_chave_aleatoria(Modo modo) {
    static int semeado = 0;
    if (!semeado) { srand((unsigned)time(NULL)); semeado = 1; }
    int n = tamanho_alfabeto(modo);

    /* rand() so garante 15 bits (RAND_MAX pode ser 32767, como no MinGW),
       entao juntamos dois sorteios de 15 bits: chave de 0 ate 2^30 - 1
       (cerca de 1 bilhao). Como a chave e normalizada com mod, qualquer
       valor funciona. Repete se a chave equivaler a 0 (nao mudaria nada). */
    int chave;
    do {
        chave = ((rand() & 0x7FFF) << 15) | (rand() & 0x7FFF);
    } while (mod(chave, n) == 0);
    return chave;
}

int exibir_arquivo(const char *caminho) {
    FILE *f = fopen(caminho, "rb");
    if (!f) return -1;
    int c;
    while ((c = fgetc(f)) != EOF) putchar(c);
    fclose(f);
    return 0;
}