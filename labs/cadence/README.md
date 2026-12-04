# Laboratórios Cadence

Fluxo do `audio_fx_peripheral` no Genus e no Xcelium.

## Ambiente

- Genus e Xcelium disponíveis no terminal;
- GPDK045 em `/pdk/gpdk045` ou na variável `TECH_DIR`;
- `load_ci` carregado no laboratório remoto.

## Execução

| Laboratorio | Execucao | Saidas principais |
|---|---|---|
| 01 - Elaboracao | `bash labs/cadence/lab_01_elaboration/run.sh` | `check_design` e `check_library` |
| 02 - Sintese | `bash labs/cadence/lab_02_synthesis/run.sh` | area, timing, QoR, gates e potencia |
| 03 - Pos-sintese | `bash labs/cadence/lab_03_post_synthesis/run.sh` | simulacao funcional da netlist mapeada |
| 04 - DFT | `bash labs/cadence/lab_04_dft/run.sh` | regras DFT, cadeia de scan, area e timing |
| 05 - Pos-DFT | `bash labs/cadence/lab_05_post_dft/run.sh` | simulacao funcional da netlist DFT com `SE=0` |

Sequência completa:

```bash
bash labs/cadence/run_all.sh
```

Os Labs 03 e 05 são zero-delay. O Lab 05 usa `SE=0` e não executa shift.

## Relatorios de sintese

Diretório: `asic/genus/backend/synthesis/reports/`

- `audio_fx_peripheral_area.rpt`: area hierarquica e total;
- `audio_fx_peripheral_timing.rpt`: caminhos e slack;
- `audio_fx_peripheral_qor.rpt`: resumo de timing, instancias e area;
- `audio_fx_peripheral_gates.rpt`: celulas mapeadas;
- `audio_fx_peripheral_power.rpt`: estimativa sem arquivo de atividade;
- `audio_fx_peripheral_design_rules.rpt`: regras de projeto;
- `audio_fx_peripheral_timing_lint.rpt`: verificacao das constraints.

## Relatorios de DFT

Diretório: `asic/genus/backend/synthesis/reports_dft/`

- `audio_fx_peripheral_scan_chains.rpt`: quantidade e comprimento das cadeias;
- `audio_fx_peripheral_check_dft_rules_before.rpt`: regras antes da conversao;
- `audio_fx_peripheral_check_dft_rules_after.rpt`: regras depois da conversao;
- `audio_fx_peripheral_area_dft.rpt`: area depois da insercao de scan;
- `audio_fx_peripheral_timing_dft.rpt`: timing depois da insercao de scan;
- `audio_fx_peripheral_qor_dft.rpt`: resumo da netlist com DFT;
- `audio_fx_peripheral_gates_dft.rpt`: celulas da netlist com DFT.

Os Labs 02 e 04 usam o mesmo RTL, biblioteca e período de 20 ns.
