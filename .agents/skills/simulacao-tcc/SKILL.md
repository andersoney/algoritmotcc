---
name: simulacao-tcc
description: Procedimentos de simulação de robótica móvel no Player/Stage (PCCEEV2) com suporte a robôs holonômicos e não-holonômicos, execução de batches e análise de métricas comparativas.
---

# Procedimentos de Simulação e Análise TCC

## 1. Execução de Simulações em Lote

### Parâmetros do `analise.sh`
O script recebe:
1. Quantidade de experimentos (`EXPERIMENTOS`, ex: `30` ou `40`).
2. Pasta de saída dos logs (`pasta_saida`, ex: `saida_v2` ou `saida_v2_holo`).
3. Modo holonômico (`holo_param`, use `holo` para ativar `drive "omni"` ou omita para diferencial).

Exemplo holonômico:
```bash
nohup taskset -c 3-15 bash analise.sh 30 saida_v2_holo holo &
```

Exemplo não-holonômico (diferencial):
```bash
nohup taskset -c 3-15 bash analise.sh 30 saida_v2 &
```

## 2. Geração de Gráficos e Métricas

O script `gerar_graficos_comparativos.py` gera gráficos a partir dos logs de simulação:

```bash
# Executar para a pasta de Logs padrão (/home/andersoney/workspace/Logs):
make graficos

# Executar para os logs gerados na pasta atual (.):
make graficos-local

# Executar manualmente com parâmetros:
./venv/bin/python gerar_graficos_comparativos.py -p pasta1 pasta2_holo -o ./meus_graficos
```

## 3. Estrutura dos Arquivos de Log (`logs_<exp>`)
Formato atual (`FinalLog.cpp`, 19 linhas, compatível com `swarm-ad-hoc-follower`):
- Linha 0: `numTotalIterations` (`ReachGoal + ExitGoal`)
- Linha 1: `numMaxIterationsTotal` (`numMaxIterationsReachGoal + numMaxIterationsExitGoal`)
- Linha 2: `numMsgs`
- Linha 3: `numTotalIterationsReachGoal`
- Linha 4: `numTotalIterationsExitGoal`
- Linha 5: `numMaxIterationsReachGoal`
- Linha 6: `numMaxIterationsExitGoal`
- Linha 7: `numTotalStalls` (Colisões / Travamentos)
- Linha 8: `minReachingTargetTime` ($\mu\text{s}$)
- Linha 9: `maxReachingTargetTime` ($\mu\text{s}$)
- Linha 10: `simTime` (Tempo total de simulação do Stage em $\mu\text{s}$)
- Linha 11: `minDistance` (m)
- Linha 12: `maxVelocity` (m/s)
- Linha 13: `meanDistance` (m)
- Linha 14: `stdDistance` (m)
- Linha 15: `nDistance` (amostras)
- Linha 16: `meanVelocity` (m/s)
- Linha 17: `stdVelocity` (m/s)
- Linha 18: `nVelocity` (amostras)

Consulte [docs/GERAR_GRAFICOS.md](file:///home/andersoney/workspace/algoritmotcc/docs/GERAR_GRAFICOS.md) para a especificação completa de geração de gráficos comparativos.

