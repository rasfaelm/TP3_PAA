#define _POSIX_C_SOURCE 200112L   /* isatty() com -std=c99 */

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#include <conio.h>
#else
#include <unistd.h>
#include <termios.h>
#endif

#include "cifra.h"
#include "Frequencia.h"
#include "jogo.h"

#define LARGURA        40            /* largura das caixas do terminal      */
#define LARGURA_TEXTO  34            /* largura maxima de texto quebrado    */
#define TAM_LINHA      64
#define ARQ_TEMP       "bau_misterioso.tmp"

// DADOS: mensagens pre-definidas por dificuldade (sem acentos, maiusculas)

typedef struct {
    const char *texto;
    const char *tema;
} Mensagem;

static const Mensagem MSG_FACIL[] = {
    { "OLA MUNDO",          "uma saudacao" },
    { "ACHEI O OURO",       "uma descoberta" },
    { "BAU DE PIRATA",      "piratas" },
    { "ABRA O BAU",         "uma ordem" },
    { "TESOURO ESCONDIDO",  "tesouros" },
    { "A CHAVE E SEGREDO",  "segredos" }
};

static const Mensagem MSG_MEDIO[] = {
    { "O MAPA LEVA AO TESOURO ESCONDIDO NA ILHA",         "um mapa" },
    { "SO QUEM DECIFRA O SEGREDO ABRE O BAU",             "decifrar segredos" },
    { "A CHAVE DO TESOURO ESTA NO FUNDO DO MAR",          "o fundo do mar" },
    { "O PIRATA GUARDOU O OURO DEBAIXO DA PEDRA",         "piratas" },
    { "NO CAMINHO DA FLORESTA EXISTE UM BAU ANTIGO",      "uma floresta" }
};

static const Mensagem MSG_DIFICIL[] = {
    { "QUANDO A LUA CHEIA ILUMINAR A CAVERNA, O CAMINHO ATE O BAU DOURADO SERA REVELADO AOS CORAJOSOS",
      "uma profecia" },
    { "O VELHO CAPITAO ESCONDEU TODO O SEU OURO NUMA ILHA DISTANTE E DEIXOU APENAS UM MAPA PARA OS MAIS ESPERTOS",
      "um capitao" },
    { "PACIENCIA E OBSERVACAO SAO AS MELHORES FERRAMENTAS PARA DECIFRAR UMA MENSAGEM SECRETA ESCRITA POR PIRATAS",
      "um conselho" },
    { "AQUELE QUE ENCONTRAR A CHAVE CERTA DESCOBRIRA QUE O VERDADEIRO TESOURO ESTAVA NA JORNADA ATE O BAU",
      "uma jornada" },
    { "AO NASCER DO SOL, SIGA A SOMBRA DA ARVORE MAIS ALTA E CAVE ONDE A TERRA ESTIVER MAIS ESCURA",
      "instrucoes de busca" }
};

typedef struct {
    const char     *nome;
    int             chave_max;
    const Mensagem *mensagens;
    int             total;
} Nivel;

#define N_ELEM(v) ((int)(sizeof (v) / sizeof (v)[0]))

/* Indexado por Dificuldade - 1 */
static const Nivel NIVEIS[3] = {
    { "FACIL",   5,  MSG_FACIL,   N_ELEM(MSG_FACIL)   },
    { "MEDIO",   13, MSG_MEDIO,   N_ELEM(MSG_MEDIO)   },
    { "DIFICIL", 25, MSG_DIFICIL, N_ELEM(MSG_DIFICIL) }
};

static const Nivel *nivel_de(Dificuldade dif) {
    if (dif < JOGO_FACIL || dif > JOGO_DIFICIL) return NULL;
    return &NIVEIS[dif - 1];
}

// LOGICA (sem menus): desafio, cifra, palpites, dicas, frequencia, pontos

const char *jogo_nome_dificuldade(Dificuldade dif) {
    const Nivel *n = nivel_de(dif);
    return n ? n->nome : "?";
}

int jogo_chave_maxima(Dificuldade dif) {
    const Nivel *n = nivel_de(dif);
    return n ? n->chave_max : 0;
}

int jogo_num_mensagens(Dificuldade dif) {
    const Nivel *n = nivel_de(dif);
    return n ? n->total : 0;
}

/* Cifra/decifra caractere a caractere com cifra_char() (mensagens do jogo
   sao ASCII; no modo letras so a-z/A-Z mudam, o resto volta igual). */
