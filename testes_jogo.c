#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ctype.h>
#include <assert.h>
#include "cifra.h"
#include "Frequencia.h"
#include "jogo.h"

static const Dificuldade NIVEIS_TESTE[3] = { JOGO_FACIL, JOGO_MEDIO, JOGO_DIFICIL };

static int arquivo_existe(const char *nome) {
    FILE *f = fopen(nome, "rb");
    if (f) fclose(f);
    return f != NULL;
}

/* 1-2: niveis e validacao de parametros */
static void testa_niveis_e_validacao(void) {
    Desafio d;
    
    assert(jogo_chave_maxima(JOGO_FACIL) == 5);
    assert(jogo_chave_maxima(JOGO_MEDIO) == 13);
    assert(jogo_chave_maxima(JOGO_DIFICIL) == 25);
    assert(jogo_chave_maxima((Dificuldade)0) == 0 && jogo_chave_maxima((Dificuldade)4) == 0);
    
    for (int i = 0; i < 3; i++) 
        assert(jogo_num_mensagens(NIVEIS_TESTE[i]) > 0);

    assert(jogo_montar_desafio(&d, JOGO_FACIL, 0, 0, MODO_LETRAS) == -1);    /* chave 0       */
    assert(jogo_montar_desafio(&d, JOGO_FACIL, 0, 6, MODO_LETRAS) == -1);    /* > max facil   */
    assert(jogo_montar_desafio(&d, JOGO_MEDIO, 0, 14, MODO_LETRAS) == -1);   /* > max medio   */
    assert(jogo_montar_desafio(&d, JOGO_DIFICIL, 0, 26, MODO_LETRAS) == -1);
    assert(jogo_montar_desafio(&d, JOGO_FACIL, 0, -3, MODO_LETRAS) == -1);   /* negativa      */
    assert(jogo_montar_desafio(&d, JOGO_FACIL, -1, 3, MODO_LETRAS) == -1);   /* indice        */
    assert(jogo_montar_desafio(&d, JOGO_FACIL, 999, 3, MODO_LETRAS) == -1);
    assert(jogo_montar_desafio(&d, (Dificuldade)7, 0, 3, MODO_LETRAS) == -1);
    assert(jogo_montar_desafio(&d, JOGO_FACIL, 0, 3, MODO_ASCII) == -1);     /* modo ASCII    */
    assert(jogo_montar_desafio(NULL, JOGO_FACIL, 0, 3, MODO_LETRAS) == -1);
    assert(jogo_montar_desafio(&d, JOGO_FACIL, 0, 3, MODO_LETRAS) == 0);
    assert(d.tentativas_restantes == JOGO_TENTATIVAS_INICIAIS && d.estado == JOGO_EM_ANDAMENTO);
}

/* 3-4: criptografia correta, ida e volta, e igualdade com o algoritmo de arquivo */
static void testa_cifra(void) {
    char buf[JOGO_TAM_MSG], dec[JOGO_TAM_MSG];

    assert(jogo_cifrar_texto("OLA MUNDO", buf, sizeof buf, 3, MODO_LETRAS) == 0);
    assert(strcmp(buf, "ROD PXQGR") == 0);
    assert(jogo_decifrar_texto(buf, dec, sizeof dec, 3, MODO_LETRAS) == 0);
    assert(strcmp(dec, "OLA MUNDO") == 0);
    assert(jogo_cifrar_texto("XYZ, abc!", buf, sizeof buf, 25, MODO_LETRAS) == 0);
    assert(strcmp(buf, "WXY, zab!") == 0);                          /* volta ao inicio, mantem pontuacao */
    assert(jogo_cifrar_texto("OLA MUNDO", buf, 5, 3, MODO_LETRAS) == -1);   /* buffer pequeno */

    for (int n = 0; n < 3; n++) {
        Dificuldade dif = NIVEIS_TESTE[n];
        
        for (int m = 0; m < jogo_num_mensagens(dif); m++) {
            for (int k = 1; k <= jogo_chave_maxima(dif); k++) {
                Desafio d;
                
                assert(jogo_montar_desafio(&d, dif, m, k, MODO_LETRAS) == 0);
                assert(strlen(d.cifrada) == strlen(d.original));
                assert(strcmp(d.cifrada, d.original) != 0);
                assert(jogo_decifrar_texto(d.cifrada, dec, sizeof dec, k, MODO_LETRAS) == 0);
                assert(strcmp(dec, d.original) == 0);
                
                for (size_t i = 0; d.original[i]; i++)               /* nao-letras ficam iguais */
                    if (!isalpha((unsigned char)d.original[i]))
                        assert(d.cifrada[i] == d.original[i]);
            }
        }
    }

    /* A cifra em memoria precisa ser identica a criptografar_arquivo() do TP. */
    for (int n = 0; n < 3; n++) {
        Dificuldade dif = NIVEIS_TESTE[n];
        
        for (int m = 0; m < jogo_num_mensagens(dif); m++) {
            Desafio d;
            char lido[JOGO_TAM_MSG] = { 0 };
            
            FILE *f;
            assert(jogo_montar_desafio(&d, dif, m, jogo_chave_maxima(dif), MODO_LETRAS) == 0);
            f = fopen("bau_teste_in.tmp", "wb");
            assert(f);
            
            fputs(d.original, f);
            fclose(f);
            
            assert(criptografar_arquivo("bau_teste_in.tmp", "bau_teste_out.tmp", d.chave, MODO_LETRAS) == 0);
            
            f = fopen("bau_teste_out.tmp", "rb");
            
            assert(f);
            assert(fread(lido, 1, sizeof lido - 1, f) == strlen(d.original));
            
            fclose(f);
            assert(strcmp(lido, d.cifrada) == 0);
        }
    }
    remove("bau_teste_in.tmp");
    remove("bau_teste_out.tmp");
}

