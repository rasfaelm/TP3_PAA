#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include "cifra.h"
#include "Frequencia.h"

#define TAM 512
static void listar_arquivos_txt(void)
{
    DIR *dir;
    struct dirent *entrada;
    int encontrou = 0;

    dir = opendir(".");
    if (dir == NULL)
        return;

    printf("\n\033[36mArquivos .txt disponiveis:\033[0m\n");

    while ((entrada = readdir(dir)) != NULL)
    {
        const char *ext = strrchr(entrada->d_name, '.');

        if (ext != NULL && strcmp(ext, ".txt") == 0)
        {
            printf("  \033[90m- %s\033[0m\n", entrada->d_name);
            encontrou = 1;
        }
    }

    if (!encontrou)
    {
        printf("  \033[90mNenhum arquivo .txt encontrado.\033[0m\n");
    }

    closedir(dir);
    printf("\n");
}

/* Lê uma linha (aceita espacos no nome do arquivo) e tira o '\n'. */
static void ler_linha(const char *prompt, char *dest, int tam)
{
    printf("%s", prompt);
    if (!fgets(dest, tam, stdin))
    {
        dest[0] = '\0';
        return;
    }
    dest[strcspn(dest, "\r\n")] = '\0';
}

static int ler_inteiro(const char *prompt)
{
    char buf[64];
    ler_linha(prompt, buf, sizeof buf);
    return atoi(buf);
}

static void mostrar_resultado(const char *saida)
{
    printf("\n--- Conteudo de '%s' ---\n", saida);
    if (exibir_arquivo(saida) != 0)
        printf("(nao foi possivel exibir o arquivo)\n");
    printf("\n--- fim ---\n");
}

int main(void)
{
    Modo modo = MODO_LETRAS;
    char entrada[TAM], saida[TAM];
    int opcao;
    int LETRAS[27];
    int chavepossivel = 0;
    double FrequenciaDasLetras[26], FrequenciaPadrao[26];
    InicializaFreqP(FrequenciaPadrao);
    do
    {
        printf("\n=== Cifra de deslocamento ===\n");
        printf("Modo atual: %s\n", modo == MODO_LETRAS ? "letras a-z (mod 26)"
                                                       : "ASCII estendido com acentos (mod 191)");
        printf("1) Criptografar arquivo (chave informada)\n");
        printf("2) Descriptografar arquivo (chave informada)\n");
        printf("3) Criptografar com chave aleatoria\n");
        printf("4) Trocar modo\n");
        printf("0) Sair\n");
        opcao = ler_inteiro("Opcao: ");

        if (opcao == 1 || opcao == 2)
        {
            listar_arquivos_txt();

            ler_linha("Arquivo de entrada: ", entrada, TAM);
            ler_linha("Arquivo de saída: ", saida, TAM);
            int chave = ler_inteiro("Chave (inteiro): ");

            int r = (opcao == 1) ? criptografar_arquivo(entrada, saida, chave, modo)
                                 : descriptografar_arquivo(entrada, saida, chave, modo);
            if (r != 0)
                printf("Erro ao abrir os arquivos.\n");
            else
                mostrar_resultado(saida);
        }
        else if (opcao == 3)
        {        
            listar_arquivos_txt();
            ler_linha("Arquivo de entrada: ", entrada, TAM);
            ler_linha("Arquivo de saída: ", saida, TAM);
            int chave = gerar_chave_aleatoria(modo);
            if (criptografar_arquivo(entrada, saida, chave, modo) != 0)
            {
                printf("Erro ao abrir os arquivos.\n");
            }
            else
            {
                mostrar_resultado(saida);

                copiarArquivo(saida);
                contarLetras(LETRAS);
                DeletaCopia();
                Frequencias(LETRAS,FrequenciaDasLetras);
                chavepossivel = PossivelChave(FrequenciaDasLetras, FrequenciaPadrao);

                printf("\nEstima-se que a chave seja %d\n", chavepossivel);

                printf("\nChave real utilizada: %d (equivale a %d neste modo)\n",
                       chave, chave % tamanho_alfabeto(modo));
            }
        }
        else if (opcao == 4)
        {
            modo = (modo == MODO_LETRAS) ? MODO_ASCII : MODO_LETRAS;
        }
        else if (opcao != 0)
        {
            printf("Opcao invalida.\n");
        }
    } while (opcao != 0);

    return 0;
}