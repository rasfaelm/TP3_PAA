#ifndef JOGO_H
#define JOGO_H

#include <stddef.h>
#include "cifra.h"

/*
   Minigame "Bau Misterioso"
   O jogador recebe uma mensagem cifrada com a cifra de deslocamento do
   projeto e precisa descobrir a chave para abrir o bau.
*/

/* Regras do jogo */
#define JOGO_TENTATIVAS_INICIAIS 5
#define JOGO_CHAVE_MIN           1
#define JOGO_CHAVE_LIMITE        25   /* maior valor aceito na digitacao  */
#define JOGO_PONTOS_BAU          100  /* abrir o bau                      */
#define JOGO_PONTOS_TENTATIVA    20   /* por tentativa restante           */
#define JOGO_CUSTO_ANALISE       10   /* usar analise de frequencia       */
#define JOGO_CUSTO_DICA          20   /* solicitar uma dica               */
#define JOGO_NUM_DICAS           4
#define JOGO_TAM_MSG             256

typedef enum {
    JOGO_FACIL   = 1,   /* mensagens curtas, chaves 1..5   */
    JOGO_MEDIO   = 2,   /* mensagens medias, chaves 1..13  */
    JOGO_DIFICIL = 3    /* mensagens longas, chaves 1..25  */
} Dificuldade;

typedef enum {
    JOGO_EM_ANDAMENTO,
    JOGO_VENCEU,
    JOGO_PERDEU,
    JOGO_DESISTIU
} EstadoJogo;

/* Estado completo de um desafio. */
typedef struct {
    Dificuldade dificuldade;
    Modo        modo;
    EstadoJogo  estado;
    int         indice_mensagem;
    int         chave;                    /* chave real: nunca exibida durante o desafio */
    const char *original;                 /* mensagem clara (tabela estatica)            */
    const char *tema;                     /* assunto da mensagem (usado em dica)         */
    char        cifrada[JOGO_TAM_MSG];    /* mensagem criptografada exibida ao jogador   */
    int         tentativas_restantes;
    int         palpites;                 /* chaves testadas (erradas + acerto)          */
    int         analises_usadas;
    int         dicas_usadas;
    int         seletor;                  /* posicao atual do seletor visual (1..25)     */
} Desafio;

/* Interface principal */

void iniciar_jogo(Modo modo);

/* Logica do jogo */

const char *jogo_nome_dificuldade(Dificuldade dif);
int jogo_chave_maxima(Dificuldade dif);      /* maior chave sorteavel no nivel; 0 se invalido */
int jogo_num_mensagens(Dificuldade dif);     /* mensagens cadastradas no nivel; 0 se invalido */

/* Monta um desafio determinista. Retorna 0 em sucesso e -1 se algum parametro
   for invalido (nivel, indice, chave fora de 1..chave_maxima, modo != LETRAS). */
int jogo_montar_desafio(Desafio *d, Dificuldade dif, int indice_msg, int chave, Modo modo);

/* Sorteia mensagem e chave validas para o nivel e monta o desafio. */
int jogo_gerar_desafio(Desafio *d, Dificuldade dif, Modo modo);

/* Cifra / decifra texto em memoria usando cifra_char() do projeto.
   Retorna 0 em sucesso e -1 se 'cap' for insuficiente. */
int jogo_cifrar_texto(const char *texto, char *saida, size_t cap, int chave, Modo modo);
int jogo_decifrar_texto(const char *texto, char *saida, size_t cap, int chave, Modo modo);

/* Testa um palpite. Retorna 1 se acertou (bau aberto), 0 se errou (consome uma
   tentativa; zera => derrota) e -1 se o palpite for invalido ou o desafio ja
   tiver terminado (nada e consumido). */
int jogo_testar_chave(Desafio *d, int chave);

/* Escreve em 'saida' a dica de numero 'indice' (0..JOGO_NUM_DICAS-1), gerada a
   partir da chave real sem revela-la. Retorna 0 ou -1 se nao existir a dica. */
int jogo_dica(const Desafio *d, int indice, char *saida, size_t cap);

/* Frequencia (%) de cada letra do texto, usando o pipeline de Frequencia.c
   (copiarArquivo/contarLetras/Frequencias). Retorna 0 ou -1 em erro. */
int jogo_frequencias_mensagem(const char *texto, double freq[26]);

/* Pontuacao: +100 se abriu, +20 por tentativa restante (so se abriu),
   -10 por analise, -20 por dica; nunca negativa. */
int jogo_calcular_pontuacao(int abriu, int tentativas_restantes, int analises, int dicas);
int jogo_pontuacao(const Desafio *d);

#endif