/* 2 e 8: geracao aleatoria sempre valida e com variedade */
static void testa_geracao(void) {
    srand(12345);
    
    for (int n = 0; n < 3; n++) {
        
        Dificuldade dif = NIVEIS_TESTE[n];
        int max = jogo_chave_maxima(dif), total = jogo_num_mensagens(dif);
        int viu_chave[26] = { 0 }, viu_msg[16] = { 0 };

        for (int i = 0; i < 3000; i++) {
            
            Desafio d;
            char dec[JOGO_TAM_MSG];
            
            assert(jogo_gerar_desafio(&d, dif, MODO_LETRAS) == 0);
            assert(d.chave >= 1 && d.chave <= max);
            assert(d.indice_mensagem >= 0 && d.indice_mensagem < total);
            assert(d.tentativas_restantes == 5 && d.estado == JOGO_EM_ANDAMENTO);
            assert(jogo_decifrar_texto(d.cifrada, dec, sizeof dec, d.chave, MODO_LETRAS) == 0);
            assert(strcmp(dec, d.original) == 0);
            
            viu_chave[d.chave] = 1;
            viu_msg[d.indice_mensagem] = 1;
        }
        for (int k = 1; k <= max; k++) 
            assert(viu_chave[k]);          /* toda chave do nivel ocorre */
        
        for (int m = 0; m < total; m++) 
            assert(viu_msg[m]);           /* toda mensagem ocorre       */
    }
    {
        Desafio d;
        
        assert(jogo_gerar_desafio(&d, (Dificuldade)0, MODO_LETRAS) == -1);
        assert(jogo_gerar_desafio(&d, JOGO_FACIL, MODO_ASCII) == -1);
    }
    /* Mensagens: fácil < médio < difícil em tamanho medio */
    {
        double med[3] = { 0, 0, 0 };
        for (int n = 0; n < 3; n++) {
            Desafio d;
            for (int m = 0; m < jogo_num_mensagens(NIVEIS_TESTE[n]); m++) {
                assert(jogo_montar_desafio(&d, NIVEIS_TESTE[n], m, 1, MODO_LETRAS) == 0);
                med[n] += (double)strlen(d.original);
            }
            med[n] /= jogo_num_mensagens(NIVEIS_TESTE[n]);
        }
        assert(med[0] < med[1] && med[1] < med[2]);
    }
}

