# Simulador de Sistema Operacional

Simulador em C, com menu no terminal, das principais funções de um sistema operacional:

| Módulo | Arquivos | O que faz |
|---|---|---|
| Processos | `processos.c/.h` | Cria, encerra e muda o estado dos processos (NEW, READY, RUNNING, WAITING, TERMINATED) |
| Escalonador | `escalonador.c/.h` | Executa os processos READY com **FCFS** ou **Round Robin** e calcula as estatísticas |
| Memória | `memoria.c/.h` | Aloca e libera memória (1024 MB) com **First Fit**, juntando os blocos livres vizinhos |
| Dispositivos | `dispositivos.c/.h` | Impressora, Scanner e Disco, cada um com fila de espera |
| Arquivos | `arquivos.c/.h` | Cria, remove, lista e busca arquivos |
| Utilidades | `utils.c/.h` | Leitura segura do teclado e pausa |
| Menu | `main.c` | Menus e submenus |

## Como compilar e executar

**Windows (Dev-C++):** abra o `simulador.dev` e use *Executar → Compilar e Executar* (F11).

**Linux / macOS:**

```sh
make            # gera ./simulador
./simulador
```

## Testes

```sh
make test
```

Roda dois conjuntos de testes:

- `tests/test_unidade.c`: chama as funções dos módulos diretamente e confere o resultado
  (escalonadores, liberação de recursos, validações e leitura do teclado).
- `tests/test_integracao.sh`: executa o `./simulador` com entradas simuladas do teclado e confere a saída.

## Como usar (exemplo rápido)

1. **Gerenciamento de Processos → Criar Processo**: crie alguns processos (eles começam em `NEW`).
2. **Alterar Estado**: mude cada um para `READY` (opção 1).
3. **Executar Escalonador**: escolha FCFS ou Round Robin (informe o quantum).
4. **Estatísticas**: veja o resumo do sistema e o resultado do último escalonamento.

Exemplo: processos de 10, 5 e 8 unidades no Round Robin com quantum 4 dão
tempo médio de espera **12.67** e tempo médio de retorno **20.33**.

## Regras do simulador

- **Transições de estado** seguem o diagrama de 5 estados:
  `NEW → READY → RUNNING → READY/WAITING`, `WAITING → READY`, e qualquer estado ativo pode ir para `TERMINATED`.
  Um processo encerrado não muda mais de estado, e só um processo pode estar em `RUNNING` por vez (uma CPU).
- **Ao encerrar um processo** (manualmente ou ao terminar no escalonador), a memória dele é liberada,
  os dispositivos que ele usava passam para o próximo da fila e ele sai das filas de espera.
- Memória e dispositivos só podem ser pedidos por processos que existem e não foram encerrados.
  Um processo não entra duas vezes na mesma fila.
- Nomes de processos e arquivos não podem ficar vazios; arquivos não podem ter tamanho negativo.
- Se o usuário digitar letras onde se espera um número, o programa pede de novo.

## Estatísticas do escalonador

Todos os processos READY chegam no instante 0.

- **Tempo de retorno** = instante de término − instante de chegada
- **Tempo de espera** = tempo de retorno − tempo de execução
  (no Round Robin o processo espera várias vezes, por isso não basta olhar quando ele começou)
- **Throughput** = processos finalizados ÷ tempo total da simulação
