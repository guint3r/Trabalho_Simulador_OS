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

# tres_prontos <prioA> <prioB> <prioC>: texto que cria os processos
# A (10 unidades), B (5) e C (8) com essas prioridades, deixa os três
# READY e volta ao menu principal. Cada pausa recebe um único Enter.
tres_prontos() {
    printf '1\n'
    printf '1\nA\n%s\n10\n\n' "$1"
    printf '1\nB\n%s\n5\n\n' "$2"
    printf '1\nC\n%s\n8\n\n' "$3"
    printf '3\n1\n1\n\n3\n2\n1\n\n3\n3\n1\n\n'
    printf '0\n'
}

# 1) Round Robin, quantum 4: espera A=13, B=12, C=13 -> média 12.67
rodar "$(tres_prontos 5 5 5)
2
2
4

0
"
contem "Tempo medio de espera: 12.67"
confere "round robin com um Enter por pausa" "esperava 'Tempo medio de espera: 12.67'" $?
contem "Encerrando simulador"
confere "round robin termina normalmente" "o simulador nao chegou ao fim" $?

# 2) SJF: ordem B, C, A -> espera 0, 5, 13 -> média 6.00
rodar "$(tres_prontos 5 5 5)
2
3

0
"
contem "Tempo medio de espera: 6.00"
confere "menu executa o SJF" "esperava 'Tempo medio de espera: 6.00'" $?

# 3) Prioridade (A=9, B=1, C=5): ordem A, C, B -> espera 0, 10, 18 -> média 9.33
rodar "$(tres_prontos 9 1 5)
2
4

0
"
contem "Tempo medio de espera: 9.33"
confere "menu executa o escalonamento por prioridade" "esperava 'Tempo medio de espera: 9.33'" $?

# 4) Letra no lugar de número no menu: pede de novo e segue normalmente.
rodar 'abc
7

0
'
contem "Estatisticas do Sistema"
confere "letra no menu e ignorada" "esperava abrir as estatisticas depois da entrada invalida" $?
[ "$status" -eq 0 ]
confere "letra no menu nao derruba o programa" "codigo de saida $status" $?

# 5) Fim da entrada (Ctrl+D / arquivo vazio): o programa sai em vez de travar.
rodar ''
[ "$status" -eq 0 ]
confere "fim da entrada encerra o programa" "codigo de saida $status (124 = travou)" $?

echo
echo "$((total - falhas)) de $total verificacoes passaram"
[ "$falhas" -eq 0 ]