/* 5-6, 12-13: palpites, limite de tentativas, vitoria e derrota */
static void testa_palpites(void) {
    Desafio d;
    int errada;

    /* derrota: 5 erros */
    assert(jogo_montar_desafio(&d, JOGO_DIFICIL, 0, 10, MODO_LETRAS) == 0);
    errada = 11;
    
    for (int i = 1; i <= 5; i++) {
        assert(d.estado == JOGO_EM_ANDAMENTO);
        assert(jogo_testar_chave(&d, errada) == 0);
        assert(d.tentativas_restantes == 5 - i);
        errada = (errada % 25) + 1;
        
        if (errada == 10) 
            errada++;
    }
    
    assert(d.estado == JOGO_PERDEU && d.tentativas_restantes == 0 && d.palpites == 5);
    assert(jogo_testar_chave(&d, 10) == -1);                          /* nao joga depois de perder */
    assert(d.estado == JOGO_PERDEU && d.tentativas_restantes == 0);
    assert(jogo_pontuacao(&d) == 0);

    /* vitoria na primeira: nao consome tentativa */
    assert(jogo_montar_desafio(&d, JOGO_MEDIO, 0, 7, MODO_LETRAS) == 0);
    assert(jogo_testar_chave(&d, 7) == 1);
    assert(d.estado == JOGO_VENCEU && d.tentativas_restantes == 5 && d.palpites == 1);
    assert(jogo_pontuacao(&d) == 200);
    assert(jogo_testar_chave(&d, 3) == -1);

    /* vitoria apos 3 erros */
    assert(jogo_montar_desafio(&d, JOGO_MEDIO, 0, 7, MODO_LETRAS) == 0);
    assert(jogo_testar_chave(&d, 1) == 0 && jogo_testar_chave(&d, 2) == 0 && jogo_testar_chave(&d, 3) == 0);
    assert(d.tentativas_restantes == 2);
    assert(jogo_testar_chave(&d, 7) == 1);
    assert(d.estado == JOGO_VENCEU && d.palpites == 4 && jogo_pontuacao(&d) == 140);

    /* vitoria na ultima tentativa (4 erros) */
    assert(jogo_montar_desafio(&d, JOGO_FACIL, 0, 4, MODO_LETRAS) == 0);
    
    for (int k = 1; k <= 3; k++) 
        assert(jogo_testar_chave(&d, k) == 0);
    
    assert(jogo_testar_chave(&d, 5) == 0);
    assert(d.tentativas_restantes == 1 && d.estado == JOGO_EM_ANDAMENTO);
    assert(jogo_testar_chave(&d, 4) == 1 && jogo_pontuacao(&d) == 120);

    /* palpites invalidos: nada e consumido */
    assert(jogo_montar_desafio(&d, JOGO_FACIL, 0, 4, MODO_LETRAS) == 0);
    assert(jogo_testar_chave(&d, 0) == -1);
    assert(jogo_testar_chave(&d, 26) == -1);
    assert(jogo_testar_chave(&d, -4) == -1);
    assert(jogo_testar_chave(&d, 1000000) == -1);
    assert(d.tentativas_restantes == 5 && d.palpites == 0);
    assert(jogo_testar_chave(NULL, 3) == -1);
}

/* 10: dicas coerentes com a chave real e sem revelar a resposta */
static void testa_dicas(void) {
    char t[128], u[128];
    Desafio d, o;

    for (int n = 0; n < 3; n++) {
        Dificuldade dif = NIVEIS_TESTE[n];
        int max = jogo_chave_maxima(dif);
        for (int m = 0; m < jogo_num_mensagens(dif); m++) {
            for (int k = 1; k <= max; k++) {
                char esperado[32];
                assert(jogo_montar_desafio(&d, dif, m, k, MODO_LETRAS) == 0);

                assert(jogo_dica(&d, 0, t, sizeof t) == 0);          /* paridade */
                assert(strstr(t, (k % 2) ? "e IMPAR" : "e PAR") != NULL);
                assert(strstr(t, (k % 2) ? "e PAR" : "e IMPAR") == NULL);

                assert(jogo_dica(&d, 1, t, sizeof t) == 0);          /* acima/abaixo */
                snprintf(esperado, sizeof esperado, "%s %d.", k > max / 2 ? "MAIOR que" : "MENOR ou IGUAL a", max / 2);
                assert(strstr(t, esperado) != NULL);

                assert(jogo_dica(&d, 2, t, sizeof t) == 0);          /* tema */
                assert(strstr(t, d.tema) != NULL);

                assert(jogo_dica(&d, 3, t, sizeof t) == 0);          /* vogal/consoante */
                {
                    int vogal = strchr("AEIOU", toupper((unsigned char)d.original[0])) != NULL;
                    assert(strstr(t, vogal ? "VOGAL" : "CONSOANTE") != NULL);
                }

                /* nenhuma dica entrega a chave diretamente */
                for (int i = 0; i < JOGO_NUM_DICAS; i++) {
                    char direta[32];
                    
                    assert(jogo_dica(&d, i, t, sizeof t) == 0);
                    
                    snprintf(direta, sizeof direta, "chave e %d", k);
                    
                    assert(strstr(t, direta) == NULL);
                    assert(strstr(t, "deslocamento") == NULL);
                }

                /* dicas 0 e 1 nao identificam a chave sozinhas: outra chave gera o mesmo texto */
                for (int i = 0; i < 2; i++) {
                    
                    int iguais = 0;
                    assert(jogo_dica(&d, i, t, sizeof t) == 0);
                    
                    for (int j = 1; j <= max; j++) {
                        
                        assert(jogo_montar_desafio(&o, dif, m, j, MODO_LETRAS) == 0);
                        assert(jogo_dica(&o, i, u, sizeof u) == 0);
                        
                        if (strcmp(t, u) == 0) 
                            iguais++;
                    }
                    assert(iguais >= 2);
                }
            }
        }
    }
    assert(jogo_dica(&d, JOGO_NUM_DICAS, t, sizeof t) == -1);        /* acabaram as dicas */
    assert(jogo_dica(&d, -1, t, sizeof t) == -1);
    assert(jogo_dica(&d, 0, t, 3) == -1);                            /* buffer pequeno    */
    assert(jogo_dica(NULL, 0, t, sizeof t) == -1);
}

