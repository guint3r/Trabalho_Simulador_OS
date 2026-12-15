#include <stdio.h>
#include <string.h>
#include "arquivos.h"
#include "utils.h"

Arquivo arquivos[MAX_ARQUIVOS];
int num_arquivos = 0;

/**
 * Inicializa a lista de arquivos.
 */
void inicializarArquivos() {
    num_arquivos = 0;
}

/**
 * Cria um novo arquivo, recusando nome vazio, nome repetido e tamanho negativo.
 * Retorna 1 se bem-sucedido, 0 caso contrário.
 */
int criarArquivo(const char *nome, int tamanho) {
    if (num_arquivos >= MAX_ARQUIVOS) {
        printf("Erro: numero maximo de arquivos atingido.\n");
        return 0;
    }
    if (textoEmBranco(nome)) {
        printf("Erro: o nome do arquivo nao pode ficar vazio.\n");
        return 0;
    }
    if (tamanho < 0) {
        printf("Erro: o tamanho do arquivo nao pode ser negativo.\n");
        return 0;
    }
    // Verifica se nome já existe
    for (int i = 0; i < num_arquivos; i++) {
        if (strcmp(arquivos[i].nome, nome) == 0) {
            printf("Arquivo %s ja existe.\n", nome);
            return 0;
        }
    }
    snprintf(arquivos[num_arquivos].nome, MAX_NOME_ARQ, "%s", nome);
    arquivos[num_arquivos].tamanho = tamanho;
    num_arquivos++;
    printf("Arquivo %s criado com tamanho %d KB.\n", nome, tamanho);
    return 1;
}

/**
 * Remove um arquivo pelo nome.
 */
void removerArquivo(const char *nome) {
    int pos = -1;
    for (int i = 0; i < num_arquivos; i++) {
        if (strcmp(arquivos[i].nome, nome) == 0) {
            pos = i;
            break;
        }
    }
    if (pos == -1) {
        printf("Arquivo %s nao encontrado.\n", nome);
        return;
    }
    // Desloca os elementos seguintes
    for (int i = pos; i < num_arquivos - 1; i++) {
        arquivos[i] = arquivos[i + 1];
    }
    num_arquivos--;
    printf("Arquivo %s removido.\n", nome);
}

/**
 * Lista todos os arquivos.
 */
void listarArquivos() {
    if (num_arquivos == 0) {
        printf("Nenhum arquivo.\n");
        return;
    }
    printf("\n--- Lista de Arquivos ---\n");
    printf("Nome                Tamanho (KB)\n");
    printf("------------------- ------------\n");
    for (int i = 0; i < num_arquivos; i++) {
        printf("%-19s %d\n", arquivos[i].nome, arquivos[i].tamanho);
    }
    printf("\n");
}

/**
 * Busca um arquivo pelo nome e exibe seu tamanho.
 */
void buscarArquivo(const char *nome) {
    for (int i = 0; i < num_arquivos; i++) {
        if (strcmp(arquivos[i].nome, nome) == 0) {
            printf("Arquivo encontrado: %s, tamanho %d KB.\n", nome, arquivos[i].tamanho);
            return;
        }
    }
    printf("Arquivo %s nao encontrado.\n", nome);
}
