# Projeto SO - Jogo com Threads e Semáforos

Trabalho da disciplina SSC0140 - Sistemas Operacionais I (ICMC/USP, Profa. Kalinka).
Entrega final: 09/12/2026.

## Integrantes

| Nome | Responsabilidade | Branch |
|---|---|---|
| (nome) | Threads e arquitetura | `feature/threads` |
| (nome) | Semáforos e sincronização | `feature/semaforos` |
| (nome) | Regras do jogo, interface e build | `feature/jogo-interface` |
| (nome) | Documentação, testes e vídeo | `feature/docs` |

## Como trabalhar neste repositório

### Regras básicas

- A `main` é sempre a versão que funciona. **Ninguém faz commit direto na `main`.**
- Cada pessoa trabalha somente na sua própria branch.
- Faça commits pequenos e frequentes, com mensagens que digam o que foi feito.

### Primeira vez (clonar e criar sua branch)

```bash
git clone https://github.com/camilligg/projeto-so.git
cd projeto-so
git checkout -b feature/nome-da-sua-branch
git push -u origin feature/nome-da-sua-branch
```

### Rotina do dia a dia

```bash
git status                      # confira se está na sua branch
git add .
git commit -m "Descrição curta do que você fez"
git push
```

### Atualizar sua branch com a main

Faça isso antes de abrir o Pull Request e sempre que alguém integrar algo na `main`:

```bash
git checkout main
git pull
git checkout feature/sua-branch
git merge main
```

Se houver conflito, abra os arquivos marcados com `<<<<<<<`, escolha o que fica, salve e rode:

```bash
git add .
git commit
```

### Integração (Pull Request)

1. No GitHub, clique em **Compare & pull request** (base: `main`).
2. Descreva brevemente o que foi feito.
3. Outra pessoa do grupo revisa em **Files changed** e aprova.
4. Faça o merge, um PR por vez, nesta ordem:
   1. `feature/threads`
   2. `feature/semaforos`
   3. `feature/jogo-interface`
   4. `feature/docs`
5. Depois de todos os merges, teste a `main` do zero (`make`) e jogue uma partida completa.

### Versão final

```bash
git tag v1.0
git push origin v1.0
```

## O jogo

Jogo de corrida no terminal, com pit stop de vagas limitadas.

- Corrida de N voltas com 4 ou 5 carros.
- O jogador controla um carro: acelera e decide quando entrar no pit stop. Os outros carros andam sozinhos.
- Combustível e pneus se desgastam. Quando acabam, o carro perde velocidade.
- O pit stop tem apenas 2 vagas, então carros que chegam juntos precisam esperar.
- Vence quem completar as voltas primeiro.

(A preencher: nome do jogo e controles do teclado.)

## Como compilar e executar

(A preencher: dependências, comando de compilação e execução.)

## Onde e por que usamos threads e semáforos

| Elemento | Uso |
|---|---|
| Thread por carro | cada carro avança na pista de forma independente |
| Thread de entrada | lê o teclado do jogador |
| Thread de tela | redesenha a pista e o placar |
| Semáforo contador (valor 2) | controla as vagas do pit stop |
| Semáforo binário (mutex) | protege o placar e o estado da pista |
| Semáforo de largada | todos os carros esperam o sinal para começar |

(A preencher: arquivo e função onde cada thread e cada semáforo é criado e usado, e por que foi necessário.)

## Divisão de arquivos

| Pessoa | Arquivos |
|---|---|
| Threads e arquitetura | `threads.c`, `main.c` |
| Semáforos e sincronização | `semaforos.c` |
| Regras, interface e build | `jogo.c`, `interface.c`, `Makefile` |
| Documentação, testes e vídeo | `README.md`, manual, roteiro do vídeo |

O arquivo `game.h` define a struct do carro (posição, combustível, pneus, volta) e as declarações das funções de cada parte. Ele é o contrato entre todos, e só deve ser alterado combinando com o grupo.

## Cronograma

- **07/12:** definir o `game.h`, subir o esqueleto e começar cada parte
- **08/12:** integrar as branches, testar, escrever o manual e gravar o vídeo
- **09/12:** revisão final e entrega
