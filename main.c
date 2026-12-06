#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <time.h>
#include <errno.h>
#include <limits.h>
#include "cifra.h"
#include "Frequencia.h"
#include "kmp.h"
#include "bmh.h"
#include "jogo.h"

#define TAM 512

#ifdef _WIN32
    #include <conio.h>
#else
    #include <termios.h>
    #include <unistd.h>
#endif

static void pausar_e_limpar(void) {
    printf("Pressione qualquer tecla para continuar...");
    fflush(stdout);

#ifdef _WIN32
    _getch();
#else
    struct termios antigo, novo;

    if (tcgetattr(STDIN_FILENO, &antigo) == 0) {
        novo = antigo;
        novo.c_lflag &= ~(ICANON | ECHO);

        if (tcsetattr(STDIN_FILENO, TCSANOW, &novo) == 0) {
            getchar();
            tcsetattr(STDIN_FILENO, TCSANOW, &antigo);
        }
    }
#endif

#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

static void listar_arquivos_txt(void) {
    DIR *dir = opendir(".");
    struct dirent *entrada;
    int encontrou = 0;

    if (!dir) 
        return;

    printf("\nArquivos .txt disponiveis:\n");

    while ((entrada = readdir(dir)) != NULL) {
        const char *ext = strrchr(entrada->d_name, '.');
        if (ext && strcmp(ext, ".txt") == 0) { 
            printf("  - %s\n", entrada->d_name); 
            encontrou = 1; 
        }
    }

    if (!encontrou) 
        puts("  Nenhum arquivo .txt encontrado.");

    closedir(dir);
}

static void ler_linha(const char *prompt, char *dest, size_t tam) {
    size_t n;
    printf("%s", prompt);

    if (!fgets(dest, (int)tam, stdin)) { 
        dest[0] = '\0'; 
        return; 
    }

    n = strcspn(dest, "\r\n");

    if (dest[n] == '\0' && n == tam - 1) {
        int c; 
        while ((c = getchar()) != '\n' && c != EOF) {
        }
    }

    dest[n] = '\0';
}

static int ler_inteiro(const char *prompt, int *valor) {
    char buf[128], *fim;
    long v;

    ler_linha(prompt, buf, sizeof buf);

    errno = 0; 
    v = strtol(buf, &fim, 10);

    while (*fim == ' ' || *fim == '\t') 
        fim++;

    if (buf[0] == '\0' || *fim != '\0' || errno == ERANGE || v < INT_MIN || v > INT_MAX) 
        return 0;

    *valor = (int)v; 
    return 1;
}

static int mesmo_caminho(const char *a, const char *b) {
    return a && b && strcmp(a, b) == 0;
}

static void mostrar_resultado(const char *saida) {
    printf("\n--- Conteudo de '%s' ---\n", saida);

    if (exibir_arquivo(saida) != 0) 
        puts("(nao foi possivel exibir o arquivo)");

    printf("\n--- fim ---\n");
}

static char *ler_arquivo_memoria(const char *nome, size_t *tamanho) {
    FILE *f = fopen(nome, "rb");
    long tam;
    char *dados;

    if (!f) 
        return NULL;

    if (fseek(f, 0, SEEK_END) != 0 || (tam = ftell(f)) < 0 || fseek(f, 0, SEEK_SET) != 0) { 
        fclose(f); 
        return NULL; 
    }

    dados = (char *)malloc((size_t)tam + 1);

    if (!dados) { 
        fclose(f); 
        return NULL; 
    }

    if (fread(dados, 1, (size_t)tam, f) != (size_t)tam) { 
        free(dados); 
        fclose(f); 
        return NULL; 
    }

    dados[tam] = '\0'; 
    fclose(f); 
    *tamanho = (size_t)tam; 
    return dados;
}

static void menu_busca(void) {
    char arquivo[TAM], padrao[TAM];

    size_t n, m, *posicoes;
    char *texto;
    long total;

    clock_t inicio;
    double ms;
    int algoritmo;

    listar_arquivos_txt();
    ler_linha("Arquivo de texto: ", arquivo, sizeof arquivo);
    ler_linha("Padrao a buscar: ", padrao, sizeof padrao);

    if (!arquivo[0] || !padrao[0]) {
        puts("Arquivo e padrao nao podem ser vazios."); 
        return; 
    }

    texto = ler_arquivo_memoria(arquivo, &n);
    if (!texto) { 
        perror("Nao foi possivel ler o arquivo"); 
        return; 
    }

    m = strlen(padrao);
    posicoes = (size_t *)malloc((n + 1) * sizeof *posicoes);

    if (!posicoes) { 
        puts("Memoria insuficiente."); 
        free(texto); 
        return;
    }

    puts("\n1) KMP\n2) Boyer-Moore-Horspool\n3) Executar os dois");

    if (!ler_inteiro("Algoritmo: ", &algoritmo) || algoritmo < 1 || algoritmo > 3) { 
        puts("Opcao invalida."); 
        free(posicoes); 
        free(texto); 
        return; 
    }

    if (algoritmo == 1 || algoritmo == 3) {
        inicio = clock(); 
        total = kmp_buscar(texto, n, padrao, m, posicoes, n + 1); 
        ms = 1000.0 * (double)(clock() - inicio) / CLOCKS_PER_SEC;

        if (total < 0) 
            puts("Erro de memoria no KMP.");

        else { 
            printf("\nKMP: %ld ocorrencia(s), %.3f ms\n", total, ms);

            for (long i=0; i<total && i<20; i++) 
                printf("  posicao %zu\n", posicoes[i]); 

            if (total > 20) 
                puts("  (demais posicoes omitidas)"); 
        }
    }
    if (algoritmo == 2 || algoritmo == 3) {
        inicio = clock(); 
        total = bmh_buscar(texto, n, padrao, m, posicoes, n + 1); 
        ms = 1000.0 * (double)(clock() - inicio) / CLOCKS_PER_SEC;

        if (total < 0) 
            puts("Erro no BMH.");
        
        else { 
            printf("\nBoyer-Moore-Horspool: %ld ocorrencia(s), %.3f ms\n", total, ms); 
    
            for (long i=0; i<total && i<20; i++) 
                printf("  posicao %zu\n", posicoes[i]); 
            if (total > 20) 
                puts("  (demais posicoes omitidas)"); 
        }
    }
    free(posicoes); 
    free(texto);
}

static void analisar_frequencia(const char *arquivo, int chave_real, Modo modo) {
    int letras[27], estimada;
    double observada[26], padrao[26];

    if (modo != MODO_LETRAS) {
        puts("A estimativa estatistica usa a distribuicao portuguesa e esta disponivel no modo letras (a-z).");
        printf("Chave real utilizada: %d (equivale a %d neste modo)\n", chave_real, chave_real % tamanho_alfabeto(modo));
        return;
    }

    if (copiarArquivo(arquivo) != 0) { 
        puts("Nao foi possivel preparar o arquivo para analise."); 
        return; 
    }

    if (contarLetras(letras) != 0) { 
        DeletaCopia(); 
        return; 
    }

    Frequencias(letras, observada);
    InicializaFreqP(padrao);
    ImprimirFrequencias(observada);

    estimada = PossivelChave(observada, padrao);

    if (estimada < 0) 
        puts("Nao foi possivel estimar a chave: o texto nao possui letras suficientes.");

    else 
        printf("\nChave estimada (deslocamento de criptografia): %d\n", estimada);

    printf("Chave real utilizada: %d (equivale a %d neste modo)\n", chave_real, chave_real % 26);
    DeletaCopia();
}

int main(void) {
    Modo modo = MODO_LETRAS;
    char entrada[TAM], saida[TAM];
    int opcao = -1;
    do {
        printf("\n=== TP3 - Busca de padroes e cifra de deslocamento ===\n");
        printf("Modo da cifra: %s\n", modo == MODO_LETRAS ? "letras a-z (mod 26)" : "ASCII estendido (mod 191) [extra]");
        puts("1) Buscar padrao em arquivo (KMP / BMH)");
        puts("2) Criptografar arquivo (chave informada)");
        puts("3) Descriptografar arquivo (chave informada)");
        puts("4) Criptografar com chave aleatoria e analisar frequencia");
        puts("5) Trocar modo da cifra");
        puts("6) Jogar - Bau Misterioso");
        puts("0) Sair");
        if (!ler_inteiro("Opcao: ", &opcao)) { 
            puts("Digite uma opcao numerica valida.");
            pausar_e_limpar(); 
            continue; 
        }

        if (opcao == 1) 
            menu_busca();

        else if (opcao == 2 || opcao == 3) {
            int chave, r;

            listar_arquivos_txt(); 
            ler_linha("Arquivo de entrada: ", entrada, sizeof entrada); 
            ler_linha("Arquivo de saida: ", saida, sizeof saida);

            if (!ler_inteiro("Chave (inteiro): ", &chave)) { 
                puts("Chave invalida."); 
                continue; 
            }

            if (mesmo_caminho(entrada, saida)) { 
                puts("Entrada e saida devem ser arquivos diferentes."); 
                continue; 
            }

            r = (opcao == 2) ? criptografar_arquivo(entrada, saida, chave, modo) : descriptografar_arquivo(entrada, saida, chave, modo);
            
            if (r != 0) 
                puts("Erro ao abrir, ler ou gravar os arquivos."); 

            else 
                mostrar_resultado(saida);

        } else if (opcao == 4) {
            int chave;

            listar_arquivos_txt(); 
            ler_linha("Arquivo de entrada: ", entrada, sizeof entrada); 
            ler_linha("Arquivo de saida: ", saida, sizeof saida);

            if (mesmo_caminho(entrada, saida)) { 
                puts("Entrada e saida devem ser arquivos diferentes."); 
                continue; 
            }

            chave = gerar_chave_aleatoria(modo);
            if (criptografar_arquivo(entrada, saida, chave, modo) != 0) 
                puts("Erro ao criptografar o arquivo.");

            else { 
                mostrar_resultado(saida); 
                analisar_frequencia(saida, chave, modo); 
            }

        } else if (opcao == 5) modo = (modo == MODO_LETRAS) ? MODO_ASCII : MODO_LETRAS;
        else if (opcao == 6) iniciar_jogo(modo);
        else if (opcao != 0) puts("Opcao invalida.");
    pausar_e_limpar();
    } while (opcao != 0);
    return 0;
}