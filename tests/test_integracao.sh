#!/bin/sh
# Testes de integração: roda o ./simulador com entradas simuladas do
# teclado e confere a saída. Uso: make test

cd "$(dirname "$0")/.." || exit 1

falhas=0
total=0

# rodar <entrada>: executa o simulador e guarda saída e código de retorno
rodar() {
    saida=$(printf '%s' "$1" | timeout 5 ./simulador 2>&1)
    status=$?
}

# confere <nome> <condição em texto> <resultado 0/1>
confere() {
    total=$((total + 1))
    if [ "$3" -eq 0 ]; then
        echo "[ OK  ] $1"
    else
        echo "[FALHOU] $1: $2"
        falhas=$((falhas + 1))
    fi
}

contem() {
    printf '%s' "$saida" | grep -qF -- "$1"
}

# 1) Round Robin com quantum 4 e processos de 10, 5 e 8 unidades.
#    Cada pausa recebe um único Enter.
#    Espera esperada: A=13, B=12, C=13 -> média 12.67
entrada='1
1
A
5
10

1
B
5
5

1
C
5
8

3
1
1

3
2
1

3
3
1

0
2
2
4

0
'
rodar "$entrada"
contem "Tempo medio de espera: 12.67"
confere "round robin com um Enter por pausa" "esperava 'Tempo medio de espera: 12.67'" $?
contem "Encerrando simulador"
confere "round robin termina normalmente" "o simulador nao chegou ao fim" $?

# 2) Letra no lugar de número no menu: pede de novo e segue normalmente.
rodar 'abc
7

0
'
contem "Estatisticas do Sistema"
confere "letra no menu e ignorada" "esperava abrir as estatisticas depois da entrada invalida" $?
[ "$status" -eq 0 ]
confere "letra no menu nao derruba o programa" "codigo de saida $status" $?

# 3) Fim da entrada (Ctrl+D / arquivo vazio): o programa sai em vez de travar.
rodar ''
[ "$status" -eq 0 ]
confere "fim da entrada encerra o programa" "codigo de saida $status (124 = travou)" $?

echo
echo "$((total - falhas)) de $total verificacoes passaram"
[ "$falhas" -eq 0 ]
