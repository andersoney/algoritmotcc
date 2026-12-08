# Especificação para Geração de Script Python de Comparação de Simulações

Use este documento como referência completa para gerar um script Python de análise estatística e comparação gráfica entre simulações de algoritmos de robótica de enxame (`PCCEE`, `PCCEEV2`, `swarm-ad-hoc-follower`, etc.) nos modos **Holonômico** (`drive "omni"`) e **Não-Holonômico / Diferencial**.

---

## 1. Estrutura de Diretórios dos Logs

Cada algoritmo/configuração gera uma pasta própria com subpastas por quantidade de robôs (`nRobots<N>`):

```text
<pasta_algoritmo>/
├── nRobots20/
│   ├── logs_0
│   ├── logs_1
│   └── ...
├── nRobots40/
│   └── ...
└── ...
```

- **Arquivos de dados válidos:** `logs_<exp>` (ou `log_<exp>`), sem extensão.
- **Ignorar:** arquivos `.log` (saídas de terminal em `saidas/cout/`), arquivos `.world` e diretórios vazios.
- **Extração de `N` (número de robôs):** a partir do nome da subpasta pai (`nRobots<N>`, `robots_<N>`, `n_<N>`).
- **Classificação automática da série pelo nome da pasta:**
  - **Cinemática:** **Holonômico** se o nome contiver `holo` ou `omni` (case-insensitive); caso contrário, **Não-Holonômico (Diferencial)**.
  - **Algoritmo base:** remover prefixos (`saida_`, `saidas_`) e sufixos (`_holo`, `-holo`, `_omni`, `_diff`) para parear automaticamente a versão Holonômica e Não-Holonômica do mesmo algoritmo (ex.: `saida_pccee` ↔ `saida_pccee_holo`).

---

## 2. Formato dos Arquivos `logs_<exp>` (`FinalLog`)

Cada arquivo contém exatamente **19 linhas** (índices `0` a `18`), geradas por `FinalLog::saveLog()`:

| Índice | Linha | Atributo | Tipo | Unidade / Conversão | Significado |
|---:|---:|---|---|---|---|
| `0` | 1 | `numTotalIterations` | `uint` | iterações | `numTotalIterationsReachGoal + numTotalIterationsExitGoal` (soma de todos os robôs) |
| `1` | 2 | `numMaxIterationsTotal` | `uint` | iterações | `numMaxIterationsReachGoal + numMaxIterationsExitGoal` |
| `2` | 3 | `numMsgs` | `uint` | mensagens | Total de mensagens trocadas (`0` em algoritmos sem comunicação) |
| `3` | 4 | `numTotalIterationsReachGoal` | `uint` | iterações | Soma das iterações de todos os robôs até atingir o alvo |
| `4` | 5 | `numTotalIterationsExitGoal` | `uint` | iterações | Soma das iterações de todos os robôs para sair da região do alvo |
| `5` | 6 | `numMaxIterationsReachGoal` | `uint` | iterações | Máximo de iterações entre os robôs para atingir o alvo |
| `6` | 7 | `numMaxIterationsExitGoal` | `uint` | iterações | Máximo de iterações entre os robôs para sair da região do alvo |
| `7` | 8 | `numTotalStalls` | `uint` | ocorrências | Total de travamentos / colisões registradas |
| `8` | 9 | `minReachingTargetTime` | `uint64` | $\mu\text{s} \to \text{s}$ (`÷ 1e6`) | Menor tempo de simulação entre os robôs para atingir o alvo |
| `9` | 10 | `maxReachingTargetTime` | `uint64` | $\mu\text{s} \to \text{s}$ (`÷ 1e6`) | Maior tempo de simulação entre os robôs para atingir o alvo |
| `10` | 11 | `simTime` | `uint64` | $\mu\text{s} \to \text{s}$ (`÷ 1e6`) | Tempo total de simulação do Stage até o último robô finalizar |
| `11` | 12 | `minDistance` | `double` | metros (m) | Menor distância entre robôs detectada pelos sensores laser |
| `12` | 13 | `maxVelocity` | `double` | m/s | Maior velocidade linear atingida por qualquer robô |
| `13` | 14 | `meanDistance` | `double` | metros (m) | Média das menores distâncias por iteração (fase de entrada) |
| `14` | 15 | `stdDistance` | `double` | metros (m) | Desvio padrão das distâncias (`sqrt(varDistance)`) |
| `15` | 16 | `nDistance` | `ulong` | amostras | Total de amostras usadas em `meanDistance` e `stdDistance` |
| `16` | 17 | `meanVelocity` | `double` | m/s | Média das velocidades lineares (fase de entrada) |
| `17` | 18 | `stdVelocity` | `double` | m/s | Desvio padrão das velocidades (`sqrt(varVelocity)`) |
| `18` | 19 | `nVelocity` | `ulong` | amostras | Total de amostras usadas em `meanVelocity` e `stdVelocity` |

