#include "abc_engine.hpp"

#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string>

int main(int argc, char** argv) {
    std::size_t rows = 100000;
    double z = 1.65;
    std::string csv_in;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--rows" && i + 1 < argc) {
            rows = static_cast<std::size_t>(std::strtoull(argv[++i], nullptr, 10));
        } else if (arg == "--z" && i + 1 < argc) {
            z = std::strtod(argv[++i], nullptr);
        } else if (arg == "--input" && i + 1 < argc) {
            csv_in = argv[++i];
        }
    }

    auto catalog = abc::default_catalog();
    if (csv_in.empty()) {
        csv_in = "output/movimentacoes_bench.csv";
        abc::generate_movements_csv(csv_in, catalog, rows);
    }

    abc::BenchmarkMetrics metrics;
    auto results = abc::run_from_csv(csv_in, catalog, metrics, 365, z);
    abc::export_csv("output/curva_abc.csv", results);
    abc::export_benchmark_json("output/benchmark.json", results, metrics);
    abc::export_html_report("docs/index.html", results, metrics);

    std::cout << std::fixed << std::setprecision(2)
              << "Processadas " << metrics.rows_processed << " movimentacoes (" << metrics.sku_count << " SKUs)\n"
              << "Parse CSV: " << metrics.generate_or_parse_ms << " ms | "
              << "Calculo ABC: " << metrics.compute_ms << " ms | "
              << "Total: " << metrics.total_ms << " ms ("
              << static_cast<long long>(metrics.rows_per_sec) << " linhas/s)\n"
              << "Gerados: output/curva_abc.csv, output/benchmark.json, docs/index.html\n";
    return 0;
}
