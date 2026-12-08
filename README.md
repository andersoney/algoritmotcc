#Algoritmo-TCC

##Como usar

Ultilize em sequencia os seguintes comandos:

    make
    testar.sh 50 0 gui
## Analise
 nohup taskset -c 17-31 bash analise.sh

## Matar o processo
pkill -f analise
pkill -f createScenario
pkill -f stage


## Comandos de teste

### Testes unitários com interface gráfica (`testar.sh`)

Executa uma simulação individual com **20 robôs**, experimento **0**, **com interface gráfica (`gui`)**, usando o algoritmo **PCCEE** no modo **não-holonômico (diferencial)** e salvando os resultados em `saida_pccee`:
```bash
./testar.sh 20 0 gui saida_pccee PCCEE
```

Executa uma simulação individual com **20 robôs**, experimento **0**, **com interface gráfica (`gui`)**, usando o algoritmo **PCCEE** no modo **holonômico (`holo`)** e salvando os resultados em `saida_pccee_holo`:
```bash
./testar.sh 20 0 gui saida_pccee_holo holo PCCEE
```

Executa uma simulação individual com **20 robôs**, experimento **0**, **com interface gráfica (`gui`)**, usando o algoritmo **PCCEEV2** no modo **não-holonômico (diferencial)** e salvando os resultados em `saida_v2`:
```bash
./testar.sh 20 0 gui saida_v2 PCCEEV2
```

Executa uma simulação individual com **20 robôs**, experimento **0**, **com interface gráfica (`gui`)**, usando o algoritmo **PCCEEV2** no modo **holonômico (`holo`)** e salvando os resultados em `saida_v2_holo`:
```bash
./testar.sh 20 0 gui saida_v2_holo holo PCCEEV2
```

### Execuções em lote sem interface gráfica (`analise.sh`)

> Todos os comandos abaixo rodam em segundo plano (`nohup ... &`), restritos aos núcleos de CPU `3` a `15` (`taskset -c 3-15`), executando **30 experimentos** para cada quantidade de robôs (de 20 a 500, de 20 em 20) sem GUI, redirecionando a saída padrão e de erro para o arquivo `nohup_*.out` correspondente.

Executa o lote em segundo plano do algoritmo **PCCEE** no modo **não-holonômico (diferencial)**, salvando os logs em `saida_pccee` e o log de execução em `nohup_pccee.out`:
```bash
nohup taskset -c 1-7 bash analise.sh 30 saida_pccee PCCEE > nohup_pccee.out 2>&1 &
```

Executa o lote em segundo plano do algoritmo **PCCEE** no modo **holonômico (`holo`)**, salvando os logs em `saida_pccee_holo` e o log de execução em `nohup_pccee_holo.out`:
```bash
nohup taskset -c 8-14 bash analise.sh 30 saida_pccee_holo holo PCCEE > nohup_pccee_holo.out 2>&1 &
```

Executa o lote em segundo plano do algoritmo **PCCEEV2** no modo **não-holonômico (diferencial)**, salvando os logs em `saida_v2` e o log de execução em `nohup_v2.out`:
```bash
nohup taskset -c 15-21 bash analise.sh 30 saida_v2 PCCEEV2 > nohup_v2.out 2>&1 &
```

Executa o lote em segundo plano do algoritmo **PCCEEV2** no modo **holonômico (`holo`)**, salvando os logs em `saida_v2_holo` e o log de execução em `nohup_v2_holo.out`:
```bash
nohup taskset -c 22-28 bash analise.sh 30 saida_v2_holo holo PCCEEV2 > nohup_v2_holo.out 2>&1 &
```
