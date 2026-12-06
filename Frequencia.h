#ifndef FREQUENCIA_H
#define FREQUENCIA_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

//Funções de correção das strings, acentuação, pontuação e padronização para minusculo
void RemoverAcentos(char *str);
void Minusculo(char *str);
void RemoverPontuacao(char *str);

int copiarArquivo(const char *origem);

int contarLetras(int Letras[27]);

void DeletaCopia();

void Frequencias(int Letras[27],double FrequenciasDasLetras[26]);

int PossivelChave(double FrequenciasDasLetras[26], double FrequenciaPadrao[26]);

void InicializaFreqP(double FrequenciaPadrao[26]);

#endif