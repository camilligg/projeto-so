#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include "game.h"

sem_t sem_estado;
sem_t sem_pitstop;
sem_t sem_largada;


void semaforos_inicializar(void) {
    if (sem_init(&sem_estado, 0, 1) == -1) {
        perror("sem_init(sem_estado)");
        exit(EXIT_FAILURE);
    }

    if (sem_init(&sem_pitstop, 0, VAGAS_PITSTOP) == -1) {
        perror("sem_init(sem_pitstop)");
        sem_destroy(&sem_estado);
        exit(EXIT_FAILURE);
    }

    if (sem_init(&sem_largada, 0, 0) == -1) {
        perror("sem_init(sem_largada)");
        sem_destroy(&sem_pitstop);
        sem_destroy(&sem_estado);
        exit(EXIT_FAILURE);
    }
}


void sem_esperar(sem_t *sem) {
    while (sem_wait(sem) == -1) {
        if (errno == EINTR) {
            continue;
        }
        perror("sem_wait");
        exit(EXIT_FAILURE);
    }
}

/* libera um semáforo e trata falhas inesperadas. */
void sem_sinalizar(sem_t *sem) {
    if (sem_post(sem) == -1) {
        perror("sem_post");
        exit(EXIT_FAILURE);
    }
}

/* destrói os semáforos depois que todas as threads terminaram (join). */
void semaforos_destruir(void) {
    if (sem_destroy(&sem_largada) == -1) {
        perror("sem_destroy(sem_largada)");
    }
    if (sem_destroy(&sem_pitstop) == -1) {
        perror("sem_destroy(sem_pitstop)");
    }
    if (sem_destroy(&sem_estado) == -1) {
        perror("sem_destroy(sem_estado)");
    }
}
