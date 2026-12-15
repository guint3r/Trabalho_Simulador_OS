/*
 * Testes de unidade do simulador.
 *
 * Compila junto com os módulos (todos menos main.c) e chama as funções
 * diretamente, conferindo o estado global depois de cada operação.
 * As mensagens dos módulos vão para /dev/null; o resultado dos testes
 * sai na saída de erro.
 *
 * Uso: make test
 */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "processos.h"
#include "escalonador.h"
#include "memoria.h"
#include "dispositivos.h"
#include "arquivos.h"
#include "utils.h"

#define ARQUIVO_ENTRADA "entrada_teste.tmp"

static int total = 0;
static int falhas = 0;

#define VERIFICA(cond) do { \
    total++; \
    if (!(cond)) { \
        falhas++; \
        fprintf(stderr, "  FALHOU (linha %d): %s\n", __LINE__, #cond); \
    } \
} while (0)

#define PROXIMO(a, b) (fabs((a) - (b)) < 0.01)

/* ---------- utilidades dos testes ---------- */

static void reiniciar(void) {
    inicializarProcessos();
    inicializarMemoria();
    inicializarDispositivos();
    inicializarArquivos();
}

/* Faz a entrada padrão ler exatamente o texto informado. */
static void alimentarEntrada(const char *texto) {
    FILE *f = fopen(ARQUIVO_ENTRADA, "w");
    fputs(texto, f);
    fclose(f);
    freopen(ARQUIVO_ENTRADA, "r", stdin);
}

static int criarProntoComPrioridade(char *nome, int prioridade, int tempo) {
    int pid = criarProcesso(nome, prioridade, tempo);
    alterarEstadoProcesso(pid, READY);
    return pid;
}

static int criarPronto(char *nome, int tempo) {
    return criarProntoComPrioridade(nome, 5, tempo);
}

static int inicioDe(int pid) {
    Processo *p;
    obterProcessoPorPID(pid, &p);
    return p->tempo_inicio;
}

static int memoriaDoProcesso(int pid) {
    int soma = 0;
    for (int i = 0; i < num_blocos; i++) {
        if (blocos_memoria[i].pid == pid) soma += blocos_memoria[i].tamanho;
    }
    return soma;
}

static EstadoProcesso estadoDe(int pid) {
    Processo *p;
    obterProcessoPorPID(pid, &p);
    return p->estado;
}

/* ---------- escalonador ---------- */

/* Processos A=10, B=5, C=8, quantum 4.
 * Ordem: A(0-4) B(4-8) C(8-12) A(12-16) B(16-17) C(17-21) A(21-23)
 * Fim: A=23, B=17, C=21  -> retorno médio 61/3 = 20.33
 * Espera = fim - execução: A=13, B=12, C=13 -> 38/3 = 12.67 */
static void teste_round_robin_calcula_espera_de_cada_processo(void) {
    reiniciar();
    int a = criarPronto("A", 10);
    int b = criarPronto("B", 5);
    int c = criarPronto("C", 8);
    escalonarRoundRobin(4);

    Processo *pa, *pb, *pc;
    obterProcessoPorPID(a, &pa);
    obterProcessoPorPID(b, &pb);
    obterProcessoPorPID(c, &pc);
    VERIFICA(pa->tempo_inicio == 0);
    VERIFICA(pb->tempo_inicio == 4);
    VERIFICA(pc->tempo_inicio == 8);
    VERIFICA(pa->tempo_fim == 23);
    VERIFICA(pb->tempo_fim == 17);
    VERIFICA(pc->tempo_fim == 21);
    VERIFICA(PROXIMO(tempo_medio_espera, 12.67));
    VERIFICA(PROXIMO(tempo_medio_retorno, 20.33));
}

/* FCFS com A=10, B=5, C=8: espera 0, 10, 15 (média 8.33);
 * retorno 10, 15, 23 (média 16.00). */
