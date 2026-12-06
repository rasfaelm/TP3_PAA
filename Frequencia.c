#include "Frequencia.h"

void Minusculo(char *str){
    while(*str){
        *str = tolower((unsigned char)*str);
        str++;
    }
}
//remove caracteres especiais um por vez
void RemoverAcentos(char *str) {
    unsigned char *src = (unsigned char *)str;
    unsigned char *dst = (unsigned char *)str;

    while (*src) {
        if (*src == 0xC3) {
            src++;
            switch (*src) {
                // a
                case 0xA1: case 0xA0: case 0xA2: case 0xA3:
                case 0x81: case 0x80: case 0x82: case 0x83:
                    *dst++ = 'a';
                    break;

                // e
                case 0xA9: case 0xAA:
                case 0x89: case 0x8A:
                    *dst++ = 'e';
                    break;

                // i
                case 0xAD: case 0x8D:
                    *dst++ = 'i';
                    break;

                // o
                case 0xB3: case 0xB4: case 0xB5: case 0xB2:
                case 0x93: case 0x94: case 0x95: case 0x92:
                    *dst++ = 'o';
                    break;

                // u
                case 0xBA: case 0xBC:
                case 0x9A: case 0x9C:
                    *dst++ = 'u';
                    break;

                // c
                case 0xA7: case 0x87:
                    *dst++ = 'c';
                    break;

                default:
                    break;
            }
            src++;
        }
        else {
            *dst++ = *src++;
        }
    }

    *dst = '\0';
}
//tira pontuação da palavra
void RemoverPontuacao(char *str) {
    while (*str) {
        if (!isalnum((unsigned char)*str) && !isspace((unsigned char)*str)) {
            *str = ' ';
        }
        str++;
    }
}

int copiarArquivo(const char *origem) {
    FILE *src = fopen(origem, "r");
    if (src == NULL) {
        perror("Erro ao abrir o arquivo de origem");
        return -1;
    }

    FILE *dst = fopen("copia.txt", "w");
    if (dst == NULL) {
        perror("Erro ao criar copia.txt");
        fclose(src);
        return -1;
    }

    char linha[4096];

    while (fgets(linha, sizeof(linha), src) != NULL) {
        RemoverAcentos(linha);
        Minusculo(linha);
        RemoverPontuacao(linha);

        if (fputs(linha, dst) == EOF) {
            perror("Erro ao escrever em copia.txt");
            fclose(src);
            fclose(dst);
            return -1;
        }
    }

    fclose(src);
    fclose(dst);
    return 0;
}

int contarLetras(int Letras[27]) {
    // 1. Zera todas as 27 posições do vetor antes de começar
    for (int i = 0; i < 27; i++) {
        Letras[i] = 0;
    }

    FILE *arq = fopen("copia.txt", "r");
    if (arq == NULL) {
        perror("Erro ao abrir copia.txt");
        return -1;
    }

    int c;
    // 2. Lê caractere por caractere até o fim do arquivo (EOF)
    while ((c = fgetc(arq)) != EOF) {
        // Garante que é uma letra minúscula de 'a' a 'z' (ignora números e espaços)
        if (c >= 'a' && c <= 'z') {
            Letras[c - 'a']++; // Incrementa a posição da letra (0 a 25)
            Letras[26]++;      // Incrementa o total de letras (índice 26)
        }
    }

    fclose(arq);
    return 0;
}

void DeletaCopia(){

    const char *caminho = "copia.txt";

    if (remove(caminho) == 0) {
        printf("Arquivo apagado com sucesso.\n");
    } else {
        perror("Erro ao apagar o arquivo");
    }
}

void Frequencias(int Letras[27],double FrequenciasDasLetras[26]){
    for(int i = 0; i < 26; i++){
        FrequenciasDasLetras[i] = Letras[i]/Letras[26]*100;
    }
    return;
}

void InicializaFreqP(double FrequenciaPadrao[26]){
    FrequenciaPadrao[0] = 14.63;
    FrequenciaPadrao[1] = 1.04;
    FrequenciaPadrao[2] = 3.88;
    FrequenciaPadrao[3] = 4.99;
    FrequenciaPadrao[4] = 12.57;
    FrequenciaPadrao[5] = 1.02;
    FrequenciaPadrao[6] = 1.30;
    FrequenciaPadrao[7] = 1.28;
    FrequenciaPadrao[8] = 6.18;
    FrequenciaPadrao[9] = 0.40;
    FrequenciaPadrao[10] = 0.02;
    FrequenciaPadrao[11] = 2.78;
    FrequenciaPadrao[12] = 4.74;
    FrequenciaPadrao[13] = 5.05;
    FrequenciaPadrao[14] = 10.73;
    FrequenciaPadrao[15] = 2.52;
    FrequenciaPadrao[16] = 1.20;
    FrequenciaPadrao[17] = 6.53;
    FrequenciaPadrao[18] = 7.81;
    FrequenciaPadrao[19] = 4.34;
    FrequenciaPadrao[20] = 4.63;
    FrequenciaPadrao[21] = 1.67;
    FrequenciaPadrao[22] = 0.01;
    FrequenciaPadrao[23] = 0.21;
    FrequenciaPadrao[24] = 0.01;
    FrequenciaPadrao[25] = 0.47;
    return;
}    

int PossivelChave(double FrequenciasDasLetras[26], double FrequenciaPadrao[26]){
    //Metodo mais rudimentar, supor que a letra de maior aparicao e o A
    double maior = 0;
    int l;
    for(int i = 0; i < 26; i++){
        if(FrequenciasDasLetras[i] > maior){ 
            maior = FrequenciasDasLetras[i];
            l = i;
        }
    }
    return l % 26;
}