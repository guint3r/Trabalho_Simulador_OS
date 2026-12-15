#include <stdio.h>
#include <string.h>
#include "escalonador.h"
#include "processos.h"

// Variáveis globais para estatísticas (acessíveis pelo módulo de estatísticas)
double tempo_medio_espera = 0.0;
double tempo_medio_retorno = 0.0;
double throughput = 0.0;
int total_processos_escalonados = 0;
int tempo_total_simulacao = 0;

/**
 * Critério de ordenação da fila de prontos.
 * Retorna 1 se o processo "a" deve executar antes do processo "b".
 */
typedef int (*Criterio)(const Processo *a, const Processo *b);

/* FCFS: quem foi criado primeiro (menor PID) executa primeiro. */
static int porOrdemDeCriacao(const Processo *a, const Processo *b) {
    return a->pid < b->pid;
}

/* SJF: menor tempo de execução primeiro; empate -> ordem de criação. */
static int porMenorTempo(const Processo *a, const Processo *b) {
    if (a->tempo_execucao != b->tempo_execucao) {
        return a->tempo_execucao < b->tempo_execucao;
    }
    return a->pid < b->pid;
}

/* Prioridade: maior número = maior prioridade; empate -> ordem de criação. */
static int porMaiorPrioridade(const Processo *a, const Processo *b) {
    if (a->prioridade != b->prioridade) {
        return a->prioridade > b->prioridade;
    }
    return a->pid < b->pid;
}

/**
 * Ordena o vetor de processos segundo o critério (ordenação por inserção).
 */
static void ordenar(Processo *v[], int n, Criterio vemAntes) {
    for (int i = 1; i < n; i++) {
        Processo *atual = v[i];
        int j = i - 1;
        while (j >= 0 && vemAntes(atual, v[j])) {
            v[j + 1] = v[j];
            j--;
        }
        v[j + 1] = atual;
    }
}

/**
 * Coloca em "prontos" os processos no estado READY, ordenados pelo critério,
 * e marca a chegada de todos no instante 0.
 * Retorna quantos processos foram encontrados.
 */
static int coletarProntos(Processo *prontos[], Criterio criterio) {
    int qtd = 0;
    for (int i = 0; i < num_processos; i++) {
        if (processos[i].estado == READY) {
            prontos[qtd++] = &processos[i];
        }
    }
    ordenar(prontos, qtd, criterio);
    for (int i = 0; i < qtd; i++) {
        prontos[i]->tempo_chegada = 0;
    }
    return qtd;
}

/**
 * Função auxiliar que calcula estatísticas após a simulação.
 * Recebe um vetor de processos (ponteiros) que foram executados e o número.
 */
static void calcularEstatisticas(Processo *executados[], int count, int tempo_total) {
    if (count == 0) {
        tempo_medio_espera = 0.0;
        tempo_medio_retorno = 0.0;
        throughput = 0.0;
        return;
    }
    double soma_espera = 0.0;
    double soma_retorno = 0.0;
    int terminados = 0;
    for (int i = 0; i < count; i++) {
        Processo *p = executados[i];
        if (p->estado == TERMINATED) {
            // Retorno = fim - chegada; espera = retorno - tempo executando.
            // (Vale para todos os algoritmos: no RR o processo espera várias vezes.)
            int retorno = p->tempo_fim - p->tempo_chegada;
            soma_espera += retorno - p->tempo_execucao;
            soma_retorno += retorno;
            terminados++;
        }
    }
    if (terminados > 0) {
        tempo_medio_espera = soma_espera / terminados;
        tempo_medio_retorno = soma_retorno / terminados;
    } else {
        tempo_medio_espera = 0.0;
        tempo_medio_retorno = 0.0;
    }
    // Throughput: processos terminados por unidade de tempo
    if (tempo_total > 0) {
        throughput = (double)terminados / tempo_total;
    } else {
        throughput = 0.0;
    }
    total_processos_escalonados = count;
    tempo_total_simulacao = tempo_total;
}

/**
 * Exibe o resultado da última simulação.
 */
static void exibirResultado(void) {
    printf("\nTempo total de simulacao: %d\n", tempo_total_simulacao);
    printf("Tempo medio de espera: %.2f\n", tempo_medio_espera);
    printf("Tempo medio de retorno: %.2f\n", tempo_medio_retorno);
    printf("Throughput: %.4f processos/unidade\n", throughput);
}

/**
 * Executa os processos READY um de cada vez, do início ao fim (sem preempção),
 * na ordem definida pelo critério. Base do FCFS, do SJF e da Prioridade.
 */
