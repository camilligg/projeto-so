#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdbool.h>
#include "game.h"

 // THREAD DE CARRO (1 instância por carro)
void *thread_carro(void *arg) {
    int id = *(int *)arg;

    // Barreira de largada:
    // Todos os carros aguardam aqui até a main() dar o sinal de partida
    sem_wait(&sem_largada);

    while (true) {
        bool precisa_pit = false;
        bool jogo_acabou = false;

        // Entra na Região Crítica para ler/atualizar estado
        sem_wait(&sem_estado);

        if (!estado.corrida_ativa || estado.carros[id].terminou) {
            jogo_acabou = true;
        } else {
            Carro *meu_carro = &estado.carros[id];

            // Atualiza posição, combustível e pneus 
            jogo_atualizar_carro(meu_carro);

            // Verifica se o carro vai entrar no pit stop neste ciclo 
            if (meu_carro->jogador) {
                if (meu_carro->fazer_pitstop) {
                    precisa_pit = true;
                    meu_carro->fazer_pitstop = false; // Consome o comando do jogador
                }
            } else {
                // entra no box se combustível ou pneus < 25% 
                if (meu_carro->combustivel < 25 || meu_carro->pneus < 25) {
                    precisa_pit = true;
                }
            }

            // Verifica condição de vitória ou fim da corrida
            if (meu_carro->volta_atual > TOTAL_VOLTAS) {
                meu_carro->terminou = true;
                estado.carros_finalizados++;

                if (estado.vencedor_id == -1) {
                    estado.vencedor_id = id;
                }
                if (estado.carros_finalizados >= NUM_CARROS) {
                    estado.corrida_ativa = false;
                }
                jogo_acabou = true;
            }
        }

        // Sai da Região Crítica ANTES de tentar o pit stop
        // Isso evita DEADLOCK: nunca seguramos sem_estado enquanto esperamos sem_pitstop
        sem_post(&sem_estado);

        if (jogo_acabou) {
            break;
        }

        // ROTINA DE PIT STOP (limite de 2 carros)
        if (precisa_pit) {
            // Tenta ocupar uma das 2 vagas do box, se estiver no limite a thread bloqueia aqui
            sem_wait(&sem_pitstop);

            sem_wait(&sem_estado);
            estado.carros[id].fazendo_pitstop = true;
            estado.vagas_pit_ocupadas++;
            sem_post(&sem_estado);

            usleep(1500000);    // simula tempo do pitstop

            // reabastece e libera a vaga
            sem_wait(&sem_estado);
            jogo_executar_pitstop(&estado.carros[id]);
            estado.carros[id].fazendo_pitstop = false;
            estado.vagas_pit_ocupadas--;
            sem_post(&sem_estado);

            // libera a vaga para o próximo carro
            sem_post(&sem_pitstop);
        }

        // atualização do carro
        usleep(100000);
    }

    return NULL;
}

// THREAD DE ENTRADA, lê as teclas do jogador sem interferir nos outros carros
void *thread_entrada(void *arg) {
    (void)arg; 

    while (true) {
        /* Verifica se a corrida ainda está ativa */
        sem_wait(&sem_estado);
        bool ativa = estado.corrida_ativa;
        sem_post(&sem_estado);

        if (!ativa) {
            break;
        }

        char tecla = '\0';
        if (read(STDIN_FILENO, &tecla, 1) > 0) {
            sem_wait(&sem_estado);
            if (tecla == 'w' || tecla == 'W' || tecla == ' ') {
                estado.carros[0].acelerar = true;
            } else if (tecla == 'p' || tecla == 'P') {
                estado.carros[0].fazer_pitstop = true;
            } else if (tecla == 'q' || tecla == 'Q') {
                estado.corrida_ativa = false; 
            }
            sem_post(&sem_estado);
        }

        usleep(30000);
    }

    return NULL;
}

 // THREAD DE TELA 
 // Lê o estado compartilhado periodicamente e redesenha o terminal
void *thread_tela(void *arg) {
    (void)arg;

    while (true) {
        sem_wait(&sem_estado);
        bool ativa = estado.corrida_ativa;
        interface_desenhar();
        sem_post(&sem_estado);

        if (!ativa) {
            break;
        }

        usleep(100000); 
    }

    return NULL;
}