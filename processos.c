#include <stdio.h>
#include <string.h>
#include "processos.h"
#include "memoria.h"
#include "dispositivos.h"
#include "utils.h"

// Definição das variáveis globais
Processo processos[MAX_PROCESSOS];
int num_processos = 0;
int proximo_pid = 1;

/**
 * Inicializa a lista de processos (zera contadores).
 */
void inicializarProcessos() {
    num_processos = 0;
    proximo_pid = 1;
}

/**
 * Cria um novo processo com estado NEW.
 * Retorna o PID se bem-sucedido, ou -1 em caso de erro.
 */
int criarProcesso(const char *nome, int prioridade, int tempo_exec) {
    if (num_processos >= MAX_PROCESSOS) {
        printf("Erro: limite maximo de processos atingido.\n");
        return -1;
    }
    if (textoEmBranco(nome)) {
        printf("Erro: o nome do processo nao pode ficar vazio.\n");
        return -1;
    }
    if (prioridade < 0 || prioridade > 10) {
        printf("Erro: prioridade deve estar entre 0 e 10.\n");
        return -1;
    }
    if (tempo_exec <= 0) {
        printf("Erro: tempo de execucao deve ser positivo.\n");
        return -1;
    }

    Processo *p = &processos[num_processos];
    p->pid = proximo_pid++;
    snprintf(p->nome, sizeof(p->nome), "%s", nome);
    p->prioridade = prioridade;
    p->tempo_execucao = tempo_exec;
    p->estado = NEW;
    p->tempo_chegada = 0;
    p->tempo_inicio = 0;
    p->tempo_fim = 0;
    num_processos++;

    printf("Processo criado com PID %d\n", p->pid);
    return p->pid;
}

/**
 * Marca o processo como TERMINATED e devolve ao sistema tudo o que ele
 * estava usando: a memória alocada e os dispositivos (inclusive o lugar
 * dele nas filas de espera).
 */
void finalizarProcesso(Processo *p) {
    p->estado = TERMINATED;
    liberarMemoria(p->pid);
    liberarDispositivosDoProcesso(p->pid);
}

/**
 * Encerra um processo (muda estado para TERMINATED e libera seus recursos).
 * Retorna 1 se bem-sucedido, 0 se não encontrado ou já encerrado.
 */
int encerrarProcesso(int pid) {
    Processo *p;
    if (!obterProcessoPorPID(pid, &p)) {
        printf("Processo com PID %d nao encontrado.\n", pid);
        return 0;
    }
    if (p->estado == TERMINATED) {
        printf("Processo ja esta terminado.\n");
        return 0;
    }
    finalizarProcesso(p);
    printf("Processo %d encerrado.\n", pid);
    return 1;
}

/**
 * Diz se o processo pode passar do estado "atual" para o "novo",
 * seguindo o diagrama de 5 estados:
 *   NEW -> READY -> RUNNING -> (READY | WAITING), WAITING -> READY,
 *   e qualquer estado ativo -> TERMINATED.
 * Um processo TERMINATED não muda mais de estado.
 */
static int transicaoPermitida(EstadoProcesso atual, EstadoProcesso novo) {
    if (novo == TERMINATED) {
        return atual != TERMINATED;
    }
    switch (atual) {
        case NEW:     return novo == READY;
        case READY:   return novo == RUNNING;
        case RUNNING: return novo == READY || novo == WAITING;
        case WAITING: return novo == READY;
        default:      return 0;
    }
}

/**
 * Altera o estado de um processo, respeitando as transições válidas e
 * permitindo apenas um processo em RUNNING por vez (uma única CPU).
 * Retorna 1 se bem-sucedido, 0 caso contrário.
 */
int alterarEstadoProcesso(int pid, EstadoProcesso novo_estado) {
    Processo *p;
    if (!obterProcessoPorPID(pid, &p)) {
        printf("Processo com PID %d nao encontrado.\n", pid);
        return 0;
    }
    if (!transicaoPermitida(p->estado, novo_estado)) {
        printf("Transicao invalida: %s -> %s.\n",
               nomeEstado(p->estado), nomeEstado(novo_estado));
        return 0;
    }
    if (novo_estado == RUNNING) {
        for (int i = 0; i < num_processos; i++) {
            if (processos[i].estado == RUNNING) {
                printf("A CPU ja esta ocupada pelo processo %d.\n", processos[i].pid);
                return 0;
            }
        }
    }

    EstadoProcesso anterior = p->estado;
    if (novo_estado == TERMINATED) {
        finalizarProcesso(p);
    } else {
        p->estado = novo_estado;
    }
    printf("Estado do processo %d alterado: %s -> %s.\n",
           pid, nomeEstado(anterior), nomeEstado(novo_estado));
    return 1;
}

/**
 * Retorna o nome do estado para exibição.
 */
const char *nomeEstado(EstadoProcesso estado) {
    switch (estado) {
        case NEW:        return "NEW";
        case READY:      return "READY";
        case RUNNING:    return "RUNNING";
        case WAITING:    return "WAITING";
        case TERMINATED: return "TERMINATED";
        default:         return "UNKNOWN";
    }
}

/**
 * Exibe a tabela de processos com todos os campos.
 */
void exibirProcessos() {
    if (num_processos == 0) {
        printf("Nenhum processo cadastrado.\n");
        return;
    }
    printf("\n--- Tabela de Processos ---\n");
    printf("PID  Nome            Prioridade  Tempo  Estado\n");
    printf("---- --------------- ----------- ------ ----------\n");
    for (int i = 0; i < num_processos; i++) {
        Processo *p = &processos[i];
        printf("%-4d %-15s %-11d %-6d %s\n",
               p->pid, p->nome, p->prioridade, p->tempo_execucao, nomeEstado(p->estado));
    }
    printf("\n");
}

/**
 * Retorna o ponteiro para o processo com o PID informado.
 * Retorna 1 se encontrado, 0 caso contrário.
 */
int obterProcessoPorPID(int pid, Processo **p) {
    for (int i = 0; i < num_processos; i++) {
        if (processos[i].pid == pid) {
            *p = &processos[i];
            return 1;
        }
    }
    return 0;
}
