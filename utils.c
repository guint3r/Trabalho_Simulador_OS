#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include "utils.h"

/**
 * Limpa o buffer do teclado (descarta caracteres pendentes até o fim da linha).
 */
void limparBuffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) { }
}

/**
 * Pausa a execução até que o usuário pressione Enter (uma única vez).
 */
void pausar() {
    printf("\nPressione Enter para continuar...");
    limparBuffer();
}

/**
 * Converte um texto em número inteiro.
 * Aceita espaços antes e depois do número; recusa texto vazio, letras
 * misturadas ao número e valores fora da faixa de um int.
 * Retorna 1 se a conversão deu certo (resultado em *valor), 0 caso contrário.
 */
int converterInteiro(const char *texto, int *valor) {
    char *fim;
    long numero;

    errno = 0;
    numero = strtol(texto, &fim, 10);
    if (fim == texto) {
        return 0;               // nenhum dígito
    }
    while (isspace((unsigned char)*fim)) {
        fim++;
    }
    if (*fim != '\0') {
        return 0;               // sobrou texto depois do número
    }
    if (errno == ERANGE || numero < INT_MIN || numero > INT_MAX) {
        return 0;               // número grande demais
    }
    *valor = (int)numero;
    return 1;
}

/**
 * Lê uma linha do teclado e devolve o número inteiro digitado.
 * Se o usuário digitar algo que não é número, pede de novo.
 * No fim da entrada (Ctrl+D / Ctrl+Z) retorna 0, que nos menus significa
 * "voltar"/"sair", para o programa não ficar preso num loop.
 */
int lerInteiro(void) {
    char linha[64];
    int valor;

    while (1) {
        if (fgets(linha, sizeof(linha), stdin) == NULL) {
            printf("\n");
            return 0;
        }
        size_t tamanho = strlen(linha);
        int linha_completa = (tamanho > 0 && linha[tamanho - 1] == '\n') || feof(stdin);
        if (!linha_completa) {
            limparBuffer();     // linha comprida demais: descarta o resto
        } else if (converterInteiro(linha, &valor)) {
            return valor;
        }
        printf("Entrada invalida. Digite um numero inteiro: ");
    }
}

/**
 * Lê uma linha de texto do teclado para "destino" (sem o '\n').
 * Se o texto não couber, guarda o que couber e descarta o resto da linha,
 * para que a sobra não seja lida como resposta da próxima pergunta.
 */
void lerTexto(char *destino, int tamanho) {
    if (fgets(destino, tamanho, stdin) == NULL) {
        destino[0] = '\0';
        return;
    }
    char *quebra = strchr(destino, '\n');
    if (quebra != NULL) {
        *quebra = '\0';
    } else {
        limparBuffer();
    }
}

/**
 * Retorna 1 se o texto estiver vazio ou tiver apenas espaços.
 */
int textoEmBranco(const char *texto) {
    while (*texto != '\0') {
        if (!isspace((unsigned char)*texto)) {
            return 0;
        }
        texto++;
    }
    return 1;
}
