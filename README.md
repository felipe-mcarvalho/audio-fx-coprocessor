# Audio FX coprocessor

Coprocessador de efeitos de áudio em SystemVerilog, integrado ao NEORV32 por
AXI4-Lite.

## Estrutura

```text
rtl/            núcleo e periférico
verification/   UVM do núcleo e teste dirigido do periférico
firmware/       validação funcional e benchmark
fpga/           wrapper AXI4-Lite e constraints
asic/           scripts de síntese, pós-síntese e DFT
labs/           sequência reproduzível dos laboratórios Cadence
docs/           entregáveis públicos selecionados
```

Os testes com Xcelium e Genus dependem do ambiente Cadence e da biblioteca
GPDK045. O firmware depende do NEORV32 e de uma toolchain RISC-V.

O código não inclui o projeto completo do Vivado, netlists geradas, bitstream,
executáveis ou evidências privadas.

## Execução

No ambiente Cadence:

```bash
bash labs/cadence/run_all.sh
```

Os laboratórios também podem ser executados separadamente. O arquivo
[`labs/cadence/README.md`](labs/cadence/README.md) relaciona cada etapa aos
relatórios usados para área, timing, potência e DFT.

Os comandos canônicos chamados pelos laboratórios são:

```bash
cd verification/uvm
./run_xcelium.sh all

cd ../directed
./run_xcelium.sh

cd ../../asic/genus
./run_elaboration.sh
./run_synthesis.sh
./run_dft.sh

cd ../xcelium
./run_post_synth.sh
./run_post_dft.sh functional
```

Os dois últimos comandos usam as netlists produzidas pelos scripts do Genus.
O fluxo pós-DFT público verifica somente o modo funcional com `SE=0`. 

Para compilar um firmware, informe a instalação do NEORV32:

```bash
cd firmware/hardware_test
make NEORV32_HOME=/caminho/para/neorv32

cd ../audio_fx_benchmark
make NEORV32_HOME=/caminho/para/neorv32
```


