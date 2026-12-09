#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>
#include "game.h"

/* Codigos ANSI de cor e controle do terminal */
#define COR_RESET    "\033[0m"
#define COR_NEGRITO  "\033[1m"
#define COR_VERMELHO "\033[31m"
#define COR_VERDE    "\033[32m"
#define COR_AMARELO  "\033[33m"
#define COR_AZUL     "\033[34m"
#define COR_MAGENTA  "\033[35m"
#define COR_CIANO    "\033[36m"
#define COR_CINZA    "\033[90m"

#define BARRA_LARGURA 10

static struct termios term_original;
static bool term_configurado = false;
static int ordem_chegada[NUM_CARROS];
static int prox_posicao_chegada = 1;

static void atualizar_ordem_chegada(void) {
    if (estado.carros_finalizados == 0) {
        for (int i = 0; i < NUM_CARROS; i++) {
            ordem_chegada[i] = 0;
        }
        prox_posicao_chegada = 1;
        return;
    }

    if (estado.vencedor_id >= 0 && estado.vencedor_id < NUM_CARROS &&
        ordem_chegada[estado.vencedor_id] == 0) {
        ordem_chegada[estado.vencedor_id] = 1;
        if (prox_posicao_chegada < 2) {
            prox_posicao_chegada = 2;
        }
    }

    for (int i = 0; i < NUM_CARROS; i++) {
        if (estado.carros[i].terminou && ordem_chegada[i] == 0) {
            ordem_chegada[i] = prox_posicao_chegada++;
        }
    }
}

static void restaurar_sinal(int sig) {
    if (term_configurado) {
        tcsetattr(STDIN_FILENO, TCSANOW, &term_original);
        term_configurado = false;
    }
    const char *seq = "\033[?25h\033[0m\n";
    ssize_t ignorado = write(STDOUT_FILENO, seq, strlen(seq));
    (void)ignorado;
    _exit(128 + sig);
}

static const char *cor_carro(int id) {
    static const char *cores[] = {
        COR_CIANO,
        COR_AMARELO,
        COR_MAGENTA,
        COR_AZUL,
        COR_VERDE
    };
    int n = (int)(sizeof(cores) / sizeof(cores[0]));
    return cores[id % n];
}

static const char *cor_recurso(int valor) {
    if (valor <= 25) {
        return COR_VERMELHO;
    }
    if (valor <= 55) {
        return COR_AMARELO;
    }
    return COR_VERDE;
}

static void imprimir_barra(int valor, int maximo) {
    int preenchido = 0;
    if (maximo > 0 && valor > 0) {
        preenchido = (valor * BARRA_LARGURA) / maximo;
        if (preenchido > BARRA_LARGURA) {
            preenchido = BARRA_LARGURA;
        }
    }

    printf("%s[", cor_recurso(valor));
    for (int i = 0; i < BARRA_LARGURA; i++) {
        putchar(i < preenchido ? '#' : '-');
    }
    printf("]%s %3d%%", COR_RESET, valor);
}

static void imprimir_pista_carro(const Carro *c) {
    int pos = c->posicao;
    if (c->terminou) {
        pos = TAMANHO_PISTA - 1;
    } else if (pos < 0) {
        pos = 0;
    } else if (pos >= TAMANHO_PISTA) {
        pos = TAMANHO_PISTA - 1;
    }

    putchar('|');
    for (int i = 0; i < TAMANHO_PISTA; i++) {
        if (i == pos) {
            if (c->fazendo_pitstop) {
                printf("%s%sP%s", COR_NEGRITO, COR_AMARELO, COR_RESET);
            } else if (c->terminou) {
                printf("%s%s#%s", COR_NEGRITO, COR_VERDE, COR_RESET);
            } else {
                printf("%s%s>%s", COR_NEGRITO, cor_carro(c->id), COR_RESET);
            }
        } else if (i < pos) {
            printf("%s=%s", COR_CINZA, COR_RESET);
        } else {
            putchar('.');
        }
    }
    putchar('|');
}

static int progresso_carro(const Carro *c) {
    if (c->terminou) {
        return (TOTAL_VOLTAS + 1) * TAMANHO_PISTA;
    }
    return (c->volta_atual - 1) * TAMANHO_PISTA + c->posicao;
}