static int deslocar_texto(const char *texto, char *saida, size_t cap, int chave, Modo modo) {
    size_t i, n;
    
    if (!texto || !saida) 
        return -1;

    n = strlen(texto);
    
    if (n + 1 > cap) 
        return -1;
    
    for (i = 0; i < n; i++)
        saida[i] = (char)cifra_char((unsigned char)texto[i], chave, modo);

    saida[n] = '\0';
    return 0;
}

int jogo_cifrar_texto(const char *texto, char *saida, size_t cap, int chave, Modo modo) {
    return deslocar_texto(texto, saida, cap, chave, modo);
}

int jogo_decifrar_texto(const char *texto, char *saida, size_t cap, int chave, Modo modo) {
    /* descriptografar = deslocar no sentido contrario (cifra_char aceita chave < 0) */
    return deslocar_texto(texto, saida, cap, -chave, modo);
}

int jogo_montar_desafio(Desafio *d, Dificuldade dif, int indice_msg, int chave, Modo modo) {
    const Nivel *n = nivel_de(dif);

    if (!d || !n || modo != MODO_LETRAS) 
        return -1;

    if (indice_msg < 0 || indice_msg >= n->total) 
        return -1;

    if (chave < JOGO_CHAVE_MIN || chave > n->chave_max) 
        return -1;

    memset(d, 0, sizeof *d);

    d->dificuldade = dif;
    d->modo = modo;
    d->estado = JOGO_EM_ANDAMENTO;
    d->indice_mensagem = indice_msg;
    d->chave = chave;
    d->original = n->mensagens[indice_msg].texto;
    d->tema = n->mensagens[indice_msg].tema;
    d->tentativas_restantes = JOGO_TENTATIVAS_INICIAIS;
    d->seletor = JOGO_CHAVE_MIN;

    if (jogo_cifrar_texto(d->original, d->cifrada, sizeof d->cifrada, chave, modo) != 0)
        return -1;

    return 0;
}

/* Semeia rand() uma unica vez (estado local, sem variavel global). */
static void semear_aleatorio(void) {
    static int semeado = 0;
    
    if (!semeado) {
        srand((unsigned)time(NULL));
        semeado = 1;
    }
}

int jogo_gerar_desafio(Desafio *d, Dificuldade dif, Modo modo) {
    const Nivel *n = nivel_de(dif);
    static int ultimo[3] = { -1, -1, -1 };   /* evita repetir a mensagem anterior */
    int indice, chave;

    if (!n) 
        return -1;

    semear_aleatorio();

    indice = rand() % n->total;
    
    if (n->total > 1 && indice == ultimo[dif - 1])
        indice = (indice + 1 + rand() % (n->total - 1)) % n->total;

    ultimo[dif - 1] = indice;

    chave = JOGO_CHAVE_MIN + rand() % n->chave_max;   /* 1..chave_max */
    return jogo_montar_desafio(d, dif, indice, chave, modo);
}

int jogo_testar_chave(Desafio *d, int chave) {
    if (!d || d->estado != JOGO_EM_ANDAMENTO) 
        return -1;

    if (chave < JOGO_CHAVE_MIN || chave > JOGO_CHAVE_LIMITE) 
        return -1;

    d->palpites++;
    
    if (chave == d->chave) {
        d->estado = JOGO_VENCEU;
        return 1;
    }
    
    d->tentativas_restantes--;
    
    if (d->tentativas_restantes <= 0) {
        d->tentativas_restantes = 0;
        d->estado = JOGO_PERDEU;
    }
    
    return 0;
}

/* Primeira letra da mensagem original e vogal? (so usada em dica) */
static int original_comeca_com_vogal(const char *original) {
    for (; *original; original++) {
        if (isalpha((unsigned char)*original))
            return strchr("AEIOU", toupper((unsigned char)*original)) != NULL;
    }
    return 0;
}

int jogo_dica(const Desafio *d, int indice, char *saida, size_t cap) {
    int n;
    
    if (!d || !saida || cap == 0 || indice < 0 || indice >= JOGO_NUM_DICAS) 
        return -1;

    switch (indice) {
        case 0:
            n = snprintf(saida, cap, "A chave e %s.", (d->chave % 2 == 0) ? "PAR" : "IMPAR");
            break;
        case 1: {
            int corte = jogo_chave_maxima(d->dificuldade) / 2;
            if (d->chave > corte)
                n = snprintf(saida, cap, "A chave e MAIOR que %d.", corte);
            else
                n = snprintf(saida, cap, "A chave e MENOR ou IGUAL a %d.", corte);
            break;
        }
        case 2:
            n = snprintf(saida, cap, "A mensagem original fala sobre: %s.", d->tema);
            break;
        default:
            n = snprintf(saida, cap, "A mensagem original comeca com uma %s.", original_comeca_com_vogal(d->original) ? "VOGAL" : "CONSOANTE");
            break;
    }
    return (n < 0 || (size_t)n >= cap) ? -1 : 0;
}

