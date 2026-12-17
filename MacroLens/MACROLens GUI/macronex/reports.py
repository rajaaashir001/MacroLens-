"""reports.py - text reports (GDP, inflation, other analysis, year profile), history list and saving to files."""
import os

from .models import (NCOMP, COMP_NAME, COMP_C, COMP_I, COMP_G, COMP_X, COMP_M, F_POP, F_UNEMP, F_CPI, F_DEFL,
                     F_GOVREV, F_GOVEXP, N_ITEMS, NGROUPS, SRC_CUSTOM, SRC_PBS, src_name)
from .result import Result, Notice
from .util import money, num, pct_text, pad_r, pad_l, now_text, file_stamp, int_text

RW = 82

REPORT_NAMES = ["Nominal GDP Report", "Real GDP Report", "Nominal and Real GDP Report", "Inflation Report",
                "Other Analysis Report (trade, budget, saving)", "Economic Year Profile"]
REPORT_FILE_BASE = ["NominalGDP", "RealGDP", "NominalAndRealGDP", "Inflation", "OtherAnalysis", "YearProfile"]


class _Out:
    def __init__(self):
        self.parts = []

    def w(self, s=""):
        self.parts.append(s)

    def text(self):
        return "".join(self.parts)


def _title(out, store, title, year):
    out.w("=" * RW + "\n")
    out.w(" " * max(0, (RW - len(title)) // 2) + title + "\n")
    out.w("=" * RW + "\n")
    out.w("Country: Pakistan      Year: %d\n" % year)
    out.w("Generated: %s      Unit: %s\n" % (now_text(), store.scale_label))
    out.w("-" * RW + "\n")


def _section(out, name):
    out.w("\n%s\n%s\n" % (name, "-" * RW))


def _line(out, label, value, note=""):
    out.w("  " + pad_r(label, 34) + pad_l(value, 16))
    if note:
        out.w("   " + note)
    out.w("\n")


def _opt(v, suffix=""):
    return "N/A" if v is None else money(v) + suffix


# ------------------------------------------------------------------ GDP report
def _gdp_report(out, store, calc, year, mode):
    name = "NOMINAL GDP REPORT" if mode == 0 else "REAL GDP REPORT"
    _title(out, store, "MACROLENS - " + name, year)
    r = store.find(year)
    if r is None or store.mode_of(r, mode) == 0:
        out.w("\nNo data entered for this year.\n\n" + "=" * RW + "\n")
        return
    m = store.mode_of(r, mode)
    out.w("Entry mode: " + ("full amount" if m == 1 else "by sector"))
    if mode == 1:
        out.w("      Base year: " + (int_text(r.real_base) if r.real_base > 0 else "not stated"))
    out.w("\n")
    gdp, w = calc.gdp_of(r, mode)
    label = "Nominal" if mode == 0 else "Real"
    _section(out, "SUMMARY")
    _line(out, label + " GDP", _opt(gdp), "" if gdp is not None else "(%s)" % w)
    _line(out, "Population (millions)", money(r.f[F_POP].v) if r.f[F_POP].has else "N/A")
    _line(out, "GDP per capita", _opt(calc.per_capita(year, mode)[0]))
    growth, gwhy = calc.gdp_growth(year, mode)
    _line(out, "Growth over %d" % (year - 1), _opt(growth, " %"))
    _line(out, "GDP deflator", _opt(calc.deflator_of(year)[0]))

    if m == 2:
        _section(out, "COMPONENTS")
        out.w("  " + pad_r("Component", 30) + pad_l("Amount", 16) + pad_l("% of GDP", 14) + "\n")
        for c in range(NCOMP):
            t = calc.comp_total(r, mode, c)
            out.w("  " + pad_r(COMP_NAME[c], 30) + pad_l("N/A" if t is None else money(t), 16)
                  + pad_l(pct_text(t is not None and gdp is not None, t or 0, gdp or 0), 14) + "\n")
        x, mm = calc.comp_total(r, mode, COMP_X), calc.comp_total(r, mode, COMP_M)
        if x is not None and mm is not None:
            out.w("  " + pad_r("Net exports (X - M)", 30) + pad_l(money(x - mm), 16)
                  + pad_l(pct_text(gdp is not None, x - mm, gdp or 0), 14) + "\n")
        for c in range(NCOMP):
            _section(out, COMP_NAME[c] + " - sectors")
            lst = store.items(r, mode, c)
            if lst.size() == 0:
                zero = r.nom_zero[c] if mode == 0 else r.real_zero[c]
                out.w("  Marked as zero.\n" if zero else "  No data entered.\n")
                continue
            total = sum(e.value() for e in lst)
            out.w("  " + pad_r("Sector", 31) + pad_l("Price" if mode == 0 else "Base price", 11) + pad_l("Qty", 17)
                  + pad_l("Value", 17) + pad_l("% of comp.", 12) + "\n")
            for e in lst:
                out.w("  " + pad_r(e.sector, 31) + pad_l(money(e.price), 11) + pad_l(money(e.qty), 17)
                      + pad_l(money(e.value()), 17) + pad_l(pct_text(True, e.value(), total), 12) + "\n")
            out.w("  " + pad_r("Total", 59) + pad_l(money(total), 17) + pad_l("100.00 %", 12) + "\n")

    _section(out, "INTERPRETATION")
    said = False
    if m == 2 and gdp is not None and gdp != 0:
        big, big_val = -1, 0.0
        for c in range(3):
            t = calc.comp_total(r, mode, c)
            if t is not None and (big < 0 or t > big_val):
                big, big_val = c, t
        if big >= 0:
            out.w("  %s is the largest component at %s %% of GDP.\n" % (COMP_NAME[big], money(big_val / gdp * 100)))
            said = True
    if growth is not None:
        out.w("  GDP %s by %s %% compared with %d.\n" % ("grew" if growth >= 0 else "fell", money(abs(growth)), year - 1))
        said = True
    if not said:
        out.w("  Not enough data for an interpretation.\n")

    _section(out, "DATA NOTES")
    note = False
    if gdp is None:
        out.w("  %s GDP cannot be calculated: %s.\n" % (label, w))
        note = True
    if not r.f[F_POP].has:
        out.w("  Population not entered, so GDP per capita is N/A.\n")
        note = True
    if growth is None:
        out.w("  Growth is N/A (%s).\n" % gwhy)
        note = True
    if mode == 0 and store.mode_of(r, 1) == 0:
        out.w("  Real GDP not entered for this year.\n")
        note = True
    if mode == 1 and store.mode_of(r, 0) == 0:
        out.w("  Nominal GDP not entered for this year.\n")
        note = True
    if not note:
        out.w("  No missing data.\n")

    _section(out, "FORMULAS USED")
    out.w("  GDP = C + I + G + (X - M)\n  Value = Price x Quantity\n")
    if mode == 1:
        out.w("  Real GDP = sum (Quantity this year x Base-year price)\n")
    out.w("  GDP per capita = GDP / Population\n")
    out.w("  Growth % = (GDP this year - GDP last year) / GDP last year x 100\n")
    out.w("\n" + "=" * RW + "\n")


def _both_report(out, store, calc, year):
    _gdp_report(out, store, calc, year, 0)
    out.w("\n\n")
    _gdp_report(out, store, calc, year, 1)
    out.w("\n\n")
    _title(out, store, "MACROLENS - NOMINAL AND REAL GDP", year)
    _line(out, "Nominal GDP", _opt(calc.nominal_gdp(year)[0]))
    _line(out, "Real GDP", _opt(calc.real_gdp(year)[0]))
    _line(out, "GDP deflator", _opt(calc.deflator_of(year)[0]), "(nominal / real x 100)")
    _line(out, "Nominal growth", _opt(calc.gdp_growth(year, 0)[0], " %"))
    _line(out, "Real growth", _opt(calc.gdp_growth(year, 1)[0], " %"))
    out.w("=" * RW + "\n")


# ------------------------------------------------------------------ inflation report
def _inflation_report(out, store, calc, year):
    _title(out, store, "MACROLENS - INFLATION REPORT", year)
    r = store.find(year)
    if r is None:
        out.w("\nNo data entered for this year.\n\n" + "=" * RW + "\n")
        return
    _section(out, "CPI INFLATION")
    now, w, s_now = calc.cpi_of_src(year)
    _line(out, "CPI %d" % year, _opt(now), "(%s)" % src_name(s_now) if now is not None else "(%s)" % w)
    before, _w2, s_before = calc.cpi_of_src(year - 1)
    _line(out, "CPI %d" % (year - 1), _opt(before), "(%s)" % src_name(s_before) if before is not None else "")
    if now is not None and before is not None and s_now == s_before and before != 0:
        rate = (now - before) / before * 100.0
        out.w("  Inflation = ((%s - %s) / %s) x 100 = %s %%\n" % (money(now), money(before), money(before), money(rate)))
    elif now is not None and before is not None and s_now != s_before:
        out.w("  CPI inflation: N/A (the two CPIs are of different kinds)\n")
    else:
        out.w("  CPI inflation: N/A\n")

    _section(out, "GDP DEFLATOR INFLATION")
    d_now = calc.deflator_of(year)[0]
    _line(out, "Deflator %d" % year, _opt(d_now))
    d_before = calc.deflator_of(year - 1)[0]
    _line(out, "Deflator %d" % (year - 1), _opt(d_before))
    if d_now is not None and d_before is not None and d_before != 0:
        rate = (d_now - d_before) / d_before * 100.0
        out.w("  Inflation = ((%s - %s) / %s) x 100 = %s %%\n" % (money(d_now), money(d_before), money(d_before), money(rate)))
    else:
        out.w("  Deflator inflation: N/A\n")

    if now is not None and s_now == SRC_CUSTOM:
        _section(out, "CUSTOM LASPEYRES CALCULATION (base year %d)" % store.basket_base)
        out.w("  " + pad_r("Item", 18) + pad_l("Q0", 9) + pad_l("P0", 9) + pad_l("Pt", 9) + "\n")
        for b in store.basket:
            price = b.base_price
            if year != store.basket_base:
                p = calc.basket_price_of(r, b.name)
                price = p if p is not None else None
            out.w("  " + pad_r(b.name, 18) + pad_l(money(b.qty), 9) + pad_l(money(b.base_price), 9)
                  + pad_l("N/A" if price is None else money(price), 9) + "\n")
        out.w("  CPI = sum(Pt x Q0) / sum(P0 x Q0) x 100. Q0 is user-defined (not an official PBS quantity).\n")
    elif now is not None and s_now == SRC_PBS:
        res, _ = calc.cpi_pbs(r)
        if res is not None:
            _section(out, "PBS-WEIGHTED CALCULATION (base year %d)" % store.pbs_base_year)
            out.w("  Fixed official PBS 2015-16 national group weights. Items available: %d of %d, missing prices: %d, "
                  "groups with prices: %d of %d\n" % (res.used, N_ITEMS, res.missing, res.groups_used, NGROUPS))

    _section(out, "ALL YEARS (CPI inflation %)")
    count, hi_year, lo_year, hi, lo = 0, 0, 0, 0.0, 0.0
    for y in store.years():
        v, _ = calc.cpi_inflation(y)
        if v is None:
            continue
        count += 1
        out.w("  %d   %s %%\n" % (y, pad_l(money(v), 10)))
        if count == 1 or v > hi:
            hi, hi_year = v, y
        if count == 1 or v < lo:
            lo, lo_year = v, y
    if count == 0:
        out.w("  No CPI inflation values available.\n")
    else:
        out.w("  Highest: %d (%s %%)   Lowest: %d (%s %%)\n" % (hi_year, money(hi), lo_year, money(lo)))
    _section(out, "FORMULAS USED")
    out.w("  Inflation % = (Price index this year - last year) / last year x 100\n")
    out.w("  Deflator = Nominal GDP / Real GDP x 100\n")
    out.w("  PBS-weighted CPI = sum(Wg x group index) / sum(Wg)\n")
    out.w("  Custom Laspeyres CPI = sum(Pt x Q0) / sum(P0 x Q0) x 100\n")
    out.w("\n" + "=" * RW + "\n")


# ------------------------------------------------------------------ other analysis report
def _other_report(out, store, calc, year):
    _title(out, store, "MACROLENS - OTHER ANALYSIS REPORT", year)
    r = store.find(year)
    if r is None:
        out.w("\nNo data entered for this year.\n\n" + "=" * RW + "\n")
        return
    gdp, _ = calc.nominal_gdp(year)
    g_ok = gdp is not None
    x, m = calc.nominal_comp(year, COMP_X), calc.nominal_comp(year, COMP_M)
    _section(out, "TRADE BALANCE")
    if x is not None and m is not None:
        _line(out, "Exports", money(x))
        _line(out, "Imports", money(m))
        _line(out, "Trade balance (X - M)", money(x - m), "surplus" if x - m >= 0 else "deficit")
        _line(out, "% of GDP", pct_text(g_ok, x - m, gdp or 0))
    else:
        out.w("  N/A (needs GDP entered by sector)\n")

    _section(out, "BUDGET BALANCE")
    if r.f[F_GOVREV].has:
        rev = r.f[F_GOVREV].v
        exp, basis = None, ""
        if r.f[F_GOVEXP].has:
            exp, basis = r.f[F_GOVEXP].v, "typed total expenditure"
        else:
            g = calc.nominal_comp(year, COMP_G)
            if g is not None:
                exp, basis = g, "government purchases (G) from GDP"
        if exp is not None:
            _line(out, "Government revenue", money(rev))
            _line(out, "Government expenditure", money(exp), basis)
            _line(out, "Budget balance", money(rev - exp), "surplus" if rev - exp >= 0 else "deficit")
            _line(out, "% of GDP", pct_text(g_ok, rev - exp, gdp or 0))
        else:
            out.w("  N/A (expenditure not available)\n")
    else:
        out.w("  N/A (government revenue not entered)\n")

    _section(out, "CONSUMPTION")
    c = calc.nominal_comp(year, COMP_C)
    if c is not None:
        _line(out, "Consumption", money(c))
        _line(out, "% of GDP", pct_text(g_ok, c, gdp or 0))
    else:
        out.w("  N/A\n")

    _section(out, "NATIONAL SAVING")
    s, missing = calc.national_saving(year)
    if s is not None:
        _line(out, "Net taxes T", money(s.T))
        _line(out, "Private saving (Y - T - C)", money(s.private_saving))
        _line(out, "Public saving (T - G)", money(s.public_saving))
        _line(out, "National saving (Y - C - G)", money(s.national_saving))
        _line(out, "Saving rate", money(s.rate) + " %")
        out.w("  GDP is used as a proxy for national income.\n")
    else:
        out.w("  N/A. Missing: %s\n" % missing)

    _section(out, "RATIOS")
    inv, g = calc.nominal_comp(year, COMP_I), calc.nominal_comp(year, COMP_G)
    if g_ok and None not in (x, m, inv, g):
        _line(out, "Trade openness (X + M) / GDP", pct_text(True, x + m, gdp))
        _line(out, "Investment rate I / GDP", pct_text(True, inv, gdp))
        _line(out, "Government size G / GDP", pct_text(True, g, gdp))
    else:
        out.w("  N/A\n")
    out.w("\n" + "=" * RW + "\n")


# ------------------------------------------------------------------ year profile
def _profile_line(out, name, unit, v, status):
    out.w("  " + pad_r(name, 30) + pad_l("N/A" if v is None else money(v), 18) + "  " + pad_r(unit, 16)
          + (status if v is not None else "missing") + "\n")


def _profile_report(out, store, calc, year):
    _title(out, store, "MACROLENS - YEAR PROFILE", year)
    r = store.find(year)
    if r is None:
        out.w("\nNo data entered for this year.\n\n" + "=" * RW + "\n")
        return
    out.w("  " + pad_r("Indicator", 30) + pad_l("Value", 18) + "  " + pad_r("Unit", 16) + "Status\n")
    out.w("-" * RW + "\n")
    sc = store.scale_label
    _profile_line(out, "Nominal GDP", sc, calc.nominal_gdp(year)[0], "entered" if r.nom_mode == 1 else "calculated")
    _profile_line(out, "Real GDP", sc, calc.real_gdp(year)[0], "entered" if r.real_mode == 1 else "calculated")
    _profile_line(out, "Nominal GDP growth", "%", calc.gdp_growth(year, 0)[0], "calculated")
    _profile_line(out, "Real GDP growth", "%", calc.gdp_growth(year, 1)[0], "calculated")
    _profile_line(out, "GDP per capita (nominal)", "Rs. per person", calc.per_capita(year, 0)[0], "calculated")
    _profile_line(out, "CPI", "index", calc.cpi_of(year)[0], "entered" if r.f[F_CPI].has else "calculated")
    _profile_line(out, "CPI inflation", "%", calc.cpi_inflation(year)[0], "calculated")
    _profile_line(out, "GDP deflator", "index", calc.deflator_of(year)[0], "entered" if r.f[F_DEFL].has else "calculated")
    _profile_line(out, "Deflator inflation", "%", calc.deflator_inflation(year)[0], "calculated")
    for c in range(3):
        _profile_line(out, COMP_NAME[c], sc, calc.nominal_comp(year, c), "calculated")
    _profile_line(out, "Net exports (X - M)", sc, calc.net_exports(year), "calculated")
    s, _ = calc.national_saving(year)
    _profile_line(out, "Private saving", sc, s.private_saving if s else None, "calculated")
    _profile_line(out, "Public saving", sc, s.public_saving if s else None, "calculated")
    _profile_line(out, "National saving", sc, s.national_saving if s else None, "calculated")
    _profile_line(out, "Population", "millions", r.f[F_POP].v if r.f[F_POP].has else None, "entered")
    _profile_line(out, "Unemployment", "%", r.f[F_UNEMP].v if r.f[F_UNEMP].has else None, "entered")
    out.w("=" * RW + "\n")


# ------------------------------------------------------------------ public API
def _one(out, store, calc, kind, year):
    if kind == 0:
        _gdp_report(out, store, calc, year, 0)
    elif kind == 1:
        _gdp_report(out, store, calc, year, 1)
    elif kind == 2:
        _both_report(out, store, calc, year)
    elif kind == 3:
        _inflation_report(out, store, calc, year)
    elif kind == 4:
        _other_report(out, store, calc, year)
    else:
        _profile_report(out, store, calc, year)


def build_report(store, calc, kind, year):
    out = _Out()
    if year != 0:
        _one(out, store, calc, kind, year)
        return out.text()
    ys = store.years()
    if not ys:
        out.w("No data entered yet.\n")
    for y in ys:
        _one(out, store, calc, kind, y)
        out.w("\n\n")
    return out.text()


def report_result(store, calc, kind, year):
    if year != 0 and store.find(year) is None:
        raise Notice("No data entered for %d." % year)
    res = Result(REPORT_NAMES[kind], "Pakistan - " + ("All years" if year == 0 else str(year)),
                 file_base=REPORT_FILE_BASE[kind] + ("_AllYears" if year == 0 else "_%d" % year))
    res.pre(build_report(store, calc, kind, year).rstrip("\n"))
    return res


def history_result(store):
    lines = store.history.to_list()
    if not lines:
        raise Notice("No calculations logged yet.")
    rows = []
    for line in reversed(lines):
        p = line.split(" | ")
        if len(p) > 4:
            p = p[:3] + [" | ".join(p[3:])]
        p += [""] * (4 - len(p))
        rows.append(p)
    res = Result("Calculation History", "%d calculation(s), newest first" % len(rows), file_base="CalculationHistory",
                 save_as="csv")
    res.table(["Date and time", "Calculation", "Formula", "Result"], rows, align=["l", "l", "l", "l"], name="History")
    return res


def saved_reports_result(store):
    files = store.reports_index_list()
    if not files:
        raise Notice("No reports saved yet.")
    folder = store.reports_dir()
    res = Result("Saved Reports", "%d file(s)" % len(files), file_base="SavedReports", save_as="csv")
    res.table(["No.", "File", "Folder"], [[str(i + 1), f, folder] for i, f in enumerate(files)],
              align=["r", "l", "l"], name="Reports")
    return res


def save_result_file(store, result):
    csv = result.file_kind() == "csv"
    name = "%s_%s.%s" % (result.file_base, file_stamp(), "csv" if csv else "txt")
    path = os.path.join(store.reports_dir(), name)
    with open(path, "w", encoding="utf-8", newline="") as f:
        f.write(result.to_csv() if csv else result.to_text())
    store.reports_index_add(name)
    store.add_history("Report saved | " + name)
    result.saved_path = path
    return path