static void executarEmSequencia(const char *titulo, Criterio criterio) {
    Processo *prontos[MAX_PROCESSOS];
    int qtd = coletarProntos(prontos, criterio);
    if (qtd == 0) {
        printf("Nenhum processo no estado READY para escalonar.\n");
        return;
    }

    printf("\n--- Escalonamento %s ---\n", titulo);
    int tempo_atual = 0;
    for (int i = 0; i < qtd; i++) {
        Processo *p = prontos[i];
        p->estado = RUNNING;
        p->tempo_inicio = tempo_atual;
        printf("Executando Processo %d (%s, prioridade %d) por %d unidades de tempo\n",
               p->pid, p->nome, p->prioridade, p->tempo_execucao);
        tempo_atual += p->tempo_execucao;
        p->tempo_fim = tempo_atual;
        printf("Processo %d finalizado no instante %d\n", p->pid, tempo_atual);
        finalizarProcesso(p);
    }

    calcularEstatisticas(prontos, qtd, tempo_atual);
    exibirResultado();
}

/**
 * Escalonamento FCFS (First-Come, First-Served).
 * Executa os processos READY em ordem de criação (PID crescente).
 */
void escalonarFCFS() {
    executarEmSequencia("FCFS", porOrdemDeCriacao);
}

/**
 * Escalonamento SJF (Shortest Job First), não preemptivo.
 * Executa primeiro o processo READY com menor tempo de execução.
 * Como todos chegam no instante 0, o resultado é o mesmo da versão
 * preemptiva (SRTF).
 */
void escalonarSJF() {
    executarEmSequencia("SJF (menor tempo primeiro)", porMenorTempo);
}

/**
 * Escalonamento por Prioridade, não preemptivo.
 * Executa primeiro o processo READY com maior prioridade (0 a 10).
 * Como todos chegam no instante 0, o resultado é o mesmo da versão preemptiva.
 */
void escalonarPrioridade() {
    executarEmSequencia("por Prioridade (maior primeiro)", porMaiorPrioridade);
}

/**
 * Escalonamento Round Robin.
 * O usuário fornece o quantum. Os processos READY são executados em fila circular.
 */
void escalonarRoundRobin(int quantum) {
    if (quantum <= 0) {
        printf("Quantum deve ser positivo.\n");
        return;
    }

    // Coletar processos prontos, na ordem de criação
    Processo *prontos[MAX_PROCESSOS];
    int qtd = coletarProntos(prontos, porOrdemDeCriacao);
    if (qtd == 0) {
        printf("Nenhum processo no estado READY para escalonar.\n");
        return;
    }

    printf("\n--- Escalonamento Round Robin (quantum = %d) ---\n", quantum);
    int tempo_atual = 0;

    // Guardar o tempo restante de cada processo (cópia do tempo_execucao)
    int restante[MAX_PROCESSOS];
    for (int i = 0; i < qtd; i++) {
        restante[i] = prontos[i]->tempo_execucao;
    }

    int ja_executou[MAX_PROCESSOS] = {0}; // marca a primeira execução de cada processo

    // Fila circular: usamos índice (fila[0..qtd-1])
    int fila[MAX_PROCESSOS];
    for (int i = 0; i < qtd; i++) fila[i] = i;
    int head = 0;
    int count = qtd; // número de processos na fila (ainda não terminados)

    while (count > 0) {
        int idx = fila[head];
        Processo *p = prontos[idx];

        // Se é a primeira vez que este processo executa, marca o início
        if (!ja_executou[idx]) {
            p->tempo_inicio = tempo_atual;
            ja_executou[idx] = 1;
        }

        // Determinar quanto executar
        int exec = (restante[idx] < quantum) ? restante[idx] : quantum;
        p->estado = RUNNING;
        printf("Executando Processo %d (%s) por %d unidades de tempo\n",
               p->pid, p->nome, exec);
        tempo_atual += exec;
        restante[idx] -= exec;

        if (restante[idx] == 0) {
            // Processo terminou
            p->tempo_fim = tempo_atual;
            printf("Processo %d finalizado no instante %d\n", p->pid, tempo_atual);
            finalizarProcesso(p);
            // Remover da fila: deslocar os elementos seguintes
            for (int i = head; i < count - 1; i++) {
                fila[i] = fila[i + 1];
            }
            count--;
            // head permanece no mesmo índice, a menos que tenha sido o último
            if (head >= count) head = 0;
        } else {
            // Volta para a fila: o próximo da fila circular executa
            head = (head + 1) % count;
        }
    }

    calcularEstatisticas(prontos, qtd, tempo_atual);
    exibirResultado();
}