> [!IMPORTANT]
> Os tempos das linhas `8`, `9` e `10` são gravados em **microssegundos ($\mu\text{s}$)** (`SimTimeNow()` do Stage). Sempre divida por `1e6` para exibir em **segundos**.

---

## 3. Agregação Estatística

Para cada `(série, N)` com $E$ experimentos válidos:

1. **Métricas escalares** (`simTime`, `minReachingTargetTime`, `maxReachingTargetTime`, `numTotalStalls`, `numMaxIterationsTotal`, `numTotalIterations`, `ReachGoal`/`ExitGoal`, `numMsgs`, `minDistance`, `maxVelocity`):
   - Calcular **média** ($\mu$) e **desvio padrão** ($\sigma$) entre os $E$ experimentos.
2. **Métricas intra-experimento** (`meanDistance`/`stdDistance`/`nDistance` e `meanVelocity`/`stdVelocity`/`nVelocity`):
   - Calcular a média e o desvio padrão entre os $E$ experimentos para as barras de erro; e, opcionalmente, a estatística combinada (*pooled*) ponderada por $n_i$:
     $$\mu_{\text{total}} = \frac{\sum n_i \mu_i}{\sum n_i}, \qquad \sigma_{\text{total}} = \sqrt{\frac{\sum n_i \left(\sigma_i^2 + (\mu_i - \mu_{\text{total}})^2\right)}{\sum n_i}}$$
3. **Validação:** descartar arquivos com menos de 19 linhas ou valores `NaN`/`Inf`, registrando um aviso no console.

---

## 4. Comparações e Gráficos a Gerar

Organizar a saída em 4 grupos de comparação:
1. **Interna por algoritmo** (`comparacao_interna/<algoritmo>/`): Holonômico vs Não-Holonômico do mesmo algoritmo.
2. **Holonômicos** (`comparativo_holonomicos/`): todos os algoritmos Holonômicos juntos.
3. **Não-Holonômicos** (`comparativo_nao_holonomicos/`): todos os algoritmos Não-Holonômicos juntos.
4. **Global** (`comparativo_global/`): todas as séries juntas.

Em cada grupo, gerar gráficos (eixo X = `Número de Robôs`, barras de erro $\pm \sigma$) em **PNG (300 DPI)** e **PDF**:
- **Eficiência temporal:** `simTime` (s) e faixa/curvas de chegada ao alvo (`minReachingTargetTime` e `maxReachingTargetTime`, em s).
- **Iterações:** `numMaxIterationsTotal` e decomposição `ReachGoal` vs `ExitGoal`.
- **Segurança:** `numTotalStalls`, `minDistance` (m) e `meanDistance` (m).
- **Cinemática:** `maxVelocity` (m/s) e `meanVelocity` (m/s).
- **Comunicação:** `numMsgs` (gerar apenas se alguma série tiver `numMsgs > 0`).
- **Painéis consolidados:**
  - `painel_principal` (2×2: `simTime`, `numTotalStalls`, `numMaxIterationsTotal`, `maxReachingTargetTime`).
  - `painel_cinematico` (2×2: `minDistance`, `meanDistance`, `maxVelocity`, `meanVelocity`).
- **Tabela resumo:** `resumo_estatisticas.csv` na raiz da pasta de saída com `algoritmo, cinematica, num_robots, n_exp` e `media`/`std` de todas as métricas.

---

## 5. Requisitos Técnicos do Script

- **Ambiente:** Python 3 com `matplotlib` e `numpy`, configurando `matplotlib.use('Agg')` antes de importar `pyplot` (execução headless em servidor).
- **CLI esperada:**
  - `--raiz` / `-r`: diretório raiz para descoberta automática de pastas de logs;
  - `--pastas` / `-p`: lista explícita de pastas a comparar;
  - `--saida` / `-o`: pasta de destino dos gráficos e do CSV resumo;
  - `--sem-barras-erro`: flag opcional para ocultar barras de erro.
- **Estilo visual:** cor, marcador e estilo de linha distintos por série, grade discreta, legendas fora ou sem sobrepor curvas, e tolerância a séries com conjuntos diferentes de `N` (ex.: uma pasta ter apenas `nRobots20` enquanto outra vai até `nRobots500`).
