#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "game.h"

/* Escala de movimento: o carro avanca 1 casa na pista a cada ESCALA_PASSO
 * unidades de velocidade acumuladas, deixando a corrida mais jogavel (~30-35s). */
#define ESCALA_PASSO 4

/* Quantos ticks o turbo permanece ativo apos o jogador apertar W/Espaco. */
#define DURACAO_TURBO_JOGADOR 6

static int acumulador_passo[NUM_CARROS];
static int turbo_restante[NUM_CARROS];
static int contador_ticks[NUM_CARROS];

/* Inicializa o estado global da corrida e os atributos de cada carro. */
void jogo_inicializar(void) {
    srand((unsigned int)time(NULL));

    estado.corrida_ativa = true;
    estado.vencedor_id = -1;
    estado.carros_finalizados = 0;
    estado.vagas_pit_ocupadas = 0;

    static const char *nomes_autores[] = {
        "Tanenbaum",
        "Silberschatz",
        "Stallings",
        "Dijkstra"
    };
    int qtd_autores = (int)(sizeof(nomes_autores) / sizeof(nomes_autores[0]));

    for (int i = 0; i < NUM_CARROS; i++) {
        Carro *c = &estado.carros[i];
        c->id = i;
        c->jogador = (i == 0);

        if (c->jogador) {
            snprintf(c->nome, sizeof(c->nome), "Jogador");
        } else {
            snprintf(c->nome, sizeof(c->nome), "%s", nomes_autores[(i - 1) % qtd_autores]);
        }

        c->posicao = 0;
        c->volta_atual = 1;
        c->combustivel = COMBUSTIVEL_MAX;
        c->pneus = PNEUS_MAX;
        c->velocidade = VELOCIDADE_NORMAL;

        c->fazendo_pitstop = false;
        c->terminou = false;
        c->acelerar = false;
        c->fazer_pitstop = false;

        acumulador_passo[i] = 0;
        turbo_restante[i] = 0;
        contador_ticks[i] = 0;
    }
}

/* Atualiza velocidade, consumo, desgaste e avanco na pista de um carro.
 * Chamada pela thread_carro dentro da regiao critica protegida por sem_estado. */
void jogo_atualizar_carro(Carro *c) {
    if (c == NULL || c->terminou || c->fazendo_pitstop) {
        return;
    }

    int id = c->id;
    contador_ticks[id]++;

    int gasto_combustivel = 0;
    int gasto_pneus = 0;

    if (c->combustivel <= 0 || c->pneus <= 0) {
        /* Sem combustivel ou pneus gastos: penalidade de velocidade */
        c->velocidade = VELOCIDADE_DESGASTE;
        c->acelerar = false;
        turbo_restante[id] = 0;
        if (contador_ticks[id] % 3 == 0) {
            gasto_combustivel = (c->combustivel > 0) ? 1 : 0;
            gasto_pneus = (c->pneus > 0) ? 1 : 0;
        }
    } else if (c->jogador) {
        if (c->acelerar) {
            turbo_restante[id] = DURACAO_TURBO_JOGADOR;
            c->acelerar = false;
        }

        if (turbo_restante[id] > 0) {
            c->velocidade = VELOCIDADE_TURBO;
            turbo_restante[id]--;
            gasto_combustivel = 2;
            gasto_pneus = 2;
        } else {
            c->velocidade = VELOCIDADE_NORMAL;
            gasto_combustivel = (contador_ticks[id] % 4 != 0) ? 1 : 0;
            gasto_pneus = (contador_ticks[id] % 3 != 0) ? 1 : 0;
        }
    } else {
        /* Pilotos rivais variam o ritmo e ativam rajadas ocasionais de turbo */
        if (turbo_restante[id] == 0 &&
            c->combustivel > 40 && c->pneus > 40 &&
            (rand() % 100) < 6) {
            turbo_restante[id] = 4 + (rand() % 4);
        }

        if (turbo_restante[id] > 0) {
            c->velocidade = VELOCIDADE_TURBO;
            turbo_restante[id]--;
            gasto_combustivel = 2;
            gasto_pneus = 2;
        } else {
            c->velocidade = VELOCIDADE_NORMAL;
            gasto_combustivel = ((rand() % 100) < 75) ? 1 : 0;
            gasto_pneus = ((rand() % 100) < 70) ? 1 : 0;
        }
    }

    c->combustivel -= gasto_combustivel;
    if (c->combustivel < 0) {
        c->combustivel = 0;
    }

    c->pneus -= gasto_pneus;
    if (c->pneus < 0) {
        c->pneus = 0;
    }

    acumulador_passo[id] += c->velocidade;
    while (acumulador_passo[id] >= ESCALA_PASSO) {
        acumulador_passo[id] -= ESCALA_PASSO;
        c->posicao++;
        if (c->posicao >= TAMANHO_PISTA) {
            c->posicao -= TAMANHO_PISTA;
            c->volta_atual++;
            if (c->volta_atual > TOTAL_VOLTAS) {
                break;
            }
        }
    }
}

/* Reabastece combustivel e troca os pneus ao concluir o pit stop. */
void jogo_executar_pitstop(Carro *c) {
    if (c == NULL) {
        return;
    }

    c->combustivel = COMBUSTIVEL_MAX;
    c->pneus = PNEUS_MAX;
    c->velocidade = VELOCIDADE_NORMAL;
    turbo_restante[c->id] = 0;
}
