#include "abc_engine.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace abc {

static std::string fmt_pt_dec(double v, int prec = 2) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(prec) << v;
    std::string s = oss.str();
    for (char& c : s) {
        if (c == '.') c = ',';
    }
    return s;
}

void export_csv(const std::string& path, const std::vector<SkuResult>& results) {
    std::filesystem::create_directories(std::filesystem::path(path).parent_path());
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) throw std::runtime_error("Falha ao criar CSV: " + path);
    out << "\xEF\xBB\xBF";
    out << "SKU;Item;Categoria;Classe;Valor Anual (R$);% Participacao;% Acumulado;Media Diaria;Desvio Diaria;Lead Time (d);Estoque Seguranca;Ponto Pedido;Estoque Atual;Cobertura (d);Status\r\n";
    for (const auto& r : results) {
        out << csv_escape(r.sku) << ';'
            << csv_escape(r.nome) << ';'
            << csv_escape(r.categoria) << ';'
            << r.classe << ';'
            << fmt_pt_dec(r.valor_anual, 2) << ';'
            << fmt_pt_dec(r.share_pct, 2) << ';'
            << fmt_pt_dec(r.acumulado_pct, 2) << ';'
            << fmt_pt_dec(r.media_diaria, 2) << ';'
            << fmt_pt_dec(r.desvio_diario, 2) << ';'
            << r.lead_time_dias << ';'
            << fmt_pt_dec(r.estoque_seguranca, 1) << ';'
            << fmt_pt_dec(r.ponto_pedido, 1) << ';'
            << fmt_pt_dec(r.estoque_atual, 1) << ';'
            << fmt_pt_dec(r.cobertura_dias, 1) << ';'
            << csv_escape(r.status) << "\r\n";
    }
}

static std::string build_json_array(const std::vector<SkuResult>& results) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(4);
    oss << '[';
    for (std::size_t i = 0; i < results.size(); ++i) {
        const auto& r = results[i];
        if (i > 0) oss << ',';
        oss << '{'
            << "\"sku\":" << json_escape(r.sku) << ','
            << "\"nome\":" << json_escape(r.nome) << ','
            << "\"categoria\":" << json_escape(r.categoria) << ','
            << "\"classe\":" << '"' << r.classe << '"' << ','
            << "\"custo\":" << r.custo_unitario << ','
            << "\"lead\":" << r.lead_time_dias << ','
            << "\"estoque\":" << r.estoque_atual << ','
            << "\"consumoAnual\":" << r.consumo_anual << ','
            << "\"valorAnual\":" << r.valor_anual << ','
            << "\"share\":" << r.share_pct << ','
            << "\"acum\":" << r.acumulado_pct << ','
            << "\"mediaDia\":" << r.media_diaria << ','
            << "\"desvioDia\":" << r.desvio_diario << ','
            << "\"es\":" << r.estoque_seguranca << ','
            << "\"pp\":" << r.ponto_pedido << ','
            << "\"cob\":" << r.cobertura_dias << ','
            << "\"status\":" << json_escape(r.status)
            << '}';
    }
    oss << ']';
    return oss.str();
}

void export_benchmark_json(const std::string& path,
                           const std::vector<SkuResult>& results,
                           const BenchmarkMetrics& metrics) {
    std::filesystem::create_directories(std::filesystem::path(path).parent_path());
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) throw std::runtime_error("Falha ao criar JSON: " + path);
    out << std::fixed << std::setprecision(2);
    out << "{\n"
        << "  \"rows_processed\": " << metrics.rows_processed << ",\n"
        << "  \"sku_count\": " << metrics.sku_count << ",\n"
        << "  \"parse_ms\": " << metrics.generate_or_parse_ms << ",\n"
        << "  \"compute_ms\": " << metrics.compute_ms << ",\n"
        << "  \"total_ms\": " << metrics.total_ms << ",\n"
        << "  \"rows_per_sec\": " << metrics.rows_per_sec << ",\n"
        << "  \"service_level_z\": " << metrics.service_level_z << ",\n"
        << "  \"class_a\": " << std::count_if(results.begin(), results.end(), [](const auto& r){ return r.classe == 'A'; }) << ",\n"
        << "  \"class_b\": " << std::count_if(results.begin(), results.end(), [](const auto& r){ return r.classe == 'B'; }) << ",\n"
        << "  \"class_c\": " << std::count_if(results.begin(), results.end(), [](const auto& r){ return r.classe == 'C'; }) << "\n"
        << "}\n";
}

