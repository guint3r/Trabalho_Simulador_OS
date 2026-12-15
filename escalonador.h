#ifndef ESCALONADOR_H
#define ESCALONADOR_H

// Estatísticas da última execução do escalonador (definidas em escalonador.c)
extern double tempo_medio_espera;
extern double tempo_medio_retorno;
extern double throughput;
extern int total_processos_escalonados;
extern int tempo_total_simulacao;

void escalonarFCFS();
void escalonarSJF();
void escalonarPrioridade();
void escalonarRoundRobin(int quantum);

#endif
