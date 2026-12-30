#include "abc_engine.hpp"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <numeric>
#include <random>
#include <sstream>
#include <stdexcept>
#include <unordered_map>

namespace abc {

std::vector<SkuCatalog> default_catalog() {
    return {
        {"MP-001", "Areia sílica lavada (t)", "Matéria-prima", 185.0, 5, 92.0},
        {"MP-002", "Barrilha soda calcinada (t)", "Matéria-prima", 2150.0, 12, 34.0},
        {"MP-003", "Calcário calcítico moído (t)", "Matéria-prima", 142.0, 6, 48.0},
        {"MP-004", "Dolomita granulada (t)", "Matéria-prima", 168.0, 7, 36.0},
        {"MP-005", "Feldspato potássico (t)", "Matéria-prima", 510.0, 14, 14.0},
        {"MP-006", "Caco de vidro reciclado (t)", "Matéria-prima", 112.0, 4, 125.0},
        {"MP-007", "Sulfato de sódio (t)", "Matéria-prima", 980.0, 15, 6.0},
        {"MP-008", "Descolorante mineral selênio (kg)", "Matéria-prima", 240.0, 21, 18.0},
        {"EM-001", "Colmeia divisora 24 copos", "Embalagens", 2.40, 8, 9200.0},
        {"EM-002", "Caixa ondulada 12 taças", "Embalagens", 3.85, 8, 6400.0},
        {"EM-003", "Caixa reforçada assadeiras", "Embalagens", 5.60, 10, 2900.0},
        {"EM-004", "Pallet PBR madeira tratada", "Embalagens", 68.0, 7, 195.0},
        {"EM-005", "Filme stretch 500mm 25 micras", "Embalagens", 54.0, 5, 110.0},
        {"EM-006", "Divisora papelão para pratos", "Embalagens", 1.95, 9, 8500.0},
        {"EM-007", "Fita adesiva acrílica 48x100", "Embalagens", 6.90, 4, 480.0},
        {"EM-008", "Papel kraft forro de pallet (kg)", "Embalagens", 6.20, 6, 950.0},
        {"EM-009", "Etiqueta térmica 100x150 (rolo)", "Embalagens", 24.5, 4, 160.0},
        {"EM-010", "Cantoneira de papelão 1,2m", "Embalagens", 4.10, 7, 1400.0},
        {"EC-001", "Conjunto 6 copos americano", "E-commerce", 29.9, 5, 420.0},
        {"EC-002", "Taça vinho 380ml kit 6", "E-commerce", 84.9, 6, 210.0},
        {"EC-003", "Assadeira vidro retangular 3,5L", "E-commerce", 69.9, 6, 290.0},
        {"EC-004", "Lasanheira vidro com tampa", "E-commerce", 92.0, 8, 95.0},
        {"EC-005", "Kit 4 potes vidro herméticos", "E-commerce", 119.0, 9, 130.0},
        {"EC-006", "Tigela multiuso 2,4L", "E-commerce", 41.5, 5, 360.0},
        {"EC-007", "Prato fundo Duralex unidade", "E-commerce", 15.9, 5, 880.0},
        {"EC-008", "Jarra de vidro 1,5L", "E-commerce", 54.0, 7, 240.0},
        {"EC-009", "Copo long drink 320ml kit 6", "E-commerce", 44.0, 5, 290.0},
        {"EC-010", "Saladeira vidro 3L", "E-commerce", 62.0, 7, 115.0},
        {"MN-001", "Rolamento eixo forno 6208", "Manutenção", 135.0, 14, 18.0},
        {"MN-002", "Correia transportadora V-B52", "Manutenção", 89.0, 10, 14.0},
        {"MN-003", "Válvula solenoide pneumática", "Manutenção", 320.0, 18, 5.0},
        {"MN-004", "Sensor óptico linha inspeção", "Manutenção", 490.0, 20, 4.0},
        {"MN-005", "Termopar tipo S forno", "Manutenção", 860.0, 25, 2.0},
        {"MN-006", "Óleo hidráulico ISO 68 (20L)", "Manutenção", 390.0, 6, 9.0},
        {"MN-007", "Filtro ar-condicionado painel", "Manutenção", 58.0, 7, 24.0},
        {"MN-008", "Graxa alta temperatura (kg)", "Manutenção", 74.0, 8, 19.0},
        {"MN-009", "Disco corte refratário 350mm", "Manutenção", 125.0, 10, 12.0},
        {"MN-010", "Mangueira ar comprimido (m)", "Manutenção", 18.5, 5, 110.0},
        {"EP-001", "Óculos proteção incolor CA", "EPI", 14.5, 4, 120.0},
        {"EP-002", "Luva vaqueta empilhadeira", "EPI", 29.9, 5, 52.0},
        {"EP-003", "Protetor auricular plug", "EPI", 2.80, 3, 450.0},
        {"EP-004", "Bota segurança biqueira composite", "EPI", 148.0, 10, 26.0},
        {"EP-005", "Protetor solar FPS 50 (200ml)", "EPI", 32.0, 4, 38.0},
        {"EP-006", "Máscara PFF2 com válvula", "EPI", 4.60, 4, 290.0},
        {"EP-007", "Colete refletivo classe 2", "EPI", 22.0, 5, 42.0},
        {"EP-008", "Óculos sobreposição grau", "EPI", 24.9, 6, 28.0},
        {"EP-009", "Respirador semifacial", "EPI", 92.0, 12, 8.0},
        {"EP-010", "Avental raspa solda/forno", "EPI", 78.0, 9, 14.0},
    };
}

static double base_daily_demand(std::size_t idx, const SkuCatalog& s) {
    // Distribuição pareto realista para produzir classes A, B e C bem distintas
    if (s.sku == "MP-002") return 5.8;
    if (s.sku == "MP-001") return 44.0;
    if (s.sku == "EM-001") return 1850.0;
    if (s.sku == "EM-002") return 1020.0;
    if (s.sku == "MP-005") return 4.2;
    if (s.sku == "EM-004") return 31.0;
    if (s.sku == "EC-002") return 18.0;
    if (s.sku == "EC-005") return 11.0;
    if (s.sku == "MP-006") return 30.0;
    if (s.sku == "MP-003") return 18.0;
    if (s.sku == "MP-004") return 14.0;
    if (s.sku == "EM-003") return 260.0;
    if (s.sku == "EM-006") return 890.0;
    if (s.sku == "EM-005") return 16.0;
    if (s.sku == "EC-003") return 14.0;
    if (s.sku == "EC-001") return 28.0;
    if (s.sku == "EC-006") return 16.0;
    if (s.sku == "EC-004") return 7.5;
    if (s.sku == "MP-007") return 1.1;
    if (s.sku == "MN-005") return 0.14;
    if (s.sku == "EP-001") return 9.0;
    if (s.sku == "EP-002") return 4.2;
    if (s.categoria == "E-commerce") return 6.0 + static_cast<double>(idx % 5);
    if (s.categoria == "Embalagens") return 20.0 + static_cast<double>((idx * 7) % 30);
    if (s.categoria == "EPI") return 1.2 + static_cast<double>(idx % 4) * 0.7;
    return 0.4 + static_cast<double>(idx % 3) * 0.25;
}

void generate_movements_csv(const std::string& path,
                            const std::vector<SkuCatalog>& catalog,
                            std::size_t target_rows) {
    std::filesystem::create_directories(std::filesystem::path(path).parent_path());
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) throw std::runtime_error("Falha ao criar CSV: " + path);