static void teste_fcfs_calcula_espera_e_retorno(void) {
    reiniciar();
    criarPronto("A", 10);
    criarPronto("B", 5);
    criarPronto("C", 8);
    escalonarFCFS();
    VERIFICA(PROXIMO(tempo_medio_espera, 8.33));
    VERIFICA(PROXIMO(tempo_medio_retorno, 16.00));
    VERIFICA(tempo_total_simulacao == 23);
}

/* SJF com A=10, B=5, C=8: ordem B(0-5) C(5-13) A(13-23).
 * Espera: B=0, C=5, A=13 -> 18/3 = 6.00; retorno: 5, 13, 23 -> 41/3 = 13.67 */
static void teste_sjf_executa_o_mais_curto_primeiro(void) {
    reiniciar();
    int a = criarPronto("A", 10);
    int b = criarPronto("B", 5);
    int c = criarPronto("C", 8);
    escalonarSJF();
    VERIFICA(inicioDe(b) == 0);
    VERIFICA(inicioDe(c) == 5);
    VERIFICA(inicioDe(a) == 13);
    VERIFICA(PROXIMO(tempo_medio_espera, 6.00));
    VERIFICA(PROXIMO(tempo_medio_retorno, 13.67));
    VERIFICA(tempo_total_simulacao == 23);
}

/* Empate no tempo (A=5 e C=5): vai primeiro quem foi criado antes.
 * Ordem: B(0-3) A(3-8) C(8-13) */
static void teste_sjf_desempata_pela_ordem_de_criacao(void) {
    reiniciar();
    int a = criarPronto("A", 5);
    int b = criarPronto("B", 3);
    int c = criarPronto("C", 5);
    escalonarSJF();
    VERIFICA(inicioDe(b) == 0);
    VERIFICA(inicioDe(a) == 3);
    VERIFICA(inicioDe(c) == 8);
}

/* O processo NEW é o mais curto, mas não está READY: não pode executar. */
static void teste_sjf_ignora_processos_que_nao_estao_prontos(void) {
    reiniciar();
    int novo = criarProcesso("N", 5, 1);
    int pronto = criarPronto("P", 4);
    escalonarSJF();
    VERIFICA(estadoDe(novo) == NEW);
    VERIFICA(estadoDe(pronto) == TERMINATED);
    VERIFICA(tempo_total_simulacao == 4);
}

/* Prioridade (maior número = mais prioritário):
 * A(prio 9, 10) B(prio 1, 5) C(prio 5, 8) -> ordem A(0-10) C(10-18) B(18-23).
 * Espera: A=0, C=10, B=18 -> 28/3 = 9.33; retorno: 10, 18, 23 -> 51/3 = 17.00 */
static void teste_prioridade_executa_a_maior_prioridade_primeiro(void) {
    reiniciar();
    int a = criarProntoComPrioridade("A", 9, 10);
    int b = criarProntoComPrioridade("B", 1, 5);
    int c = criarProntoComPrioridade("C", 5, 8);
    escalonarPrioridade();
    VERIFICA(inicioDe(a) == 0);
    VERIFICA(inicioDe(c) == 10);
    VERIFICA(inicioDe(b) == 18);
    VERIFICA(PROXIMO(tempo_medio_espera, 9.33));
    VERIFICA(PROXIMO(tempo_medio_retorno, 17.00));
}

/* Empate na prioridade (P1 e P3 = 5): vai primeiro quem foi criado antes.
 * Ordem: P2(0-3) P1(3-7) P3(7-9) */
static void teste_prioridade_desempata_pela_ordem_de_criacao(void) {
    reiniciar();
    int p1 = criarProntoComPrioridade("P1", 5, 4);
    int p2 = criarProntoComPrioridade("P2", 7, 3);
    int p3 = criarProntoComPrioridade("P3", 5, 2);
    escalonarPrioridade();
    VERIFICA(inicioDe(p2) == 0);
    VERIFICA(inicioDe(p1) == 3);
    VERIFICA(inicioDe(p3) == 7);
}

