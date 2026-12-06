#include "cronometro.h" 
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cifra.h"
#include "Frequencia.h"

#define AMOSTRAS_PADRAO 30
#define ARQ_ENTRADA "bench_cifra_entrada.tmp"
#define ARQ_SAIDA   "bench_cifra_saida.tmp"
#define CHAVE_TESTE 7

static volatile long sumidouro;

/* Texto determinista com letras em proporcao semelhante ao portugues
 * (usa a propria tabela de InicializaFreqP), espacos e quebras de linha. */
static unsigned char *gerar_texto(size_t n)
{
    double freq[26], acum[26], soma = 0.0;
    unsigned char *t = (unsigned char *)malloc(n + 1);
    unsigned int estado = 987654321u;
    size_t i;
    int k;

    if (!t)
        return NULL;

    InicializaFreqP(freq);

    for (k = 0; k < 26; k++) {
        soma += freq[k];
        acum[k] = soma;
    }

    for (i = 0; i < n; i++) {
        double u;
        estado = estado * 1103515245u + 12345u;
        u = (double)((estado >> 8) & 0xFFFFFFu) / (double)0x1000000u;

        if (i % 70 == 69) {
            t[i] = '\n';

        } else if (u < 0.15) {
            t[i] = ' ';

        } else {
            double v = (double)((estado >> 4) & 0xFFFFu) / 65536.0 * soma;

            for (k = 0; k < 25 && v > acum[k]; k++);
            t[i] = (unsigned char)('a' + k);
        }
    }
    t[n] = '\0';
    return t;
}

static int gravar(const char *caminho, const unsigned char *dados, size_t n)
{
    FILE *f = fopen(caminho, "wb");
    if (!f)
        return -1;
    if (fwrite(dados, 1, n, f) != n) {
        fclose(f);
        return -1;
    }
    return fclose(f);
}

static int copiar_bytes(const char *origem, const char *destino)
{
    FILE *src = fopen(origem, "rb"), *dst = fopen(destino, "wb");
    int c, erro = 0;

    if (!src || !dst) {

        if (src) 
            fclose(src);

        if (dst) 
            fclose(dst);

        return -1;
    }

    while ((c = fgetc(src)) != EOF)
        if (fputc(c, dst) == EOF) 
            erro = 1;

    fclose(src);

    if (fclose(dst) != 0) 
        erro = 1;

    return erro ? -1 : 0;
}

static int arquivos_iguais(const char *a, const char *b)
{
    FILE *fa = fopen(a, "rb"), *fb = fopen(b, "rb");
    int ca, cb, igual = 1;

    if (!fa || !fb) {

        if (fa) 
            fclose(fa);

        if (fb) 
            fclose(fb);

        return 0;
    }

    do {
        ca = fgetc(fa);
        cb = fgetc(fb);

        if (ca != cb) { 
            igual = 0; 
            break; 
        }

    } while (ca != EOF);

    fclose(fa);
    fclose(fb);

    return igual;
}

/* ---- operacoes cronometradas ---- */

static const unsigned char *g_in;
static unsigned char *g_out;
static size_t g_n;
static Modo g_modo;
static int g_chave;
static int g_letras[27];
static double g_freq[26], g_padrao[26];

static void op_cripto_mem(void){
    size_t i;
    for (i = 0; i < g_n; i++)
        g_out[i] = (unsigned char)cifra_char(g_in[i], g_chave, g_modo);
    sumidouro += g_out[g_n / 2];
}

static void op_decripto_mem(void){
    size_t i;
    for (i = 0; i < g_n; i++)
        g_out[i] = (unsigned char)cifra_char(g_in[i], -g_chave, g_modo);
    sumidouro += g_out[g_n / 2];
}

static void op_cripto_arq(void){
    sumidouro += criptografar_arquivo(ARQ_ENTRADA, ARQ_SAIDA, g_chave, g_modo);
}

static void op_decripto_arq(void){
    sumidouro += descriptografar_arquivo(ARQ_ENTRADA, ARQ_SAIDA, g_chave, g_modo);
}

static void op_freq_arquivo(void){
    sumidouro += copiarArquivo(ARQ_ENTRADA);
    sumidouro += contarLetras(g_letras);
    Frequencias(g_letras, g_freq);
}

static void op_freq_memoria(void){
    Frequencias(g_letras, g_freq);
    sumidouro += (long)g_freq[0];
}

static void op_estimar_chave(void){
    sumidouro += PossivelChave(g_freq, g_padrao);
}

typedef void (*Operacao)(void);

/* Mede 'amostras' lotes e grava no CSV. */
static void medir(FILE *csv, const char *experimento, const char *modo, const char *com_es, size_t n, int repeticoes, int amostras, Operacao op, int chave_real, int chave_estimada)
{
    int a, r;
    Marca ini, fim;

    for (r = 0; r < repeticoes; r++)           /* aquecimento (descartado) */
        op();

    for (a = 1; a <= amostras; a++) {
        ini = marca_agora();

        for (r = 0; r < repeticoes; r++)
            op();

        fim = marca_agora();

        fprintf(csv, "%s,%s,%s,%zu,%d,%d,%.9f,", experimento, modo, com_es, n, a, repeticoes, marca_decorrido_ms(ini, fim) / repeticoes);
        
        if (chave_real >= 0)
            fprintf(csv, "%d,%d\n", chave_real, chave_estimada);
        else
            fprintf(csv, ",\n");
    }
}