    std::vector<char> buf(1 << 16);
    out.rdbuf()->pubsetbuf(buf.data(), static_cast<std::streamsize>(buf.size()));
    out << "sku;dia;saida\n";

    std::mt19937_64 rng(421337ULL);
    std::uniform_real_distribution<double> noise(0.55, 1.48);

    std::vector<double> per_event(catalog.size());
    double avg_events_per_sku = static_cast<double>(target_rows) / static_cast<double>(catalog.size());
    for (std::size_t i = 0; i < catalog.size(); ++i) {
        double daily = base_daily_demand(i, catalog[i]);
        per_event[i] = daily * 365.0 / avg_events_per_sku;
    }

    std::string chunk;
    chunk.reserve(1 << 16);
    char line[96];

    for (std::size_t r = 0; r < target_rows; ++r) {
        std::size_t idx = r % catalog.size();
        int dia = static_cast<int>((r / catalog.size()) % 365);
        double qty = per_event[idx] * noise(rng);
        int len = std::snprintf(line, sizeof(line), "%s;%d;%.4f\n",
                                catalog[idx].sku.c_str(), dia, qty);
        chunk.append(line, static_cast<std::size_t>(len));
        if (chunk.size() >= 60000) {
            out.write(chunk.data(), static_cast<std::streamsize>(chunk.size()));
            chunk.clear();
        }
    }
    if (!chunk.empty()) {
        out.write(chunk.data(), static_cast<std::streamsize>(chunk.size()));
    }
}

std::vector<MovementRow> parse_movements_csv(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("Falha ao abrir CSV: " + path);

    std::vector<MovementRow> rows;
    rows.reserve(105000);

    std::string line;
    if (!std::getline(in, line)) return rows; // header

    while (std::getline(in, line)) {
        if (line.empty()) continue;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        auto p1 = line.find(';');
        if (p1 == std::string::npos) continue;
        auto p2 = line.find(';', p1 + 1);
        if (p2 == std::string::npos) continue;

        MovementRow row;
        row.sku = line.substr(0, p1);
        std::from_chars(line.data() + p1 + 1, line.data() + p2, row.dia);
        row.saida = std::strtod(line.c_str() + p2 + 1, nullptr);
        rows.push_back(std::move(row));
    }
    return rows;
}