/* 9: analise de frequencia com as funcoes reais de Frequencia.c */
static void testa_frequencia(void) {
    double fc[26], fo[26], soma;
    int contagem[26];

    /* A frequencia da mensagem cifrada e a original rotacionada pela chave. */
    for (int n = 0; n < 3; n++) {
        Dificuldade dif = NIVEIS_TESTE[n];
        
        for (int m = 0; m < jogo_num_mensagens(dif); m++) {
            
            Desafio d;
            int total = 0;
            
            assert(jogo_montar_desafio(&d, dif, m, jogo_chave_maxima(dif), MODO_LETRAS) == 0);
            assert(jogo_frequencias_mensagem(d.cifrada, fc) == 0);
            assert(jogo_frequencias_mensagem(d.original, fo) == 0);

            soma = 0.0;
            
            for (int i = 0; i < 26; i++) 
                soma += fc[i];
            
            assert(fabs(soma - 100.0) < 1e-6);

            for (int i = 0; i < 26; i++) 
                assert(fabs(fc[(i + d.chave) % 26] - fo[i]) < 1e-9);

            /* confere contra contagem independente da mensagem original */
            memset(contagem, 0, sizeof contagem);
            
            for (size_t i = 0; d.original[i]; i++)
                if (isalpha((unsigned char)d.original[i])) { contagem[toupper((unsigned char)d.original[i]) - 'A']++; total++; }
            
            for (int i = 0; i < 26; i++)
                assert(fabs(fo[i] - 100.0 * contagem[i] / total) < 1e-9);
        }
    }

    /* arquivos temporarios sao removidos */
    assert(!arquivo_existe("copia.txt"));
    assert(!arquivo_existe("bau_misterioso.tmp"));

    /* sem letras, texto vazio e ponteiros nulos falham sem efeitos colaterais */
    assert(jogo_frequencias_mensagem("123 !!! ,,,", fc) == -1);
    assert(jogo_frequencias_mensagem("", fc) == -1);
    assert(jogo_frequencias_mensagem(NULL, fc) == -1);
    assert(jogo_frequencias_mensagem("abc", NULL) == -1);
    assert(!arquivo_existe("copia.txt") && !arquivo_existe("bau_misterioso.tmp"));
}

/* 11: pontuacao */
static void testa_pontuacao(void) {
    assert(jogo_calcular_pontuacao(1, 5, 0, 0) == 200);
    assert(jogo_calcular_pontuacao(1, 3, 0, 0) == 160);
    assert(jogo_calcular_pontuacao(1, 3, 1, 1) == 130);               /* 100+60-10-20 */
    assert(jogo_calcular_pontuacao(1, 1, 2, 0) == 100);
    assert(jogo_calcular_pontuacao(0, 0, 0, 0) == 0);
    assert(jogo_calcular_pontuacao(0, 2, 0, 0) == 0);                 /* sem abrir nao ha bonus */
    assert(jogo_calcular_pontuacao(0, 0, 1, 1) == 0);                 /* nunca negativa */
    assert(jogo_calcular_pontuacao(1, 5, 10, 10) == 0);               /* 200-100-200 < 0 */
    assert(jogo_calcular_pontuacao(1, 0, 0, 5) == 0);                 /* 100-100 */

    {
        Desafio d;
        assert(jogo_montar_desafio(&d, JOGO_FACIL, 0, 2, MODO_LETRAS) == 0);
        
        d.analises_usadas = 1;
        d.dicas_usadas = 2;
        
        assert(jogo_pontuacao(&d) == 0);                              /* ainda nao venceu */
        assert(jogo_testar_chave(&d, 1) == 0);                        /* 4 restantes */
        assert(jogo_testar_chave(&d, 2) == 1);
        assert(jogo_pontuacao(&d) == 100 + 80 - 10 - 40);
    }
}

int main(void) {
    testa_niveis_e_validacao();
    testa_cifra();
    testa_geracao();
    testa_palpites();
    testa_dicas();
    testa_frequencia();
    testa_pontuacao();
    puts("Todos os testes do minigame passaram.");
    return 0;
}
