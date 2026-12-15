#ifndef ARQUIVOS_H
#define ARQUIVOS_H

#define MAX_ARQUIVOS 50
#define MAX_NOME_ARQ 30

typedef struct {
    char nome[MAX_NOME_ARQ];
    int tamanho;   // em KB (apenas para exibição)
} Arquivo;

extern Arquivo arquivos[MAX_ARQUIVOS];
extern int num_arquivos;

void inicializarArquivos();
int criarArquivo(const char *nome, int tamanho);
void removerArquivo(const char *nome);
void listarArquivos();
void buscarArquivo(const char *nome);

#endif