static void teste_escalonador_libera_recursos_dos_processos_finalizados(void) {
    reiniciar();
    int p = criarPronto("P", 3);
    alocarMemoria(p, 200);
    solicitarDispositivo(p, 1);
    escalonarFCFS();
    VERIFICA(estadoDe(p) == TERMINATED);
    VERIFICA(memoriaDoProcesso(p) == 0);
    VERIFICA(dispositivos[1].ocupado == 0);
}

/* ---------- encerramento de processos ---------- */

static void teste_encerrar_processo_libera_memoria(void) {
    reiniciar();
    int p = criarProcesso("P", 5, 10);
    alocarMemoria(p, 100);
    encerrarProcesso(p);
    VERIFICA(memoriaDoProcesso(p) == 0);
    VERIFICA(num_blocos == 1);
    VERIFICA(blocos_memoria[0].tamanho == MEMORIA_TOTAL);
}

static void teste_encerrar_processo_passa_dispositivo_ao_proximo_da_fila(void) {
    reiniciar();
    int p1 = criarProcesso("P1", 5, 10);
    int p2 = criarProcesso("P2", 5, 10);
    solicitarDispositivo(p1, 0);
    solicitarDispositivo(p2, 0);
    encerrarProcesso(p1);
    VERIFICA(dispositivos[0].ocupado == 1);
    VERIFICA(dispositivos[0].pid_utilizador == p2);
    VERIFICA(dispositivos[0].num_espera == 0);
}

static void teste_encerrar_processo_remove_ele_da_fila_de_espera(void) {
    reiniciar();
    int p1 = criarProcesso("P1", 5, 10);
    int p2 = criarProcesso("P2", 5, 10);
    int p3 = criarProcesso("P3", 5, 10);
    solicitarDispositivo(p1, 0);
    solicitarDispositivo(p2, 0);
    solicitarDispositivo(p3, 0);
    encerrarProcesso(p2);
    VERIFICA(dispositivos[0].pid_utilizador == p1);
    VERIFICA(dispositivos[0].num_espera == 1);
    VERIFICA(dispositivos[0].fila_espera[0] == p3);
}

static void teste_alterar_estado_para_terminated_libera_memoria(void) {
    reiniciar();
    int p = criarProcesso("P", 5, 10);
    alocarMemoria(p, 100);
    alterarEstadoProcesso(p, TERMINATED);
    VERIFICA(memoriaDoProcesso(p) == 0);
}

/* ---------- memória ---------- */

static void teste_alocar_memoria_recusa_processo_inexistente(void) {
    reiniciar();
    alocarMemoria(99, 100);
    VERIFICA(memoriaDoProcesso(99) == 0);
}

static void teste_alocar_memoria_recusa_processo_encerrado(void) {
    reiniciar();
    int p = criarProcesso("P", 5, 10);
    encerrarProcesso(p);
    alocarMemoria(p, 100);
    VERIFICA(memoriaDoProcesso(p) == 0);
}

/* ---------- dispositivos ---------- */

static void teste_solicitar_dispositivo_recusa_processo_inexistente(void) {
    reiniciar();
    solicitarDispositivo(99, 0);
    VERIFICA(dispositivos[0].ocupado == 0);
}

static void teste_solicitar_dispositivo_recusa_processo_encerrado(void) {
    reiniciar();
    int p = criarProcesso("P", 5, 10);
    encerrarProcesso(p);
    solicitarDispositivo(p, 0);
    VERIFICA(dispositivos[0].ocupado == 0);
}

static void teste_processo_nao_entra_duas_vezes_na_fila(void) {
    reiniciar();
    int p1 = criarProcesso("P1", 5, 10);
    int p2 = criarProcesso("P2", 5, 10);
    solicitarDispositivo(p1, 0);
    solicitarDispositivo(p2, 0);
    solicitarDispositivo(p2, 0);
    VERIFICA(dispositivos[0].num_espera == 1);
}

