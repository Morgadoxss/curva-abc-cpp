#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace abc {

struct SkuCatalog {
    std::string sku;
    std::string nome;
    std::string categoria;
    double custo_unitario = 0.0;
    int lead_time_dias = 7;
    double estoque_atual = 0.0;
};

struct MovementRow {
    std::string sku;
    int dia = 0; // 0..364
    double saida = 0.0;
};

struct SkuResult {
    std::string sku;
    std::string nome;
    std::string categoria;
    double custo_unitario = 0.0;
    int lead_time_dias = 7;
    double estoque_atual = 0.0;
    double consumo_anual = 0.0;
    double valor_anual = 0.0;
    double share_pct = 0.0;
    double acumulado_pct = 0.0;
    char classe = 'C'; // A, B, C
    double media_diaria = 0.0;
    double desvio_diario = 0.0;
    double estoque_seguranca = 0.0;
    double ponto_pedido = 0.0;
    double cobertura_dias = 0.0;
    std::string status; // Crítico, Repor, Adequado, Excesso
};

struct BenchmarkMetrics {
    std::size_t rows_processed = 0;
    std::size_t sku_count = 0;
    double generate_or_parse_ms = 0.0;
    double compute_ms = 0.0;
    double total_ms = 0.0;
    double rows_per_sec = 0.0;
    double service_level_z = 1.65;
};

std::vector<SkuCatalog> default_catalog();

void generate_movements_csv(const std::string& path,
                            const std::vector<SkuCatalog>& catalog,
                            std::size_t target_rows);

std::vector<MovementRow> parse_movements_csv(const std::string& path);

std::vector<SkuResult> compute_abc(const std::vector<SkuCatalog>& catalog,
                                   const std::vector<MovementRow>& movements,
                                   int days_window = 365,
                                   double service_level_z = 1.65);

std::vector<SkuResult> run_from_csv(const std::string& csv_path,
                                    const std::vector<SkuCatalog>& catalog,
                                    BenchmarkMetrics& out_metrics,
                                    int days_window = 365,
                                    double service_level_z = 1.65);

void export_csv(const std::string& path, const std::vector<SkuResult>& results);
void export_benchmark_json(const std::string& path,
                           const std::vector<SkuResult>& results,
                           const BenchmarkMetrics& metrics);
void export_html_report(const std::string& path,
                        const std::vector<SkuResult>& results,
                        const BenchmarkMetrics& metrics);

std::string csv_escape(std::string_view s);
std::string json_escape(std::string_view s);

} // namespace abc