int jogo_frequencias_mensagem(const char *texto, double freq[26]) {
    int letras[27];
    FILE *f;

    if (!texto || !freq) return -1;

    /* O pipeline de Frequencia.c trabalha com arquivos: grava-se a mensagem
       num temporario e reutiliza-se copiarArquivo/contarLetras/Frequencias. */
    f = fopen(ARQ_TEMP, "wb");
    
    if (!f)
        return -1;
    
    if (fputs(texto, f) == EOF || fclose(f) != 0) {
        remove(ARQ_TEMP);
        return -1;
    }

    if (copiarArquivo(ARQ_TEMP) != 0) {
        remove(ARQ_TEMP);
        return -1;
    }

    if (contarLetras(letras) != 0) {
        DeletaCopia();
        remove(ARQ_TEMP);
        return -1;
    }

    DeletaCopia();
    remove(ARQ_TEMP);

    if (letras[26] == 0) 
        return -1;   /* sem letras: nada a analisar */
    
    Frequencias(letras, freq);
    
    return 0;
}

int jogo_calcular_pontuacao(int abriu, int tentativas_restantes, int analises, int dicas) {
    int pontos = 0;
    
    if (abriu) 
        pontos = JOGO_PONTOS_BAU + JOGO_PONTOS_TENTATIVA * tentativas_restantes;
    
    pontos -= JOGO_CUSTO_ANALISE * analises + JOGO_CUSTO_DICA * dicas;
    
    return pontos < 0 ? 0 : pontos;   /* nunca negativa */
}

int jogo_pontuacao(const Desafio *d) {
    return jogo_calcular_pontuacao(d->estado == JOGO_VENCEU, d->tentativas_restantes, d->analises_usadas, d->dicas_usadas);
}

// CONTROLE DO TERMINAL: pausa e limpeza de telas