std::vector<SkuResult> compute_abc(const std::vector<SkuCatalog>& catalog,
                                   const std::vector<MovementRow>& movements,
                                   int days_window,
                                   double service_level_z) {
    if (days_window <= 0) days_window = 365;
    std::unordered_map<std::string, std::size_t> sku_idx;
    sku_idx.reserve(catalog.size() * 2);
    for (std::size_t i = 0; i < catalog.size(); ++i) {
        sku_idx[catalog[i].sku] = i;
    }

    const std::size_t n = catalog.size();
    std::vector<std::vector<double>> daily(n, std::vector<double>(static_cast<std::size_t>(days_window), 0.0));
    std::vector<double> total_qty(n, 0.0);

    for (const auto& m : movements) {
        auto it = sku_idx.find(m.sku);
        if (it == sku_idx.end()) continue;
        std::size_t i = it->second;
        int d = (m.dia >= 0 && m.dia < days_window) ? m.dia : 0;
        daily[i][static_cast<std::size_t>(d)] += m.saida;
        total_qty[i] += m.saida;
    }

    std::vector<SkuResult> results;
    results.reserve(n);
    double grand_total = 0.0;

    for (std::size_t i = 0; i < n; ++i) {
        const auto& s = catalog[i];
        SkuResult r;
        r.sku = s.sku;
        r.nome = s.nome;
        r.categoria = s.categoria;
        r.custo_unitario = s.custo_unitario;
        r.lead_time_dias = s.lead_time_dias;
        r.estoque_atual = s.estoque_atual;
        r.consumo_anual = total_qty[i];
        r.valor_anual = total_qty[i] * s.custo_unitario;
        r.media_diaria = total_qty[i] / static_cast<double>(days_window);

        double sum_sq = 0.0;
        for (double v : daily[i]) {
            double diff = v - r.media_diaria;
            sum_sq += diff * diff;
        }
        r.desvio_diario = std::sqrt(sum_sq / static_cast<double>(days_window));
        r.estoque_seguranca = service_level_z * r.desvio_diario * std::sqrt(static_cast<double>(s.lead_time_dias));
        r.ponto_pedido = r.media_diaria * static_cast<double>(s.lead_time_dias) + r.estoque_seguranca;
        r.cobertura_dias = r.media_diaria > 0.0 ? (s.estoque_atual / r.media_diaria) : 999.0;

        if (r.media_diaria <= 0.0) {
            r.status = "Adequado";
        } else if (s.estoque_atual < r.estoque_seguranca) {
            r.status = "Crítico";
        } else if (s.estoque_atual <= r.ponto_pedido) {
            r.status = "Repor";
        } else if (r.cobertura_dias > std::max(60.0, static_cast<double>(s.lead_time_dias) * 6.0)) {
            r.status = "Excesso";
        } else {
            r.status = "Adequado";
        }

        grand_total += r.valor_anual;
        results.push_back(std::move(r));
    }

    std::sort(results.begin(), results.end(), [](const SkuResult& a, const SkuResult& b) {
        return a.valor_anual > b.valor_anual;
    });

    double running = 0.0;
    for (std::size_t i = 0; i < results.size(); ++i) {
        double prev_pct = running;
        results[i].share_pct = grand_total > 0.0 ? (results[i].valor_anual / grand_total) * 100.0 : 0.0;
        running += results[i].share_pct;
        results[i].acumulado_pct = std::min(100.0, running);

        if (i == 0 || running <= 80.0) {
            results[i].classe = 'A';
        } else if (prev_pct < 95.0) {
            results[i].classe = 'B';
        } else {
            results[i].classe = 'C';
        }
    }
    return results;
}

std::vector<SkuResult> run_from_csv(const std::string& csv_path,
                                    const std::vector<SkuCatalog>& catalog,
                                    BenchmarkMetrics& out_metrics,
                                    int days_window,
                                    double service_level_z) {
    using clock = std::chrono::steady_clock;
    auto t0 = clock::now();
    auto rows = parse_movements_csv(csv_path);
    auto t1 = clock::now();
    auto res = compute_abc(catalog, rows, days_window, service_level_z);
    auto t2 = clock::now();

    out_metrics.rows_processed = rows.size();
    out_metrics.sku_count = catalog.size();
    out_metrics.generate_or_parse_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    out_metrics.compute_ms = std::chrono::duration<double, std::milli>(t2 - t1).count();
    out_metrics.total_ms = std::chrono::duration<double, std::milli>(t2 - t0).count();
    out_metrics.rows_per_sec = out_metrics.total_ms > 0.0
        ? (static_cast<double>(rows.size()) / (out_metrics.total_ms / 1000.0))
        : 0.0;
    out_metrics.service_level_z = service_level_z;
    return res;
}

std::string csv_escape(std::string_view s) {
    bool need = s.find_first_of(";\"\n\r") != std::string_view::npos;
    if (!need) return std::string(s);
    std::string out = "\"";
    for (char c : s) {
        if (c == '"') out += "\"\"";
        else out += c;
    }
    out += '"';
    return out;
}

std::string json_escape(std::string_view s) {
    std::string out;
    out.reserve(s.size() + 4);
    out += '"';
    for (char c : s) {
        switch (c) {
            case '\\': out += "\\\\"; break;
            case '"': out += "\\\""; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default: out += c; break;
        }
    }
    out += '"';
    return out;
}

} // namespace abc