static void exibir_menu_inicial(void) {
    printf("\033[2J\033[H");
    printf("%s%s==========================================================================%s\n",
           COR_NEGRITO, COR_CIANO, COR_RESET);
    printf("%s%s                 Corrida de Threads - SO os mais rapidos                  %s\n",
           COR_NEGRITO, COR_CIANO, COR_RESET);
    printf("%s%s==========================================================================%s\n\n",
           COR_NEGRITO, COR_CIANO, COR_RESET);

    printf("  Dispute %s%d voltas%s contra %sTanenbaum%s, %sSilberschatz%s e %sStallings%s!\n\n",
           COR_NEGRITO, TOTAL_VOLTAS, COR_RESET,
           COR_AMARELO, COR_RESET,
           COR_MAGENTA, COR_RESET,
           COR_AZUL, COR_RESET);

    printf("  %sComo funciona:%s\n", COR_NEGRITO, COR_RESET);
    printf("  - Cada carro corre de forma independente em sua propria thread.\n");
    printf("  - Combustivel e pneus se desgastam; se zerarem, o carro perde ritmo.\n");
    printf("  - O Pit Stop recarrega tudo para 100%%, mas tem apenas %s%d vagas%s:\n",
           COR_NEGRITO, VAGAS_PITSTOP, COR_RESET);
    printf("    se estiver lotado, o carro espera na fila ate uma vaga liberar.\n");
    printf("  - Vence quem completar as %d voltas primeiro.\n\n", TOTAL_VOLTAS);

    printf("  %sControles:%s\n", COR_NEGRITO, COR_RESET);
    printf("    %s[W]%s ou %s[Espaco]%s  -> Ativar turbo (mais rapido, maior desgaste)\n",
           COR_NEGRITO, COR_RESET, COR_NEGRITO, COR_RESET);
    printf("    %s[P]%s              -> Entrar no Pit Stop\n", COR_NEGRITO, COR_RESET);
    printf("    %s[Q]%s              -> Sair do jogo\n\n", COR_NEGRITO, COR_RESET);

    printf("--------------------------------------------------------------------------\n\n");
    printf("                    %s%s>>> Pressione [X] para iniciar <<<%s\n",
           COR_NEGRITO, COR_VERDE, COR_RESET);
    printf("                             %s([Q] para sair)%s\n", COR_CINZA, COR_RESET);
    fflush(stdout);

    /* Em execucao nao-interativa (pipe/teste), nao bloqueia aguardando tecla */
    if (!isatty(STDIN_FILENO)) {
        return;
    }

    char tecla = '\0';
    while (true) {
        if (read(STDIN_FILENO, &tecla, 1) > 0) {
            if (tecla == 'x' || tecla == 'X') {
                break;
            }
            if (tecla == 'q' || tecla == 'Q') {
                estado.corrida_ativa = false;
                break;
            }
        }
        usleep(30000);
    }

    /* Limpa o menu antes de desenhar a pista */
    printf("\033[2J\033[H");
    fflush(stdout);
}

/* Configura o terminal em modo nao-canonico e nao-bloqueante para leitura
 * imediata das teclas pela thread_entrada sem travar ao fim da corrida. */
void interface_configurar_terminal(void) {
    if (isatty(STDIN_FILENO)) {
        if (tcgetattr(STDIN_FILENO, &term_original) == 0) {
            struct termios novo = term_original;
            novo.c_lflag &= (tcflag_t)~(ICANON | ECHO);
            novo.c_cc[VMIN] = 0;
            novo.c_cc[VTIME] = 0;

            if (tcsetattr(STDIN_FILENO, TCSANOW, &novo) == 0) {
                term_configurado = true;
            }
        }
    }

    signal(SIGINT, restaurar_sinal);
    signal(SIGTERM, restaurar_sinal);

    /* Oculta o cursor e exibe a tela inicial antes da largada */
    printf("\033[?25l");
    fflush(stdout);
    exibir_menu_inicial();
}

/* Restaura o terminal para o estado original ao encerrar o jogo. */
void interface_restaurar_terminal(void) {
    if (term_configurado) {
        tcsetattr(STDIN_FILENO, TCSANOW, &term_original);
        term_configurado = false;
    }

    signal(SIGINT, SIG_DFL);
    signal(SIGTERM, SIG_DFL);

    printf("\033[?25h%s\n", COR_RESET);
    fflush(stdout);
}

/* Renderiza pista, status dos carros, vagas do pit stop e placar.
 * Nao adquire sem_estado, pois ja e chamada dentro da regiao critica
 * pela thread_tela (e ao final na main apos o join de todas as threads). */