static void teste_dono_do_dispositivo_nao_entra_na_propria_fila(void) {
    reiniciar();
    int p1 = criarProcesso("P1", 5, 10);
    solicitarDispositivo(p1, 0);
    solicitarDispositivo(p1, 0);
    VERIFICA(dispositivos[0].pid_utilizador == p1);
    VERIFICA(dispositivos[0].num_espera == 0);
}

/* ---------- arquivos ---------- */

static void teste_criar_arquivo_recusa_tamanho_negativo(void) {
    reiniciar();
    criarArquivo("a.txt", -5);
    VERIFICA(num_arquivos == 0);
}

static void teste_criar_arquivo_recusa_nome_vazio(void) {
    reiniciar();
    criarArquivo("", 10);
    criarArquivo("   ", 10);
    VERIFICA(num_arquivos == 0);
}

static void teste_criar_arquivo_aceita_arquivo_vazio(void) {
    reiniciar();
    criarArquivo("vazio.txt", 0);
    VERIFICA(num_arquivos == 1);
}

/* ---------- processos ---------- */

static void teste_criar_processo_recusa_nome_vazio(void) {
    reiniciar();
    VERIFICA(criarProcesso("", 5, 10) == -1);
    VERIFICA(criarProcesso("  ", 5, 10) == -1);
    VERIFICA(num_processos == 0);
}

static void teste_processo_encerrado_nao_volta_a_ficar_pronto(void) {
    reiniciar();
    int p = criarProcesso("P", 5, 10);
    encerrarProcesso(p);
    alterarEstadoProcesso(p, READY);
    VERIFICA(estadoDe(p) == TERMINATED);
}

static void teste_processo_novo_nao_vai_direto_para_execucao(void) {
    reiniciar();
    int p = criarProcesso("P", 5, 10);
    alterarEstadoProcesso(p, RUNNING);
    VERIFICA(estadoDe(p) == NEW);
}

static void teste_ciclo_de_vida_completo_e_aceito(void) {
    reiniciar();
    int p = criarProcesso("P", 5, 10);
    VERIFICA(alterarEstadoProcesso(p, READY) == 1);
    VERIFICA(alterarEstadoProcesso(p, RUNNING) == 1);
    VERIFICA(alterarEstadoProcesso(p, WAITING) == 1);
    VERIFICA(alterarEstadoProcesso(p, READY) == 1);
    VERIFICA(alterarEstadoProcesso(p, RUNNING) == 1);
    VERIFICA(alterarEstadoProcesso(p, READY) == 1);
    VERIFICA(alterarEstadoProcesso(p, TERMINATED) == 1);
    VERIFICA(estadoDe(p) == TERMINATED);
}

static void teste_apenas_um_processo_em_execucao(void) {
    reiniciar();
    int p1 = criarPronto("P1", 10);
    int p2 = criarPronto("P2", 10);
    alterarEstadoProcesso(p1, RUNNING);
    alterarEstadoProcesso(p2, RUNNING);
    VERIFICA(estadoDe(p1) == RUNNING);
    VERIFICA(estadoDe(p2) == READY);
}

/* ---------- leitura do teclado ---------- */

static void teste_converter_inteiro(void) {
    int v = 0;
    VERIFICA(converterInteiro("42", &v) == 1 && v == 42);
    VERIFICA(converterInteiro(" -7 \n", &v) == 1 && v == -7);
    VERIFICA(converterInteiro("abc", &v) == 0);
    VERIFICA(converterInteiro("", &v) == 0);
    VERIFICA(converterInteiro("\n", &v) == 0);
    VERIFICA(converterInteiro("12abc", &v) == 0);
    VERIFICA(converterInteiro("99999999999", &v) == 0);
}

static void teste_ler_inteiro_repete_ate_receber_numero(void) {
    alimentarEntrada("abc\n\n7\n");
    VERIFICA(lerInteiro() == 7);
}

static void teste_ler_inteiro_retorna_zero_no_fim_da_entrada(void) {
    alimentarEntrada("");
    VERIFICA(lerInteiro() == 0);
}

