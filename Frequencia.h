#ifndef FREQUENCIA_H
#define FREQUENCIA_H

#include <stdio.h>

//Funções de correção das strings, acentuação, pontuação e padronização para minusculo
void RemoverAcentos(char *str);
void Minusculo(char *str);
void RemoverPontuacao(char *str);

int copiarArquivo(const char *origem);
int contarLetras(int Letras[27]);
void DeletaCopia(void);
void Frequencias(int Letras[27], double FrequenciasDasLetras[26]);

int PossivelChave(const double FrequenciasDasLetras[26], const double FrequenciaPadrao[26]);
void InicializaFreqP(double FrequenciaPadrao[26]);
void ImprimirFrequencias(const double frequencias[26]);

#endif