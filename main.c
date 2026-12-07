#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "game.h"

EstadoJogo estado;

int main(void) {
    pthread_t threads_carros[NUM_CARROS];
    pthread_t t_entrada;
    pthread_t t_tela;
    int ids_carros[NUM_CARROS];

    // inicializa semaforos e estado inicial da corrida 
    semaforos_inicializar();
    jogo_inicializar();
    interface_configurar_terminal();

    // cria uma thread independente para cada carro
    for (int i = 0; i < NUM_CARROS; i++) {
        ids_carros[i] = i; 
        if (pthread_create(&threads_carros[i], NULL, thread_carro, &ids_carros[i]) != 0) {
            perror("Erro ao criar thread de carro");
            exit(EXIT_FAILURE);
        }
    }

    // cria a thread de leitura de teclado e a thread de renderizacao 
    if (pthread_create(&t_entrada, NULL, thread_entrada, NULL) != 0) {
        perror("Erro ao criar thread de entrada");
        exit(EXIT_FAILURE);
    }
    if (pthread_create(&t_tela, NULL, thread_tela, NULL) != 0) {
        perror("Erro ao criar thread de tela");
        exit(EXIT_FAILURE);
    }

    // libera a largada, todas as threads de carro ficam bloqueadas em sem_largada 
    for (int i = 0; i < NUM_CARROS; i++) {
        sem_sinalizar(&sem_largada);
    }

    // aguarda o encerramento limpo de todas as threads 
    for (int i = 0; i < NUM_CARROS; i++) {
        pthread_join(threads_carros[i], NULL);
    }
    pthread_join(t_entrada, NULL);
    pthread_join(t_tela, NULL);

    // desenha o placar final, restaura o terminal e destroi os semaforos
    interface_desenhar();
    interface_restaurar_terminal();
    semaforos_destruir();

    return 0;
}