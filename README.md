# Audio FX coprocessor

Coprocessador de efeitos de áudio em SystemVerilog, integrado ao NEORV32 por
AXI4-Lite.

## Estrutura

```text
rtl/            núcleo e periférico
verification/   UVM e testes dirigidos
firmware/       teste funcional e benchmark
fpga/           wrapper AXI4-Lite e constraints
asic/           scripts do Genus e Xcelium
labs/           laboratórios Cadence
docs/           apresentação e relatório
```

## Requisitos

- Cadence Genus e Xcelium;
- biblioteca GPDK045;
- NEORV32 e toolchain RISC-V para os firmwares.

## Verificação RTL

```bash
bash verification/uvm/run_xcelium.sh all
bash verification/directed/run_xcelium.sh
```

## Laboratórios Cadence

```bash
bash labs/cadence/run_all.sh
```

Os comandos individuais e os relatórios gerados estão em
[`labs/cadence/README.md`](labs/cadence/README.md).

## Firmware

```bash
cd firmware/hardware_test
make NEORV32_HOME=/caminho/para/neorv32

cd ../audio_fx_benchmark
make NEORV32_HOME=/caminho/para/neorv32
```

## Documentos

- [Apresentação](docs/Audio_FX_Final_02_12_2026.pptx)
- [Relatório](docs/Relatório_Final.pdf)