int main(int argc, char **argv){
    const size_t tamanhos[] = {1000, 10000, 100000, 1000000};
    const int rep_mem[] = {1000, 200, 30, 5};     /* mesma regra do benchmark de busca */
    const int rep_arq[] = {50, 20, 5, 2};
    const char *caminho = argc > 1 ? argv[1] : "dados/benchmark_cifra.csv";
    int amostras = argc > 2 ? atoi(argv[2]) : AMOSTRAS_PADRAO;

    FILE *csv;
    size_t s;

    if (amostras < 2) {
        fprintf(stderr, "Use pelo menos 2 amostras.\n");
        return 1;
    }

    csv = fopen(caminho, "w");

    if (!csv) {
        perror(caminho);
        return 1;
    }

    fprintf(csv, "experimento,modo,inclui_es_arquivo,tamanho_texto,amostra," "repeticoes_por_amostra,tempo_ms,chave_real,chave_estimada\n");
    InicializaFreqP(g_padrao);

    for (s = 0; s < sizeof tamanhos / sizeof tamanhos[0]; s++) {
        size_t n = tamanhos[s];

        unsigned char *texto = gerar_texto(n);
        unsigned char *cifrado = (unsigned char *)malloc(n + 1);
        unsigned char *saida = (unsigned char *)malloc(n + 1);

        int m, rm = rep_mem[s], ra = rep_arq[s];

        const Modo modos[2] = {MODO_LETRAS, MODO_ASCII};
        const char *nomes[2] = {"letras", "ascii"};

        int chave_est;

        if (!texto || !cifrado || !saida) {
            fprintf(stderr, "Sem memoria.\n");
            fclose(csv);
            return 1;
        }
        
        g_n = n;
        g_chave = CHAVE_TESTE;

        for (m = 0; m < 2; m++) {
            g_modo = modos[m];

            /* --- em memoria --- */
            g_in = texto; 
            g_out = cifrado;

            medir(csv, "criptografia_memoria", nomes[m], "nao", n, rm, amostras, op_cripto_mem, -1, -1);
            op_cripto_mem();                         /* garante 'cifrado' para a proxima etapa */
            
            g_in = cifrado; 
            g_out = saida;
            
            medir(csv, "descriptografia_memoria", nomes[m], "nao", n, rm, amostras, op_decripto_mem, -1, -1);
            op_decripto_mem();

            if (memcmp(texto, saida, n) != 0) {      /* verificacao fora do tempo medido */
                fprintf(stderr, "ERRO: cifra em memoria nao e reversivel (modo %s, n=%zu)\n", nomes[m], n);
                return 1;
            }

            /* --- com arquivos --- */
            if (gravar(ARQ_ENTRADA, texto, n) != 0) {
                fprintf(stderr, "Nao foi possivel criar %s\n", ARQ_ENTRADA);
                return 1;
            }
            
            medir(csv, "criptografia_arquivo", nomes[m], "sim", n, ra, amostras, op_cripto_arq, -1, -1);
            
            /* Prepara a entrada da descriptografia: o texto cifrado (fora do tempo medido). */
            if (criptografar_arquivo(ARQ_ENTRADA, ARQ_SAIDA, g_chave, g_modo) != 0 || copiar_bytes(ARQ_SAIDA, ARQ_ENTRADA) != 0) {
                fprintf(stderr, "Falha ao preparar a descriptografia por arquivo.\n");
                return 1;
            }

            medir(csv, "descriptografia_arquivo", nomes[m], "sim", n, ra, amostras, op_decripto_arq, -1, -1);
            
            if (descriptografar_arquivo(ARQ_ENTRADA, ARQ_SAIDA, g_chave, g_modo) != 0) {
                fprintf(stderr, "Falha na descriptografia por arquivo.\n");
                return 1;
            }

            /* confere reversibilidade: ARQ_SAIDA deve ser igual ao texto original */
            if (gravar(ARQ_ENTRADA, texto, n) != 0 || !arquivos_iguais(ARQ_ENTRADA, ARQ_SAIDA)) {
                fprintf(stderr, "ERRO: cifra por arquivo nao e reversivel (modo %s, n=%zu)\n", nomes[m], n);
                return 1;
            }
        }

        /* --- analise de frequencia e estimativa de chave (modo letras) --- */
        g_modo = MODO_LETRAS;
        if (gravar(ARQ_ENTRADA, texto, n) != 0) 
            return 1;
        
        medir(csv, "analise_frequencia_arquivo", "nao_se_aplica", "sim", n, ra, amostras, op_freq_arquivo, -1, -1);

        /* Frequencias do texto CIFRADO, obtidas com as proprias funcoes do projeto. */
        g_in = texto; 
        g_out = cifrado;
        
        op_cripto_mem();
        
        if (gravar(ARQ_ENTRADA, cifrado, n) != 0) 
            return 1;
        
        if (copiarArquivo(ARQ_ENTRADA) != 0 || contarLetras(g_letras) != 0) {
            fprintf(stderr, "Falha ao calcular frequencias.\n");
            return 1;
        }

        Frequencias(g_letras, g_freq);
        chave_est = PossivelChave(g_freq, g_padrao);

        medir(csv, "frequencias_memoria", "nao_se_aplica", "nao", n, 100000, amostras, op_freq_memoria, -1, -1);
        medir(csv, "estimativa_chave", "nao_se_aplica", "nao", n, 100000, amostras, op_estimar_chave, CHAVE_TESTE, chave_est);

        DeletaCopia();
        free(texto); free(cifrado); free(saida);
    }

    remove(ARQ_ENTRADA);
    remove(ARQ_SAIDA);
    fclose(csv);
    printf("Benchmark da cifra concluido (%d amostras por configuracao). Resultados salvos em %s\n", amostras, caminho);
    return 0;
}
