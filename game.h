#ifndef GAME_H
#define GAME_H

#include <pthread.h>
#include <semaphore.h>
#include <stdbool.h>


// CONSTANTES
#define NUM_CARROS 4       
#define TOTAL_VOLTAS 3  
#define TAMANHO_PISTA 50         
#define VAGAS_PITSTOP 2       

#define COMBUSTIVEL_MAX 100
#define PNEUS_MAX 100     

#define VELOCIDADE_NORMAL 2
#define VELOCIDADE_TURBO 4
#define VELOCIDADE_DESGASTE 1   

// STRUCT CARRO
typedef struct {
    int id;                         
    char nome[16];                  
    bool jogador;                

    int posicao;                    
    int volta_atual;                
    int combustivel;                
    int pneus;                      
    int velocidade;                 

    bool fazendo_pitstop;   // true se esta no box
    bool terminou;  // true se completou TOTAL_VOLTAS

    // controles do jogador
    bool acelerar;
    bool fazer_pitstop;
} Carro;

// STRUCT ESTADO DO JOGO
typedef struct {
    Carro carros[NUM_CARROS];
    bool corrida_ativa;             
    int vencedor_id;                
    int carros_finalizados;         
    int vagas_pit_ocupadas;         
} EstadoJogo;

// VARIAVEIS GLOBAIS E SEMAFOROS 
extern EstadoJogo estado;

extern sem_t sem_estado;            // semaforo binario, protege leitura/escrita em 'estado'
extern sem_t sem_pitstop;           // semaforo contador - controla vagas do pit stop
extern sem_t sem_largada;           // semaforo de barreira/sincronizacao - libera largada simultânea

// PROTOTIPOS: (threads.c) 
void *thread_carro(void *arg);
void *thread_entrada(void *arg);
void *thread_tela(void *arg);

// PROTOTIPOS: (semaforos.c) 
void semaforos_inicializar(void);
void semaforos_destruir(void);

/* Operacoes seguras: repetem sem_wait em caso de EINTR. */
void sem_esperar(sem_t *sem);
void sem_sinalizar(sem_t *sem);

// PROTOTIPOS: (jogo.c e interface.c) 
void jogo_inicializar(void);
void jogo_atualizar_carro(Carro *c);
void jogo_executar_pitstop(Carro *c);

void interface_configurar_terminal(void);
void interface_restaurar_terminal(void);
void interface_desenhar(void);

#endif 