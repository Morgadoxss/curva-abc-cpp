# Motor de Curva ABC & Ponto de Pedido — C++20

> **No ar, testável agora (GitHub Pages):** https://morgadoxss.github.io/curva-abc-cpp/ · **Portfólio:** https://morgadoxss.github.io/portfolio/ · **Autor:** Guilherme Broggio Sousa ([@Morgadoxss](https://github.com/Morgadoxss))

![Tela real do Motor de Curva ABC & Ponto de Pedido](docs/preview.jpg)

Motor de alta performance em **C++20** (`CMake` + `CTest`, compilado com `-O3 -Wall -Wextra -Wpedantic`, zero dependências externas) para classificar estoques em **Curva ABC (Pareto 80/15/5%)**, calcular desvio padrão da demanda, estoque de segurança e ponto de pedido em dezenas de milissegundos.

## Estudo de caso

- **Problema:** em estoques industriais e de e-commerce com grande volume de movimentações (Nadir / B4B Imports), tratar todos os itens com o mesmo peso em planilhas lentas gera ruptura em insumos críticos e capital parado em itens de baixo giro.
- **O que eu fiz:** implementei em C++20 um parser CSV bufferizado com `std::from_chars` e motor estatístico que agrupa saídas diárias, ordena o valor de consumo anual em Curva A/B/C, calcula desvio padrão ($\sigma$), estoque de segurança (`Z × σ × √L`), ponto de reposição (`d × L + ES`), cobertura em dias e gera CSV, JSON de benchmark e relatório HTML com gráfico de Pareto e simulador interativo.
- **Resultado:** **`100.000` movimentações (48 SKUs) processadas em `28,21 ms`** (`24,72 ms` parse CSV + `3,49 ms` cálculo ABC = **`3.545.109 linhas/s`**), suíte CTest 100% aprovada no CI e painel interativo no GitHub Pages com simulação de nível de serviço ($Z$) e lead time.

## Benchmark real (Release `-O3`)

| Métrica | Valor |
| --- | ---: |
| Movimentações processadas | `100.000` linhas |
| SKUs avaliados | `48` (12 Classe A · 12 B · 24 C) |
| Parse CSV | `24,72 ms` |
| Cálculo ABC + $\sigma$ + ES/PP | `3,49 ms` |
| **Tempo total** | **`28,21 ms`** |
| **Vazão** | **`3.545.109 linhas/s`** |

## Como compilar, testar e rodar

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/curva_abc --rows 100000
```

Flags opcionais: `--z 2.05` (nível de serviço 98%) e `--input meu_arquivo.csv`.

## Saídas geradas

- `output/curva_abc.csv` — separador `;` + BOM UTF-8 (pronto para Excel/Power BI)
- `output/benchmark.json` — métricas medidas com `std::chrono::steady_clock`
- `docs/index.html` — gráfico de Pareto SVG, filtros e simulador de `Z`/lead time

> **Dados 100% fictícios.** Catálogo inspirado em indústria vidreira e e-commerce, com saídas sintéticas determinísticas para benchmark.
