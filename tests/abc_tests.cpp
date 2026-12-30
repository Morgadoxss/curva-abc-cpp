#include "abc_engine.hpp"

#include <cassert>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <vector>

static int passed = 0;

static void check(bool cond, const char* msg) {
    if (!cond) {
        std::cerr << "FALHOU: " << msg << "\n";
        std::exit(1);
    }
    passed++;
}

int main() {
    // 1. Classificação A/B/C e soma 100%
    std::vector<abc::SkuCatalog> cat = {
        {"S1", "Item Alto", "Cat1", 100.0, 9, 50.0},
        {"S2", "Item Medio", "Cat1", 20.0, 4, 20.0},
        {"S3", "Item Baixo", "Cat2", 5.0, 4, 5.0},
        {"S4", "Sem Consumo", "Cat2", 10.0, 4, 10.0},
    };
    std::vector<abc::MovementRow> movs = {
        {"S1", 0, 8.0},   // 800 (76.2%)
        {"S1", 1, 0.0},
        {"S2", 0, 10.0},  // 200 (19.0% -> acum 95.2%)
        {"S3", 0, 10.0},  // 50  (4.8%  -> acum 100%)
    };
    auto res = abc::compute_abc(cat, movs, 10, 1.65);
    check(res.size() == 4, "Deve retornar 4 SKUs");
    check(res[0].sku == "S1" && res[0].classe == 'A', "S1 deve ser classe A");
    check(res[1].sku == "S2" && res[1].classe == 'B', "S2 deve ser classe B");
    check(res[2].sku == "S3" && res[2].classe == 'C', "S3 deve ser classe C");
    check(std::abs(res[3].consumo_anual) < 1e-9, "S4 consumo zero");
    check(res[3].status == "Adequado", "S4 sem demanda deve ficar Adequado");
    check(std::abs(res.back().acumulado_pct - 100.0) < 0.01, "Soma acumulada deve fechar em 100%");
    check(res[0].desvio_diario > 0.0, "Desvio padrao S1 > 0");
    check(res[0].ponto_pedido > res[0].estoque_seguranca, "PP > ES quando ha demanda");

    // 2. Round-trip CSV
    auto tmp = (std::filesystem::temp_directory_path() / "abc_test_movs.csv").string();
    auto def_cat = abc::default_catalog();
    abc::generate_movements_csv(tmp, def_cat, 480);
    auto parsed = abc::parse_movements_csv(tmp);
    check(parsed.size() == 480, "Round-trip CSV deve ler 480 linhas");
    std::filesystem::remove(tmp);

    // 3. Benchmark execution
    abc::BenchmarkMetrics bm;
    auto def_res = abc::compute_abc(def_cat, parsed, 365, 1.65);
    check(def_res.size() == def_cat.size(), "Deve classificar todo o catalogo padrao");
    check(abc::csv_escape("a;b") == "\"a;b\"", "Escape CSV com ponto e virgula");
    check(abc::json_escape("a\"b") == "\"a\\\"b\"", "Escape JSON com aspas");
    (void)bm;

    std::cout << "OK: " << passed << " testes passaram.\n";
    return 0;
}