void interface_desenhar(void) {
    atualizar_ordem_chegada();

    /* Posiciona cursor no topo sem limpar a tela inteira (evita cintilacao) */
    printf("\033[H");

    printf("%s%s==========================================================================%s\033[K\n",
           COR_NEGRITO, COR_CIANO, COR_RESET);
    printf("%s%s                 Corrida de Threads - SO os mais rapidos                  %s\033[K\n",
           COR_NEGRITO, COR_CIANO, COR_RESET);
    printf("%s%s==========================================================================%s\033[K\n",
           COR_NEGRITO, COR_CIANO, COR_RESET);

    /* Status do semaforo contador do pit stop */
    printf(" Voltas: %s%d%s   |   Pit Stop (semaforo): ",
           COR_NEGRITO, TOTAL_VOLTAS, COR_RESET);
    for (int v = 0; v < VAGAS_PITSTOP; v++) {
        if (v < estado.vagas_pit_ocupadas) {
            printf("%s[OCUPADA]%s ", COR_AMARELO, COR_RESET);
        } else {
            printf("%s[ LIVRE ]%s ", COR_VERDE, COR_RESET);
        }
    }
    printf("(%d/%d)\033[K\n", estado.vagas_pit_ocupadas, VAGAS_PITSTOP);

    printf("--------------------------------------------------------------------------\033[K\n");

    /* Pista e telemetria de cada carro */
    for (int i = 0; i < NUM_CARROS; i++) {
        const Carro *c = &estado.carros[i];
        int volta_exibida = c->volta_atual > TOTAL_VOLTAS ? TOTAL_VOLTAS : c->volta_atual;

        printf(" %s%s%-12s%s ", COR_NEGRITO, cor_carro(c->id), c->nome, COR_RESET);
        imprimir_pista_carro(c);
        printf(" V%d/%d\033[K\n", volta_exibida, TOTAL_VOLTAS);

        printf("              Comb: ");
        imprimir_barra(c->combustivel, COMBUSTIVEL_MAX);
        printf("  Pneus: ");
        imprimir_barra(c->pneus, PNEUS_MAX);
        printf("  ");

        if (c->terminou) {
            if (estado.vencedor_id == c->id) {
                printf("%s%s[VENCEDOR!]%s", COR_NEGRITO, COR_VERDE, COR_RESET);
            } else {
                printf("%s[FINALIZOU]%s", COR_VERDE, COR_RESET);
            }
        } else if (c->fazendo_pitstop) {
            printf("%s%s[NO PIT STOP]%s", COR_NEGRITO, COR_AMARELO, COR_RESET);
        } else if (!c->jogador &&
                   (c->combustivel < 25 || c->pneus < 25) &&
                   estado.vagas_pit_ocupadas >= VAGAS_PITSTOP) {
            printf("%s%s[FILA DO BOX]%s", COR_NEGRITO, COR_MAGENTA, COR_RESET);
        } else if (c->jogador && c->fazer_pitstop) {
            printf("%s[INDO PRO BOX]%s", COR_AMARELO, COR_RESET);
        } else if (c->combustivel <= 0 || c->pneus <= 0) {
            printf("%s%s[DESGASTE!]%s", COR_NEGRITO, COR_VERMELHO, COR_RESET);
        } else if (c->velocidade == VELOCIDADE_TURBO) {
            printf("%s%s[TURBO!]%s", COR_NEGRITO, COR_CIANO, COR_RESET);
        } else {
            printf("%s[NA PISTA]%s", COR_CINZA, COR_RESET);
        }
        printf("\033[K\n\033[K\n");
    }

    printf("--------------------------------------------------------------------------\033[K\n");

    if (estado.corrida_ativa) {
        printf(" Controles: %s[W / Espaco]%s Turbo   %s[P]%s Entrar no Pit Stop   %s[Q]%s Sair\033[K\n",
               COR_NEGRITO, COR_RESET,
               COR_NEGRITO, COR_RESET,
               COR_NEGRITO, COR_RESET);
    } else {
        printf(" %s%s=== FIM DE CORRIDA ===%s\033[K\n", COR_NEGRITO, COR_VERDE, COR_RESET);
        if (estado.vencedor_id >= 0 && estado.vencedor_id < NUM_CARROS) {
            const Carro *v = &estado.carros[estado.vencedor_id];
            printf(" Vencedor: %s%s%s%s", COR_NEGRITO, cor_carro(v->id), v->nome, COR_RESET);
            if (v->jogador) {
                printf(" %s- Parabens, voce venceu a corrida!%s", COR_VERDE, COR_RESET);
            } else {
                printf(" %s- Tente gerenciar melhor o turbo e o pit stop!%s", COR_AMARELO, COR_RESET);
            }
            printf("\033[K\n");
        } else {
            printf(" Corrida encerrada pelo jogador.\033[K\n");
        }

        /* Classificacao ordenada por chegada e progresso */
        int ordem[NUM_CARROS];
        for (int i = 0; i < NUM_CARROS; i++) {
            ordem[i] = i;
        }
        for (int i = 0; i < NUM_CARROS - 1; i++) {
            for (int j = i + 1; j < NUM_CARROS; j++) {
                int a = ordem[i];
                int b = ordem[j];
                bool b_melhor = false;

                if (ordem_chegada[a] > 0 && ordem_chegada[b] > 0) {
                    b_melhor = ordem_chegada[b] < ordem_chegada[a];
                } else if (ordem_chegada[b] > 0) {
                    b_melhor = true;
                } else if (ordem_chegada[a] == 0) {
                    b_melhor = progresso_carro(&estado.carros[b]) >
                               progresso_carro(&estado.carros[a]);
                }

                if (b_melhor) {
                    ordem[i] = b;
                    ordem[j] = a;
                }
            }
        }

        printf(" Classificacao: ");
        for (int i = 0; i < NUM_CARROS; i++) {
            const Carro *c = &estado.carros[ordem[i]];
            printf("%d.%s%s%s%s", i + 1, cor_carro(c->id), c->nome, COR_RESET,
                   (i + 1 < NUM_CARROS) ? "  |  " : "");
        }
        printf("\033[K\n");
    }

    /* Limpa eventual sobra abaixo da ultima linha */
    printf("\033[J");
    fflush(stdout);
}