void export_html_report(const std::string& path,
                        const std::vector<SkuResult>& results,
                        const BenchmarkMetrics& metrics) {
    std::filesystem::create_directories(std::filesystem::path(path).parent_path());
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) throw std::runtime_error("Falha ao criar HTML: " + path);

    std::string data_json = build_json_array(results);
    std::ostringstream bench;
    bench << std::fixed << std::setprecision(2)
          << "{\"rows\":" << metrics.rows_processed
          << ",\"skus\":" << metrics.sku_count
          << ",\"parseMs\":" << metrics.generate_or_parse_ms
          << ",\"computeMs\":" << metrics.compute_ms
          << ",\"totalMs\":" << metrics.total_ms
          << ",\"rowsPerSec\":" << metrics.rows_per_sec << "}";

    out << R"HTML(<!doctype html>
<html lang="pt-BR">
<head>
  <meta charset="utf-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1" />
  <title>Motor de Curva ABC & Ponto de Pedido — C++20</title>
  <style>
    :root{--bg:#f4f6fa;--card:#fff;--ink:#141b2d;--muted:#58657e;--line:#dce2ec;--accent:#4338ca;--a:#4338ca;--b:#0284c7;--c:#64748b;--bad:#b91c1c;--bad-bg:#fee2e2;--warn:#a16207;--warn-bg:#fef9c3;--ok:#15803d;--ok-bg:#dcfce7;--exc:#6d28d9;--exc-bg:#ede9fe}
    *{box-sizing:border-box}
    body{margin:0;font-family:"Segoe UI",system-ui,-apple-system,Roboto,Arial,sans-serif;background:var(--bg);color:var(--ink);line-height:1.45}
    .wrap{max-width:1260px;margin:0 auto;padding:18px 18px 48px}
    nav{display:flex;flex-wrap:wrap;justify-content:space-between;align-items:center;gap:10px;padding-bottom:12px;border-bottom:1px solid var(--line);font-size:14px;margin-bottom:18px}
    nav a{color:var(--accent);text-decoration:none;font-weight:700}
    nav a:hover{text-decoration:underline}
    .ext{display:flex;gap:14px}
    .kicker{font-size:12px;font-weight:800;text-transform:uppercase;letter-spacing:.05em;color:var(--accent);margin:0 0 4px}
    h1{font-size:clamp(24px,4vw,36px);margin:0 0 6px;line-height:1.15}
    .sub{margin:0 0 14px;color:var(--muted);max-width:84ch}
    .bench{display:grid;grid-template-columns:repeat(4,1fr);gap:10px;margin-bottom:12px;background:#141b2d;color:#fff;padding:14px;border-radius:10px}
    .bench .l{font-size:11.5px;color:#b8c3dc;text-transform:uppercase;letter-spacing:.04em}
    .bench .v{font-size:clamp(18px,2.4vw,26px);font-weight:800;margin-top:2px;white-space:nowrap}
    .controls{display:grid;grid-template-columns:1.2fr 1fr 1fr 1fr 1fr auto;gap:10px;background:var(--card);border:1px solid var(--line);padding:12px;border-radius:8px;margin-bottom:12px}
    label{display:block;font-size:11px;font-weight:700;text-transform:uppercase;color:var(--muted);margin-bottom:4px}
    select,input,button{font:inherit;min-height:36px}
    select,input{width:100%;border:1px solid var(--line);border-radius:6px;padding:6px 8px;background:#fff;color:var(--ink)}
    .btn{border:1px solid var(--line);background:#fff;color:var(--ink);border-radius:6px;padding:0 14px;font-weight:700;font-size:13px;cursor:pointer;white-space:nowrap}
    .btn.primary{background:var(--accent);border-color:var(--accent);color:#fff}
    .kpis{display:grid;grid-template-columns:repeat(4,1fr);gap:10px;margin-bottom:12px}
    .kpi{background:var(--card);border:1px solid var(--line);border-left:4px solid var(--accent);border-radius:8px;padding:14px}
    .kpi.a{border-left-color:var(--a)}.kpi.b{border-left-color:var(--b)}.kpi.c{border-left-color:var(--c)}.kpi.bad{border-left-color:var(--bad)}
    .kpi .l{font-size:12px;color:var(--muted);font-weight:600}
    .kpi .v{font-size:clamp(20px,2.6vw,28px);font-weight:800;margin:2px 0;white-space:nowrap}
    .kpi .s{font-size:12px;color:var(--muted)}
    .card{background:var(--card);border:1px solid var(--line);border-radius:8px;padding:14px;margin-bottom:12px;min-width:0}
    .card h2{font-size:15px;margin:0 0 8px}
    .table-head{display:flex;flex-wrap:wrap;justify-content:space-between;align-items:center;gap:8px;margin-bottom:10px}
    .table-head h2{margin:0}
    .table-scroll{overflow-x:auto}
    table{width:100%;border-collapse:collapse;font-size:13px}
    th{text-align:left;font-size:11px;text-transform:uppercase;color:var(--muted);background:#f8fafc;padding:8px 7px;border-bottom:1px solid var(--line);white-space:nowrap}
    td{padding:8px 7px;border-bottom:1px solid var(--line)}
    td.num,th.num{text-align:right;font-variant-numeric:tabular-nums;white-space:nowrap}
    .pill{display:inline-block;padding:2px 8px;border-radius:999px;font-size:11px;font-weight:800;white-space:nowrap}
    .cls-A{background:#e0e7ff;color:#3730a3}.cls-B{background:#e0f2fe;color:#0369a1}.cls-C{background:#f1f5f9;color:#475569}
    .st-Crítico{background:var(--bad-bg);color:var(--bad)}.st-Repor{background:var(--warn-bg);color:var(--warn)}.st-Adequado{background:var(--ok-bg);color:var(--ok)}.st-Excesso{background:var(--exc-bg);color:var(--exc)}
    .legend{display:flex;flex-wrap:wrap;gap:14px;font-size:12px;color:var(--muted);margin-top:6px}
    .sw{display:inline-block;width:11px;height:11px;border-radius:2px;margin-right:5px;vertical-align:-1px}
    footer{margin-top:18px;padding-top:12px;border-top:1px solid var(--line);font-size:13px;color:var(--muted)}
    @media(max-width:1000px){.controls{grid-template-columns:1fr 1fr 1fr}.bench,.kpis{grid-template-columns:1fr 1fr}}
    @media(max-width:560px){.controls,.bench,.kpis{grid-template-columns:1fr}}
  </style>
</head>
<body>
  <main class="wrap">
    <nav aria-label="Navegação">
      <a href="https://morgadoxss.github.io/portfolio/">← Voltar ao portfólio</a>
      <div class="ext">
        <a href="https://github.com/Morgadoxss/curva-abc-cpp" target="_blank" rel="noreferrer">Código C++20 ↗</a>
        <a href="https://github.com/Morgadoxss" target="_blank" rel="noreferrer">GitHub ↗</a>
      </div>
    </nav>
    <p class="kicker">C++20 · CMake · CTest · Curva ABC · Benchmark Real</p>
    <h1>Motor de Curva ABC &amp; Ponto de Pedido</h1>
    <p class="sub">Saída real processada em <strong>C++20</strong> (compilado com <code>-O3</code>): analisa movimentações diárias, classifica itens em Curva A/B/C (80/15/5%) e calcula estoque de segurança (<code>Z × σ × √L</code>) e ponto de reposição. Ajuste o nível de serviço e o multiplicador de lead time para simular cenários em tempo real. Dados fictícios.</p>

    <section class="bench" aria-label="Benchmark real C++20">
      <div><div class="l">Linhas processadas (CSV)</div><div class="v" id="b-rows">-</div></div>
      <div><div class="l">Tempo total (parse + ABC)</div><div class="v" id="b-total">-</div></div>
      <div><div class="l">Vazão real</div><div class="v" id="b-rate">-</div></div>
      <div><div class="l">Cálculo puro (ABC + σ)</div><div class="v" id="b-comp">-</div></div>
    </section>

    <div class="controls">
      <div><label for="f-search">Buscar SKU / Item</label><input id="f-search" type="search" placeholder="Ex.: barrilha, EP-001..." /></div>
      <div><label for="f-cls">Classe ABC</label><select id="f-cls"><option value="all">Todas</option><option value="A">Classe A (80%)</option><option value="B">Classe B (15%)</option><option value="C">Classe C (5%)</option></select></div>
      <div><label for="f-cat">Categoria</label><select id="f-cat"><option value="all">Todas</option></select></div>
      <div><label for="f-st">Status</label><select id="f-st"><option value="all">Todos</option><option value="Crítico">Crítico</option><option value="Repor">Repor</option><option value="Adequado">Adequado</option><option value="Excesso">Excesso</option></select></div>
      <div><label for="f-z">Nível de serviço (Z)</label><select id="f-z"><option value="1.28">90% (Z=1,28)</option><option value="1.65" selected>95% (Z=1,65)</option><option value="2.05">98% (Z=2,05)</option><option value="2.33">99% (Z=2,33)</option></select></div>
      <div><label for="f-lt">Lead time ×</label><select id="f-lt"><option value="1" selected>1,0×</option><option value="1.25">1,25×</option><option value="1.5">1,5×</option><option value="2">2,0×</option></select></div>
    </div>

    <section class="kpis">
      <div class="kpi a"><div class="l">Classe A</div><div class="v" id="k-a">0</div><div class="s" id="k-as">SKUs · ~80% do valor</div></div>
      <div class="kpi b"><div class="l">Classe B</div><div class="v" id="k-b">0</div><div class="s" id="k-bs">SKUs · ~15% do valor</div></div>
      <div class="kpi c"><div class="l">Classe C</div><div class="v" id="k-c">0</div><div class="s" id="k-cs">SKUs · ~5% do valor</div></div>
      <div class="kpi bad"><div class="l">Pedem ação (Crítico / Repor)</div><div class="v" id="k-act">0</div><div class="s" id="k-val">R$ 0</div></div>
    </section>

    <section class="card">
      <h2>Gráfico de Pareto — Top 20 itens por valor de consumo anual</h2>
      <div id="pareto"></div>
      <div class="legend">
        <span><span class="sw" style="background:var(--a)"></span>Classe A</span>
        <span><span class="sw" style="background:var(--b)"></span>Classe B</span>
        <span><span class="sw" style="background:var(--c)"></span>Classe C</span>
        <span><span class="sw" style="background:#ea580c;height:3px;vertical-align:middle"></span>% Acumulado (guias 80% e 95%)</span>
      </div>
    </section>

    <section class="card">
      <div class="table-head">
        <h2>Itens classificados e ponto de reposição</h2>
        <div style="display:flex;gap:8px;align-items:center">
          <span id="row-count" class="pill cls-C">0 SKUs</span>
          <button type="button" class="btn primary" id="btn-csv">Exportar CSV</button>
        </div>
      </div>
      <div class="table-scroll">
        <table>
          <thead><tr><th>SKU</th><th>Item</th><th>Categoria</th><th>Classe</th><th class="num">Valor/ano</th><th class="num">% Acum.</th><th class="num">Est. Seg.</th><th class="num">Ponto Pedido</th><th class="num">Atual</th><th class="num">Cobertura</th><th>Status</th></tr></thead>
          <tbody id="tbody"></tbody>
        </table>
      </div>
    </section>

    <footer>Relatório gerado automaticamente por <strong>curva_abc</strong> (C++20 / CMake) usando dados fictícios. Fórmulas: ES = Z × σ × √L e PP = d × L + ES.</footer>
  </main>
  <script>
    const DATA = )HTML" << data_json << R"HTML(;
    const BENCH = )HTML" << bench.str() << R"HTML(;
    const fmtBRL = v => Number(v).toLocaleString('pt-BR',{style:'currency',currency:'BRL',maximumFractionDigits:0});
    const fmtNum = (v,d=1) => Number(v).toLocaleString('pt-BR',{minimumFractionDigits:d,maximumFractionDigits:d});
    const esc = s => String(s ?? '').replace(/[&<>"']/g, m => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[m]));

    document.getElementById('b-rows').textContent = BENCH.rows.toLocaleString('pt-BR');
    document.getElementById('b-total').textContent = fmtNum(BENCH.totalMs, 1) + ' ms';
    document.getElementById('b-rate').textContent = Math.round(BENCH.rowsPerSec).toLocaleString('pt-BR') + ' linhas/s';
    document.getElementById('b-comp').textContent = fmtNum(BENCH.computeMs, 1) + ' ms';

    const fCat = document.getElementById('f-cat');
    [...new Set(DATA.map(r => r.categoria))].sort().forEach(c => {
      const o = document.createElement('option'); o.value = c; o.textContent = c; fCat.appendChild(o);
    });
    const els = ['f-search','f-cls','f-cat','f-st','f-z','f-lt'].map(id => document.getElementById(id));

    function recalc(){
      const z = Number(document.getElementById('f-z').value);
      const ltMult = Number(document.getElementById('f-lt').value);
      const q = document.getElementById('f-search').value.trim().toLowerCase();
      const cls = document.getElementById('f-cls').value;
      const cat = fCat.value;
      const stF = document.getElementById('f-st').value;
      const sim = DATA.map(r => {
        const lt = r.lead * ltMult;
        const es = z * r.desvioDia * Math.sqrt(lt);
        const pp = r.mediaDia * lt + es;
        let status = 'Adequado';
        if (r.mediaDia > 0) {
          if (r.estoque < es) status = 'Crítico';
          else if (r.estoque <= pp) status = 'Repor';
          else if (r.cob > Math.max(60, lt * 6)) status = 'Excesso';
        }
        return { ...r, ltSim: lt, esSim: es, ppSim: pp, statusSim: status };
      });
      return sim.filter(r =>
        (!q || r.sku.toLowerCase().includes(q) || r.nome.toLowerCase().includes(q)) &&
        (cls === 'all' || r.classe === cls) &&
        (cat === 'all' || r.categoria === cat) &&
        (stF === 'all' || r.statusSim === stF)
      );
    }

    function renderPareto(rows){
      const top = rows.slice(0, 20);
      if(!top.length){ document.getElementById('pareto').innerHTML = '<p class="sub">Sem itens no filtro.</p>'; return; }
      const W=960, H=250, pL=42, pR=42, pT=18, pB=46, pw=W-pL-pR, ph=H-pT-pB;
      const maxV = Math.max(...top.map(r=>r.valorAnual), 1);
      const slot = pw / top.length, bw = Math.min(34, slot*0.72);
      const colors = {A:'#4338ca', B:'#0284c7', C:'#64748b'};
      let svg = `<svg viewBox="0 0 ${W} ${H}" width="100%" role="img" aria-label="Gráfico de Pareto Curva ABC">`;
      [80,95].forEach(pct => {
        const y = pT + ph * (1 - pct/100);
        svg += `<line x1="${pL}" y1="${y}" x2="${W-pR}" y2="${y}" stroke="#ea580c" stroke-dasharray="4 4" stroke-width="1" opacity=".6"/>`;
        svg += `<text x="${W-pR+4}" y="${y+4}" font-size="11" fill="#ea580c" font-weight="700">${pct}%</text>`;
      });
      const pts = [];
      top.forEach((r,i) => {
        const cx = pL + i*slot + slot/2;
        const bh = ph * (r.valorAnual / maxV);
        svg += `<rect x="${cx-bw/2}" y="${pT+ph-bh}" width="${bw}" height="${bh}" fill="${colors[r.classe]}"><title>${esc(r.sku+' '+r.nome)} — ${fmtBRL(r.valorAnual)} (${fmtNum(r.acum)}% acum.)</title></rect>`;
        svg += `<text x="${cx}" y="${H-28}" text-anchor="end" transform="rotate(-35 ${cx} ${H-28})" font-size="10" fill="#58657e">${esc(r.sku)}</text>`;
        pts.push(`${cx.toFixed(1)},${(pT + ph*(1 - r.acum/100)).toFixed(1)}`);
      });
      svg += `<polyline points="${pts.join(' ')}" fill="none" stroke="#ea580c" stroke-width="2.5"/>`;
      top.forEach((r,i) => {
        const [x,y] = pts[i].split(',');
        svg += `<circle cx="${x}" cy="${y}" r="3" fill="#ea580c"/>`;
      });
      svg += '</svg>';
      document.getElementById('pareto').innerHTML = svg;
    }

    function render(){
      const rows = recalc();
      const cA = rows.filter(r=>r.classe==='A').length;
      const cB = rows.filter(r=>r.classe==='B').length;
      const cC = rows.filter(r=>r.classe==='C').length;
      const act = rows.filter(r=>r.statusSim==='Crítico'||r.statusSim==='Repor').length;
      const totalV = rows.reduce((a,r)=>a+r.valorAnual,0);
      document.getElementById('k-a').textContent = cA;
      document.getElementById('k-b').textContent = cB;
      document.getElementById('k-c').textContent = cC;
      document.getElementById('k-act').textContent = act;
      document.getElementById('k-val').textContent = 'Consumo anual: ' + fmtBRL(totalV);
      document.getElementById('row-count').textContent = rows.length + ' SKUs';
      renderPareto(rows);
      document.getElementById('tbody').innerHTML = rows.map(r => `<tr>
        <td><strong>${esc(r.sku)}</strong></td>
        <td>${esc(r.nome)}</td>
        <td>${esc(r.categoria)}</td>
        <td><span class="pill cls-${r.classe}">Classe ${r.classe}</span></td>
        <td class="num">${fmtBRL(r.valorAnual)}</td>
        <td class="num">${fmtNum(r.acum,1)}%</td>
        <td class="num">${fmtNum(r.esSim,1)}</td>
        <td class="num"><strong>${fmtNum(r.ppSim,1)}</strong></td>
        <td class="num">${fmtNum(r.estoque,1)}</td>
        <td class="num">${fmtNum(r.cob,0)} d</td>
        <td><span class="pill st-${esc(r.statusSim)}">${esc(r.statusSim)}</span></td>
      </tr>`).join('') || '<tr><td colspan="11" style="color:var(--muted);padding:14px">Nenhum item neste filtro.</td></tr>';
    }

    document.getElementById('btn-csv').addEventListener('click', () => {
      const rows = recalc();
      const head = ['SKU','Item','Categoria','Classe','Valor Anual','% Acumulado','Estoque Seguranca','Ponto Pedido','Estoque Atual','Cobertura (d)','Status'];
      const escCsv = v => { const s=String(v??''); return /[;"\n\r]/.test(s) ? '"'+s.replace(/"/g,'""')+'"' : s; };
      const lines = [head, ...rows.map(r => [r.sku,r.nome,r.categoria,r.classe,r.valorAnual.toFixed(2).replace('.',','),r.acum.toFixed(2).replace('.',','),r.esSim.toFixed(1).replace('.',','),r.ppSim.toFixed(1).replace('.',','),r.estoque.toFixed(1).replace('.',','),r.cob.toFixed(0),r.statusSim])];
      const blob = new Blob(['\uFEFF'+lines.map(l=>l.map(escCsv).join(';')).join('\r\n')],{type:'text/csv;charset=utf-8'});
      const a = document.createElement('a'); a.href = URL.createObjectURL(blob); a.download = 'curva-abc-simulada.csv'; a.click();
    });
    els.forEach(el => el.addEventListener('input', render));
    els.forEach(el => el.addEventListener('change', render));
    render();
  </script>
</body>
</html>
)HTML";
}

} // namespace abc
