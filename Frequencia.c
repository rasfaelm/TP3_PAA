#include "Frequencia.h"
#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <string.h>

void Minusculo(char *str) {
    if (!str) return;
    while (*str) {
        *str = (char)tolower((unsigned char)*str);
        str++;
    }
}

/* Converte sequencias UTF-8 comuns de letras acentuadas para ASCII. */
void RemoverAcentos(char *str) {
    unsigned char *src = (unsigned char *)str;
    unsigned char *dst = (unsigned char *)str;
    if (!str) return;
    while (*src) {
        if (src[0] == 0xC3 && src[1] != '\0') {
            unsigned char c = src[1];
            char convertido = 0;
            switch (c) {
                case 0x80: case 0x81: case 0x82: case 0x83: case 0xA0: case 0xA1: case 0xA2: case 0xA3: 
                    convertido='a'; 
                    break;
                case 0x87: case 0xA7: 
                    convertido='c'; 
                    break;
                case 0x88: case 0x89: case 0x8A: case 0x8B: case 0xA8: case 0xA9: case 0xAA: case 0xAB: 
                    convertido='e'; 
                    break;
                case 0x8C: case 0x8D: case 0x8E: case 0x8F: case 0xAC: case 0xAD: case 0xAE: case 0xAF: 
                    convertido='i'; 
                    break;
                case 0x91: case 0xB1: 
                    convertido='n'; 
                    break;
                case 0x92: case 0x93: case 0x94: case 0x95: case 0xB2: case 0xB3: case 0xB4: case 0xB5: 
                    convertido='o'; 
                    break;
                case 0x99: case 0x9A: case 0x9B: case 0x9C: case 0xB9: case 0xBA: case 0xBB: case 0xBC: 
                    convertido='u'; 
                    break;
                default: 
                    break;
            }
            if (convertido) *dst++ = (unsigned char)convertido;
            src += 2;
        } else {
            *dst++ = *src++;
        }
    }
    *dst = '\0';
}

void RemoverPontuacao(char *str) {
    if (!str) return;
    while (*str) {
        if (!isalnum((unsigned char)*str) && !isspace((unsigned char)*str)) *str = ' ';
        str++;
    }
}

int copiarArquivo(const char *origem) {
    FILE *src, *dst;
    char linha[4096];
    if (!origem || strcmp(origem, "copia.txt") == 0) return -1;
    src = fopen(origem, "rb");
    if (!src) { perror("Erro ao abrir arquivo de entrada"); return -1; }
    dst = fopen("copia.txt", "wb");
    if (!dst) { perror("Erro ao criar copia.txt"); fclose(src); return -1; }
    while (fgets(linha, sizeof linha, src)) {
        RemoverAcentos(linha);
        Minusculo(linha);
        RemoverPontuacao(linha);
        if (fputs(linha, dst) == EOF) {
            perror("Erro ao escrever copia.txt"); fclose(src); fclose(dst); remove("copia.txt"); return -1;
        }
    }
    if (ferror(src)) { perror("Erro de leitura"); fclose(src); fclose(dst); return -1; }
    fclose(src); fclose(dst);
    return 0;
}

int contarLetras(int Letras[27]) {
    FILE *arq;
    int c;
    if (!Letras) return -1;
    memset(Letras, 0, 27 * sizeof *Letras);
    arq = fopen("copia.txt", "rb");
    if (!arq) { perror("Erro ao abrir copia.txt"); return -1; }
    while ((c = fgetc(arq)) != EOF) {
        if (c >= 'a' && c <= 'z') { Letras[c - 'a']++; Letras[26]++; }
    }
    if (ferror(arq)) { perror("Erro ao ler copia.txt"); fclose(arq); return -1; }
    fclose(arq);
    return 0;
}

void DeletaCopia(void) { (void)remove("copia.txt"); }

void Frequencias(int Letras[27], double FrequenciasDasLetras[26]) {
    int i;
    if (!Letras || !FrequenciasDasLetras) return;
    for (i = 0; i < 26; i++)
        FrequenciasDasLetras[i] = Letras[26] > 0 ? ((double)Letras[i] / (double)Letras[26]) * 100.0 : 0.0;
}

void InicializaFreqP(double f[26]) {
    static const double padrao[26] = {
        14.63,1.04,3.88,4.99,12.57,1.02,1.30,1.28,6.18,0.40,0.02,2.78,4.74,
        5.05,10.73,2.52,1.20,6.53,7.81,4.34,4.63,1.67,0.01,0.21,0.01,0.47
    };
    memcpy(f, padrao, sizeof padrao);
}

int PossivelChave(const double observada[26], const double padrao[26]) {
    double melhor = HUGE_VAL;
    int melhor_chave = -1, k, i;
    double total = 0.0;
    if (!observada || !padrao) return -1;
    for (i = 0; i < 26; i++) total += observada[i];
    if (total <= 0.0) return -1;

    /* k representa a chave usada para criptografar. Ao testar k, a frequencia
       da letra clara 'a'+i vem da letra cifrada deslocada k posicoes. */
    for (k = 0; k < 26; k++) {
        double chi = 0.0;
        for (i = 0; i < 26; i++) {
            double esperado = padrao[i];
            double obtido = observada[(i + k) % 26];
            double diferenca = obtido - esperado;
            if (esperado > 0.0) chi += (diferenca * diferenca) / esperado;
        }
        if (chi < melhor) { melhor = chi; melhor_chave = k; }
    }
    return melhor_chave;
}

void ImprimirFrequencias(const double f[26]) {
    int i;
    printf("\nFrequencia das letras no texto (%%):\n");
    for (i = 0; i < 26; i++)
        printf("%c: %6.2f%%%c", 'a' + i, f[i], (i % 4 == 3 || i == 25) ? '\n' : '\t');
}