static void limpar_terminal(void) {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

static void pausar_e_limpar(void) {
    printf("Pressione qualquer tecla para continuar...");
    fflush(stdout);

#ifdef _WIN32
    _getch();
#else
    {
        struct termios antigo, novo;

        if (tcgetattr(STDIN_FILENO, &antigo) == 0) {
            novo = antigo;
            novo.c_lflag &= (tcflag_t)~(ICANON | ECHO);

            if (tcsetattr(STDIN_FILENO, TCSANOW, &novo) == 0) {
                (void)getchar();
                (void)tcsetattr(STDIN_FILENO, TCSANOW, &antigo);
            } else {
                /* Fallback caso nao seja possivel alterar o modo do terminal. */
                (void)getchar();
            }
        } else {
            /* stdin pode nao ser um terminal interativo. */
            (void)getchar();
        }
    }
#endif

    limpar_terminal();
}

// INTERFACE: cores, caixas, arte ASCII

typedef enum { ST_RESET, ST_OURO, ST_AMARELO, ST_FUNDO, ST_ERRO, ST_OK, ST_SUAVE } Estilo;

/* Cores so quando a saida e um terminal (ou console Windows com VT) e o
   usuario nao pediu NO_COLOR. Decidido uma vez. */
static int cores_ativas(void) {
    static int estado = -1;
    if (estado < 0) {
        const char *nc = getenv("NO_COLOR");
        estado = 0;
        if (!nc || !nc[0]) {
#ifdef _WIN32
            HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
            DWORD m = 0;
            /* 0x0004 = ENABLE_VIRTUAL_TERMINAL_PROCESSING */
            if (h != INVALID_HANDLE_VALUE && GetConsoleMode(h, &m))
                estado = SetConsoleMode(h, m | 0x0004) != 0;
#else
            const char *term = getenv("TERM");
            estado = isatty(STDOUT_FILENO) && term && strcmp(term, "dumb") != 0;
#endif
        }
    }
    return estado;
}

static const char *estilo(Estilo e) {
    static const char *const codigos[] = {
        "\033[0m",        /* ST_RESET                                   */
        "\033[1;33m",     /* ST_OURO: dourado brilhante                 */
        "\033[33m",       /* ST_AMARELO: ouro escuro (bordas)           */
        "\033[1;33;40m",  /* ST_FUNDO: ouro sobre fundo escuro (titulo) */
        "\033[1;31m",     /* ST_ERRO                                    */
        "\033[1;32m",     /* ST_OK                                      */
        "\033[2;37m"      /* ST_SUAVE: texto secundario                 */
    };
    
    return cores_ativas() ? codigos[e] : "";
}

static void imprimir_borda(char c, Estilo e) {
    int i;
    printf("%s", estilo(e));

    for (i = 0; i < LARGURA; i++) 
        putchar(c);

    printf("%s\n", estilo(ST_RESET));
}

static void imprimir_centralizado(const char *texto, Estilo e) {
    int tam = (int)strlen(texto);
    int pad = tam < LARGURA ? (LARGURA - tam) / 2 : 0;
    printf("%*s%s%s%s\n", pad, "", estilo(e), texto, estilo(ST_RESET));
}

/* Linha de titulo: largura total, para o fundo escuro formar uma barra. */
static void imprimir_barra(const char *texto) {
    int tam = (int)strlen(texto);
    int esq = tam < LARGURA ? (LARGURA - tam) / 2 : 0;
    int dir = tam < LARGURA ? LARGURA - tam - esq : 0;
    printf("%s%*s%s%*s%s\n", estilo(ST_FUNDO), esq, "", texto, dir, "", estilo(ST_RESET));
}

/* Imprime 'texto' centralizado, quebrando em linhas por palavras. */
static void imprimir_quebrado(const char *texto, Estilo e) {
    size_t tam = strlen(texto), ini = 0;

    while (ini < tam) {
        char linha[LARGURA_TEXTO + 1];
        size_t fim, q;

        while (texto[ini] == ' ') 
            ini++;

        if (ini >= tam) 
            break;

        if (tam - ini <= LARGURA_TEXTO) {
            fim = tam;
        } else {
            fim = ini + LARGURA_TEXTO;
            q = fim;
            
            while (q > ini && texto[q] != ' ') 
                q--;
            
            if (q > ini) 
                fim = q;      /* quebra no ultimo espaco que cabe */
        }
        memcpy(linha, texto + ini, fim - ini);
        linha[fim - ini] = '\0';
        imprimir_centralizado(linha, e);
        ini = fim;
    }
}

/* Arte ASCII (todas as linhas de uma figura tem a mesma largura) */

static const char *const ARTE_FECHADO[] = {
    "  .--------------------.  ",
    " /  ::::::::::::::::::  \\ ",
    "/________________________\\",
    "|=====+============+=====|",
    "|     |   .----.   |     |",
    "|     |   | () |   |     |",
    "|     |   '-||-'   |     |",
    "|=====+============+=====|",
    "|________________________|",
    NULL
};

static const char *const ARTE_ABERTO[] = {
    "    *    .   $   .    *   ",
    "  .-'$*$*$*$*$*$*$*$*$*'-.",
    " /_$_*_$_*_$_*_$_*_$_*_$_\\",
    "|=====+============+=====|",
    "|     |   ABERTO   |     |",
    "|=====+============+=====|",
    "|________________________|",
    NULL
};

static void imprimir_arte(const char *const *arte, Estilo e) {
    int i;
    for (i = 0; arte[i]; i++) imprimir_centralizado(arte[i], e);
}

// Telas 

static void exibir_cabecalho(void) {
    imprimir_borda('=', ST_AMARELO);
    imprimir_barra("BAU MISTERIOSO");
    imprimir_barra("Uma mensagem protege o tesouro...");
    imprimir_borda('=', ST_AMARELO);
}

static void exibir_introducao(void) {
    limpar_terminal();
    puts("");
    exibir_cabecalho();
    puts("\nVoce encontrou um bau antigo, trancado por");
    puts("uma mensagem criptografada com a cifra de");
    puts("deslocamento. Descubra a chave para abri-lo!\n");
    printf("  - Voce tem %d tentativas (so erros consomem)\n", JOGO_TENTATIVAS_INICIAIS);
    printf("  - Abrir o bau: +%d pontos\n", JOGO_PONTOS_BAU);
    printf("  - Cada tentativa restante: +%d pontos\n", JOGO_PONTOS_TENTATIVA);
    printf("  - Analise de frequencia: -%d pontos\n", JOGO_CUSTO_ANALISE);
    printf("  - Cada dica: -%d pontos\n", JOGO_CUSTO_DICA);
}

static void exibir_medidor_tentativas(const Desafio *d) {
    char buf[96], barra[JOGO_TENTATIVAS_INICIAIS + 1];
    int i;
    
    for (i = 0; i < JOGO_TENTATIVAS_INICIAIS; i++)
        barra[i] = (i < d->tentativas_restantes) ? '*' : '-';
    
    barra[JOGO_TENTATIVAS_INICIAIS] = '\0';
    
    snprintf(buf, sizeof buf, "TENTATIVAS: %d/%d  [%s]", d->tentativas_restantes, JOGO_TENTATIVAS_INICIAIS, barra);
    imprimir_centralizado(buf, ST_OURO);
}

/* 'com_bau' desenha a arte do bau (usado so na primeira exibicao). */
static void exibir_painel(const Desafio *d, int com_bau) {
    char buf[96];

    puts("");
    exibir_cabecalho();
    puts("");

    if (com_bau) {
        imprimir_arte(ARTE_FECHADO, ST_AMARELO);
        puts("");
    }

    imprimir_centralizado("[ BAU TRANCADO ]", ST_AMARELO);
    puts("");
    imprimir_borda('-', ST_AMARELO);
    imprimir_centralizado("MENSAGEM CRIPTOGRAFADA", ST_AMARELO);
    puts("");
    imprimir_quebrado(d->cifrada, ST_OURO);
    puts("");
    exibir_medidor_tentativas(d);
    snprintf(buf, sizeof buf, "DIFICULDADE: %s", jogo_nome_dificuldade(d->dificuldade));
    imprimir_centralizado(buf, ST_SUAVE);
    snprintf(buf, sizeof buf, "PONTOS SE ABRIR AGORA: %d", jogo_calcular_pontuacao(1, d->tentativas_restantes, d->analises_usadas, d->dicas_usadas));
    imprimir_centralizado(buf, ST_SUAVE);
    imprimir_borda('-', ST_AMARELO);
    puts("");
    puts("[A] Tentar chave manualmente");
    puts("[B] Selecionar deslocamento");
    printf("[C] Analisar frequencia (-%d pts)\n", JOGO_CUSTO_ANALISE);
    printf("[D] Solicitar dica (-%d pts)\n", JOGO_CUSTO_DICA);
    puts("[E] Desistir\n");
}

static void exibir_seletor(int valor) {
    char buf[32];
    puts("");
    imprimir_borda('-', ST_AMARELO);
    imprimir_centralizado("SELETOR DE DESLOCAMENTO", ST_OURO);
    puts("");
    imprimir_centralizado("+---------+", ST_AMARELO);
    snprintf(buf, sizeof buf, "|   %02d    |", valor);
    imprimir_centralizado(buf, ST_OURO);
    imprimir_centralizado("+---------+", ST_AMARELO);
    puts("");
    puts("  [A] Anterior");
    puts("  [D] Proximo");
    puts("  [ENTER] Confirmar chave");
    puts("  [V] Voltar (ou ESC + ENTER)");
    imprimir_borda('-', ST_AMARELO);
}

// ENTRADA: leitura de linhas e validacao

enum { OPC_EOF = -1, OPC_INVALIDA = 0, OPC_ENTER = '\n', OPC_ESC = 27 };

/* Le uma linha de stdin sem estourar o buffer. Retorna 0 em EOF. */
static int ler_linha_jogo(const char *prompt, char *dest, size_t tam) {
    size_t n;
    printf("%s", prompt);
    fflush(stdout);
    
    if (!fgets(dest, (int)tam, stdin)) {
        dest[0] = '\0';
        return 0;
    }

    n = strcspn(dest, "\r\n");
    
    if (dest[n] == '\0' && n == tam - 1) {      /* linha maior que o buffer: descarta o resto */
        int c;
        while ((c = getchar()) != '\n' && c != EOF) { }
    }

    dest[n] = '\0';
    return 1;
}

/* Converte uma linha em uma "opcao": linha vazia -> OPC_ENTER; um unico
   caractere -> esse caractere em maiuscula; qualquer outra coisa -> invalida. */
static int linha_para_opcao(const char *linha) {
    const char *p = linha;
    int c;
    
    while (*p == ' ' || *p == '\t') 
        p++;
    
    if (*p == '\0') 
        return OPC_ENTER;
   
    c = (unsigned char)*p++;
    
    while (*p == ' ' || *p == '\t') 
        p++;
    
    if (*p != '\0') 
        return OPC_INVALIDA;
    
    return toupper(c);
}

static int ler_opcao(const char *prompt) {
    char buf[TAM_LINHA];
    
    if (!ler_linha_jogo(prompt, buf, sizeof buf)) 
        return OPC_EOF;

    return linha_para_opcao(buf);
}

/* Interpreta a linha inteira como inteiro decimal (aceita espacos nas pontas). */
static int interpretar_inteiro(const char *txt, long *valor) {
    char *fim;
    long v;
    errno = 0;

    v = strtol(txt, &fim, 10);

    if (fim == txt || errno == ERANGE) 
        return 0;

    while (*fim == ' ' || *fim == '\t') 
        fim++;

    if (*fim != '\0') 
        return 0;

    *valor = v;

    return 1;
}

/* Digitacao manual. Retorna 1 (chave valida em *chave), 0 (voltar) ou -1 (EOF).
   Entradas invalidas nao consomem tentativas: pede-se de novo. */
static int ler_chave_manual(int *chave) {
    char buf[TAM_LINHA];
    long v;

    for (;;) {
        if (!ler_linha_jogo("Digite o deslocamento (1-25, V para voltar): ", buf, sizeof buf))
            return -1;
        
        if (linha_para_opcao(buf) == 'V') 
            return 0;
        
        if (!interpretar_inteiro(buf, &v)) {
            printf("%sEntrada invalida: digite apenas um numero inteiro.%s\n", estilo(ST_ERRO), estilo(ST_RESET));
            continue;
        }

        if (v < JOGO_CHAVE_MIN || v > JOGO_CHAVE_LIMITE) {
            printf("%sValor fora do intervalo permitido (%d a %d).%s\n", estilo(ST_ERRO), JOGO_CHAVE_MIN, JOGO_CHAVE_LIMITE, estilo(ST_RESET));
            continue;
        }

        *chave = (int)v;

        return 1;
    }
}

// ACOES DO JOGADOR

/* Testa o palpite, mostra a mensagem obtida e o resultado. */
static void aplicar_palpite(Desafio *d, int chave) {
    char obtida[JOGO_TAM_MSG];

    printf("\nTestando chave %d...\n\n", chave);
    
    if (jogo_decifrar_texto(d->cifrada, obtida, sizeof obtida, chave, d->modo) != 0) {
        puts("Erro interno ao descriptografar.");
        return;
    }

    puts("Mensagem descriptografada:");
    imprimir_quebrado(obtida, ST_OURO);
    puts("");

    if (jogo_testar_chave(d, chave) == 1) {
        printf("%sParabens! Voce abriu o bau!%s\n", estilo(ST_OK), estilo(ST_RESET));
    } else if (d->estado == JOGO_PERDEU) {
        printf("%sChave incorreta! Acabaram as tentativas.%s\n", estilo(ST_ERRO), estilo(ST_RESET));
    } else {
        printf("%sChave incorreta! Restam %d tentativa(s).%s\n", estilo(ST_ERRO), d->tentativas_restantes, estilo(ST_RESET));
    }
    pausar_e_limpar();
}

static void acao_chave_manual(Desafio *d) {
    int chave, r = ler_chave_manual(&chave);
    if (r < 0) d->estado = JOGO_DESISTIU;       /* EOF na entrada */
    else if (r > 0) aplicar_palpite(d, chave);
}

static void acao_seletor(Desafio *d) {
    for (;;) {
        limpar_terminal();
        int op;
        exibir_seletor(d->seletor);
        op = ler_opcao("Comando: ");

        if (op == OPC_EOF) { 
            d->estado = JOGO_DESISTIU; 
            return; 
        }

        if (op == 'A') {
            d->seletor = (d->seletor <= JOGO_CHAVE_MIN) ? JOGO_CHAVE_LIMITE : d->seletor - 1;
        } else if (op == 'D') {
            d->seletor = (d->seletor >= JOGO_CHAVE_LIMITE) ? JOGO_CHAVE_MIN : d->seletor + 1;
        } else if (op == OPC_ENTER) {
            aplicar_palpite(d, d->seletor);
            return;
        } else if (op == 'V' || op == OPC_ESC) {
            limpar_terminal();
            return;
        } else {
            printf("%sComando invalido.%s\n", estilo(ST_ERRO), estilo(ST_RESET));
        }
    }
}

/* Indices das (ate) 3 letras mais frequentes; devolve quantas ha com freq > 0. */
static int letras_mais_frequentes(const double f[26], int idx[3]) {
    int usado[26] = { 0 }, n = 0, k, i;
    
    for (k = 0; k < 3; k++) {
        
        int melhor = -1;
        
        for (i = 0; i < 26; i++)
            if (!usado[i] && f[i] > 0.0 && (melhor < 0 || f[i] > f[melhor])) 
                melhor = i;

        if (melhor < 0) 
            break;

        usado[melhor] = 1;
        idx[n++] = melhor;
    }
    return n;
}

static void acao_frequencia(Desafio *d) {
    double freq[26];
    int idx[3], n, i;

    limpar_terminal();

    if (jogo_frequencias_mensagem(d->cifrada, freq) != 0) {
        printf("%sNao foi possivel analisar a mensagem (nenhum ponto foi gasto).%s\n", estilo(ST_ERRO), estilo(ST_RESET));
        return;
    }

    d->analises_usadas++;                 /* consome pontos, nunca tentativas */

    n = letras_mais_frequentes(freq, idx);
    
    puts("");
    imprimir_borda('=', ST_AMARELO);
    imprimir_centralizado("ANALISE DE FREQUENCIA", ST_OURO);
    imprimir_borda('=', ST_AMARELO);
    puts("\nLetras mais frequentes na mensagem cifrada:\n");
    
    for (i = 0; i < n; i++)
        printf("  %s%c: %5.2f%%%s\n", estilo(ST_OURO), 'A' + idx[i], freq[idx[i]], estilo(ST_RESET));
    
    puts("\nUtilize essas informacoes para descobrir");
    puts("o deslocamento utilizado.");
    puts("Em portugues, as letras mais comuns sao");
    puts("A, E e O.");
    
    if (d->dificuldade == JOGO_FACIL)
        printf("%s\nAviso: mensagem curta, a estatistica e pouco confiavel.%s\n", estilo(ST_SUAVE), estilo(ST_RESET));
    
    imprimir_borda('=', ST_AMARELO);
    printf("%sCusto: -%d pontos (nenhuma tentativa consumida)%s\n", estilo(ST_SUAVE), JOGO_CUSTO_ANALISE, estilo(ST_RESET));
    pausar_e_limpar();
}

static void acao_dica(Desafio *d) {
    char texto[128];

    limpar_terminal();

    if (jogo_dica(d, d->dicas_usadas, texto, sizeof texto) != 0) {
        puts("Nao ha mais dicas disponiveis (nenhum ponto foi gasto).");
        return;
    }
    
    d->dicas_usadas++;                    /* consome pontos, nunca tentativas */

    puts("");
    imprimir_borda('-', ST_AMARELO);
    printf("%sDICA %d/%d%s\n", estilo(ST_OURO), d->dicas_usadas, JOGO_NUM_DICAS, estilo(ST_RESET));
    printf("%s\n", texto);
    imprimir_borda('-', ST_AMARELO);
    printf("%sCusto: -%d pontos (nenhuma tentativa consumida)%s\n", estilo(ST_SUAVE), JOGO_CUSTO_DICA, estilo(ST_RESET));
    pausar_e_limpar();
}

static void acao_desistir(Desafio *d) {
    int op = ler_opcao("Tem certeza que deseja desistir? (S/N): ");
    if (op == 'S' || op == OPC_EOF) d->estado = JOGO_DESISTIU;
}

// FLUXO DO DESAFIO

static void executar_desafio(Desafio *d) {
    int primeira = 1;

    while (d->estado == JOGO_EM_ANDAMENTO) {
        int op;
        
        exibir_painel(d, primeira);
        primeira = 0;
        op = ler_opcao("Escolha: ");

        switch (op) {
            case OPC_EOF: d->estado = JOGO_DESISTIU; break;
            case 'A': acao_chave_manual(d); break;
            case 'B': acao_seletor(d);      break;
            case 'C': acao_frequencia(d);   break;
            case 'D': acao_dica(d);         break;
            case 'E': acao_desistir(d);     break;
            default:
                printf("%sOpcao invalida. Escolha de A a E.%s\n", estilo(ST_ERRO), estilo(ST_RESET));
                pausar_e_limpar();
                break;
        }
    }
}

static void linha_pontuacao(const char *rotulo, int valor) {
    printf("  %-32s %+5d\n", rotulo, valor);
}

static void exibir_resultado(const Desafio *d) {
    char rotulo[48];
    int abriu = (d->estado == JOGO_VENCEU);

    limpar_terminal();

    puts("");
    
    if (abriu) {
        imprimir_arte(ARTE_ABERTO, ST_OURO);
        puts("");
        imprimir_centralizado("O BAU FOI ABERTO!", ST_OK);
    } else {
        imprimir_arte(ARTE_FECHADO, ST_ERRO);
        puts("");
        imprimir_centralizado(d->estado == JOGO_PERDEU ? "O BAU PERMANECE TRANCADO..." : "VOCE DESISTIU DO DESAFIO.", ST_ERRO);
    }

    puts("");
    imprimir_borda('=', ST_AMARELO);
    imprimir_centralizado("RESULTADO", ST_OURO);
    imprimir_borda('=', ST_AMARELO);
    printf("Bau aberto: %s\n", abriu ? "SIM" : "NAO");
    printf("Chave correta: %d\n", d->chave);
    puts("Mensagem original:");
    imprimir_quebrado(d->original, ST_OURO);
    printf("Tentativas utilizadas: %d (%d incorreta(s))\n", d->palpites, JOGO_TENTATIVAS_INICIAIS - d->tentativas_restantes);

    puts("\nPontuacao:");
    linha_pontuacao("Bau aberto", abriu ? JOGO_PONTOS_BAU : 0);
    snprintf(rotulo, sizeof rotulo, "Tentativas restantes (%d x %d)", abriu ? d->tentativas_restantes : 0, JOGO_PONTOS_TENTATIVA);
    linha_pontuacao(rotulo, abriu ? JOGO_PONTOS_TENTATIVA * d->tentativas_restantes : 0);
    snprintf(rotulo, sizeof rotulo, "Analises de frequencia (%d)", d->analises_usadas);
    linha_pontuacao(rotulo, -JOGO_CUSTO_ANALISE * d->analises_usadas);
    snprintf(rotulo, sizeof rotulo, "Dicas (%d)", d->dicas_usadas);
    linha_pontuacao(rotulo, -JOGO_CUSTO_DICA * d->dicas_usadas);
    printf("  %sPONTUACAO FINAL: %d%s\n", estilo(ST_OURO), jogo_pontuacao(d), estilo(ST_RESET));
    imprimir_borda('=', ST_AMARELO);
}

/* Menu de dificuldade. Retorna 1 com *dif preenchida, ou 0 se o jogador voltou. */
static int escolher_dificuldade(Dificuldade *dif) {
    for (;;) {
        char buf[TAM_LINHA];
        long v;

        puts("\nEscolha a dificuldade:");
        printf("  [1] Facil    - mensagens curtas, chaves 1 a %d\n", jogo_chave_maxima(JOGO_FACIL));
        printf("  [2] Medio    - mensagens maiores, chaves 1 a %d\n", jogo_chave_maxima(JOGO_MEDIO));
        printf("  [3] Dificil  - mensagens longas, chaves 1 a %d\n", jogo_chave_maxima(JOGO_DIFICIL));
        puts("  [0] Voltar ao menu principal");

        if (!ler_linha_jogo("Dificuldade: ", buf, sizeof buf)) 
            return 0;
        
        if (!interpretar_inteiro(buf, &v) || v < 0 || v > 3) {
            printf("%sOpcao invalida.%s\n", estilo(ST_ERRO), estilo(ST_RESET));
            continue;
        }

        if (v == 0) 
            return 0;

        *dif = (Dificuldade)v;
        pausar_e_limpar();
        return 1;
    }
}

void iniciar_jogo(Modo modo) {
    Desafio d;
    Dificuldade dif;

    if (modo != MODO_LETRAS) {
        puts("\n[Bau Misterioso] Indisponivel no modo ASCII estendido.");
        puts("O jogo usa a cifra de letras (a-z, mod 26) e a analise de frequencia");
        puts("so existe nesse modo. Use a opcao 5 do menu para trocar de modo.");
        return;
    }

    exibir_introducao();

    if (!escolher_dificuldade(&dif)) {
        puts("\nVoltando ao menu principal.");
        return;
    }
    
    if (jogo_gerar_desafio(&d, dif, modo) != 0) {
        puts("Erro ao gerar o desafio.");
        return;
    }

    executar_desafio(&d);
    exibir_resultado(&d);
}