static void teste_ler_texto_descarta_o_que_nao_cabe(void) {
    char nome[10];
    alimentarEntrada("nome_muito_comprido\n5\n");
    lerTexto(nome, sizeof(nome));
    VERIFICA(strcmp(nome, "nome_muit") == 0);
    VERIFICA(lerInteiro() == 5);
}

static void teste_pausar_espera_um_unico_enter(void) {
    alimentarEntrada("\nX\n");
    pausar();
    VERIFICA(getchar() == 'X');
}

/* ---------- execução ---------- */

typedef struct {
    const char *nome;
    void (*funcao)(void);
} Teste;

#define TESTE(f) { #f, f }

int main(void) {
    Teste testes[] = {
        TESTE(teste_round_robin_calcula_espera_de_cada_processo),
        TESTE(teste_fcfs_calcula_espera_e_retorno),
        TESTE(teste_sjf_executa_o_mais_curto_primeiro),
        TESTE(teste_sjf_desempata_pela_ordem_de_criacao),
        TESTE(teste_sjf_ignora_processos_que_nao_estao_prontos),
        TESTE(teste_prioridade_executa_a_maior_prioridade_primeiro),
        TESTE(teste_prioridade_desempata_pela_ordem_de_criacao),
        TESTE(teste_escalonador_libera_recursos_dos_processos_finalizados),
        TESTE(teste_encerrar_processo_libera_memoria),
        TESTE(teste_encerrar_processo_passa_dispositivo_ao_proximo_da_fila),
        TESTE(teste_encerrar_processo_remove_ele_da_fila_de_espera),
        TESTE(teste_alterar_estado_para_terminated_libera_memoria),
        TESTE(teste_alocar_memoria_recusa_processo_inexistente),
        TESTE(teste_alocar_memoria_recusa_processo_encerrado),
        TESTE(teste_solicitar_dispositivo_recusa_processo_inexistente),
        TESTE(teste_solicitar_dispositivo_recusa_processo_encerrado),
        TESTE(teste_processo_nao_entra_duas_vezes_na_fila),
        TESTE(teste_dono_do_dispositivo_nao_entra_na_propria_fila),
        TESTE(teste_criar_arquivo_recusa_tamanho_negativo),
        TESTE(teste_criar_arquivo_recusa_nome_vazio),
        TESTE(teste_criar_arquivo_aceita_arquivo_vazio),
        TESTE(teste_criar_processo_recusa_nome_vazio),
        TESTE(teste_processo_encerrado_nao_volta_a_ficar_pronto),
        TESTE(teste_processo_novo_nao_vai_direto_para_execucao),
        TESTE(teste_ciclo_de_vida_completo_e_aceito),
        TESTE(teste_apenas_um_processo_em_execucao),
        TESTE(teste_converter_inteiro),
        TESTE(teste_ler_inteiro_repete_ate_receber_numero),
        TESTE(teste_ler_inteiro_retorna_zero_no_fim_da_entrada),
        TESTE(teste_ler_texto_descarta_o_que_nao_cabe),
        TESTE(teste_pausar_espera_um_unico_enter),
    };
    int n = (int)(sizeof(testes) / sizeof(testes[0]));

    /* As mensagens do simulador não interessam aqui. */
#ifdef _WIN32
    freopen("NUL", "w", stdout);
#else
    freopen("/dev/null", "w", stdout);
#endif
    /* Entrada vazia por padrão: nada fica esperando o teclado. */
    alimentarEntrada("");

    int testes_com_falha = 0;
    for (int i = 0; i < n; i++) {
        int falhas_antes = falhas;
        testes[i].funcao();
        if (falhas > falhas_antes) {
            testes_com_falha++;
            fprintf(stderr, "[FALHOU] %s\n", testes[i].nome);
        } else {
            fprintf(stderr, "[ OK  ] %s\n", testes[i].nome);
        }
    }
    remove(ARQUIVO_ENTRADA);

    fprintf(stderr, "\n%d de %d testes passaram (%d verificacoes, %d falhas)\n",
            n - testes_com_falha, n, total, falhas);
    return testes_com_falha == 0 ? 0 : 1;
}
