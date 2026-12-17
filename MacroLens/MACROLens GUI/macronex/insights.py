"""
insights.py - "Run Analysis": a plain-English review of the data in three sections
(GDP, Inflation, Other Economic Analysis), for one year or for every year that has data.

It only READS the numbers that the checked formulas in calc.py return. A value that cannot be calculated is
reported as "not available" with the reason - it is never replaced by zero.
"""
from .models import (COMP_C, COMP_I, COMP_G, COMP_X, COMP_M, COMP_NAME, F_POP, F_UNEMP, F_GOVREV, F_GOVEXP, F_INTEREST)
from .result import Result, chart_lines
from .util import money, num


# ------------------------------------------------------------------------------------------------ wording
def growth_word(g):
    if g < 0:
        return "a contraction (the economy shrank)"
    if g < 2:
        return "weak growth"
    if g < 4:
        return "moderate growth"
    if g < 6:
        return "healthy growth"
    return "strong growth"


def inflation_word(p):
    if p < 0:
        return "deflation (prices fell)"
    if p < 5:
        return "low inflation"
    if p < 10:
        return "moderate inflation"
    if p < 15:
        return "high inflation"
    return "very high inflation"


def _o(v, suffix=""):
    return "N/A" if v is None else money(v) + suffix


def _short(name):
    return name.split(" (")[0]


def _avg(values):
    return sum(values) / len(values) if values else None


def _pair(items, key, highest=True):
    """(year, value) with the highest or lowest value; items = list of (year, value)."""
    good = [(y, v) for y, v in items if v is not None]
    if not good:
        return None
    return max(good, key=lambda t: t[1]) if highest else min(good, key=lambda t: t[1])


# ------------------------------------------------------------------------------------------------ small readers
def _shares(c, year):
    """% of GDP of C, I, G and net exports for a year, or None when the components are not all available."""
    gdp, _ = c.nominal_gdp(year)
    if gdp is None or gdp == 0:
        return None
    parts = [c.nominal_comp(year, k) for k in (COMP_C, COMP_I, COMP_G)]
    nx = c.net_exports(year)
    if any(p is None for p in parts) or nx is None:
        return None
    return [("Consumption", parts[0] / gdp * 100.0), ("Investment", parts[1] / gdp * 100.0),
            ("Government spending", parts[2] / gdp * 100.0), ("Net exports", nx / gdp * 100.0)]


def _budget(c, st, year):
    """(balance, expenditure basis text) or (None, reason)."""
    r = st.find(year)
    if r is None or not r.f[F_GOVREV].has:
        return None, "government revenue not entered"
    rev = r.f[F_GOVREV].v
    if r.f[F_GOVEXP].has:
        return rev - r.f[F_GOVEXP].v, "typed expenditure"
    g = c.nominal_comp(year, COMP_G)
    if g is None:
        return None, "government expenditure not available"
    return rev - g, "government spending (G) from GDP"


def _misery(c, st, year):
    r = st.find(year)
    if r is None or not r.f[F_UNEMP].has:
        return None
    infl = c.cpi_inflation(year)[0]
    if infl is None:
        infl = c.deflator_inflation(year)[0]
    if infl is None:
        return None
    return infl + r.f[F_UNEMP].v


# ================================================================================================ entry point
def run_analysis(ctx, year=0):
    """year = 0 -> every year with data."""
    st = ctx.store
    ys = ctx.need_any_data()
    if year:
        ctx.need_record(year)
        res = Result("Analysis - %d" % year, "GDP, inflation and other economic analysis", "Analysis_%d" % year)
        _one_year(ctx, res, year)
        ctx.history("Run analysis", "year %d" % year, "3 sections")
    else:
        res = Result("Analysis - All Years", "%d year(s): %d to %d" % (len(ys), ys[0], ys[-1]), "Analysis_AllYears")
        _all_years(ctx, res, ys)
        ctx.history("Run analysis", "all years", "%d years" % len(ys))
    res.note("Every figure comes from the data you entered. A figure shown as N/A could not be calculated because "
             "something it needs is missing - missing values are never treated as zero. Demo data is illustrative.")
    return res


# ================================================================================================ ONE YEAR
def _one_year(ctx, res, y):
    st, c = ctx.store, ctx.calc
    unit = st.scale_label
    r = st.find(y)
    gdp, why_gdp = c.nominal_gdp(y)
    rg, why_rg = c.gdp_growth(y, 1)
    ng, why_ng = c.gdp_growth(y, 0)
    pc, _ = c.per_capita(y, 0)

    # ---------------------------------------------------------------- 1. GDP
    res.heading("1. GDP ANALYSIS")
    res.stats([("Nominal GDP", _o(gdp), unit), ("Real GDP growth", _o(rg, " %"), "vs %d" % (y - 1)),
               ("Nominal GDP growth", _o(ng, " %"), "vs %d" % (y - 1)), ("GDP per capita", _o(pc), "Rs. per person")])
    notes = []
    if gdp is not None:
        notes.append(("normal", "Nominal GDP of %d is Rs. %s." % (y, money(gdp))))
    else:
        notes.append(("normal", "Nominal GDP of %d cannot be calculated yet: %s." % (y, why_gdp)))
    growth, kind = (rg, "Real") if rg is not None else (ng, "Nominal")
    if growth is not None:
        sty = "good" if growth >= 0 else "bad"
        notes.append((sty, "%s GDP growth is %s %% compared with %d - %s." % (kind, money(growth), y - 1, growth_word(growth))))
        pg = c.gdp_growth(y - 1, 1 if kind == "Real" else 0)[0]
        if pg is not None:
            diff = growth - pg
            notes.append(("normal", "Growth was %s %% in %d, so growth %s by %s percentage points." % (
                money(pg), y - 1, "speeded up" if diff > 0 else ("slowed down" if diff < 0 else "did not change"), money(abs(diff)))))
        if kind == "Nominal":
            notes.append(("normal", "(Real GDP growth is not available, so nominal growth is shown. Nominal growth also contains price "
                                    "changes: %s.)" % why_rg))
    else:
        notes.append(("normal", "Growth cannot be calculated: %s." % (why_rg or why_ng)))
    if rg is not None and ng is not None and ng > rg:
        notes.append(("normal", "Nominal growth (%s %%) is above real growth (%s %%): about %s points of the nominal rise is just higher prices." % (
            money(ng), money(rg), money(ng - rg))))
    sh = _shares(c, y)
    if sh is not None:
        rows = [[n, money(c.nominal_comp(y, k)) if k != -1 else money(c.net_exports(y)), money(p) + " %"]
                for (n, p), k in zip(sh, (COMP_C, COMP_I, COMP_G, -1))]
        rows.append(["GDP", money(gdp), "100.00 %"])
        res.table(["Component of GDP", "Amount (%s)" % unit, "% of GDP"], rows, "What GDP is made of", name="GDP components")
        ranked = sorted(sh, key=lambda t: -t[1])
        notes.append(("normal", "The biggest factor in GDP is %s at %s %% of GDP, followed by %s (%s %%)." % (
            ranked[0][0], money(ranked[0][1]), ranked[1][0], money(ranked[1][1]))))
        nx = dict(sh)["Net exports"]
        if nx < 0:
            notes.append(("bad", "Net exports are negative (%s %% of GDP): imports are bigger than exports, which reduces GDP." % money(nx)))
        else:
            notes.append(("good", "Net exports are positive (%s %% of GDP): exports are bigger than imports, which adds to GDP." % money(nx)))
        top_comp = {"Consumption": COMP_C, "Investment": COMP_I, "Government spending": COMP_G}.get(ranked[0][0])
        sector_list = list(r.nom_items[top_comp]) if top_comp is not None else []
        if sector_list:
            tot = c.nominal_comp(y, top_comp)
            best = max(sector_list, key=lambda e: e.value())
            if tot:
                notes.append(("normal", "Inside %s, the largest sector is %s (%s %% of it)." % (
                    ranked[0][0], best.sector, money(best.value() / tot * 100.0))))
    elif r.nom_mode == 1:
        notes.append(("normal", "GDP was entered as one full amount, so the factors (C, I, G, X, M) cannot be compared."))
    else:
        notes.append(("normal", "The factors of GDP cannot be compared yet: all five components (C, I, G, X, M) must be entered by sector. "
                                "A single component is never treated as 100 % of GDP."))
    if pc is not None:
        notes.append(("normal", "GDP per capita is Rs. %s per person (GDP divided by population)." % money(pc)))
    _emit(res, notes)

    # ---------------------------------------------------------------- 2. INFLATION
    res.heading("2. INFLATION ANALYSIS")
    ci, why_ci = c.cpi_inflation(y)
    di, why_di = c.deflator_inflation(y)
    cpi_now, _w, src = c.cpi_of_src(y)
    res.stats([("CPI inflation", _o(ci, " %"), "vs %d" % (y - 1)), ("Deflator inflation", _o(di, " %"), "vs %d" % (y - 1)),
               ("CPI index", _o(cpi_now), ""), ("GDP deflator", _o(c.deflator_of(y)[0]), "")])
    notes = []
    if ci is not None:
        notes.append(("bad" if ci >= 10 else "normal", "CPI inflation is %s %% - %s. Prices rose by that much compared with %d." % (
            money(ci), inflation_word(ci), y - 1)))
        prev = c.cpi_inflation(y - 1)[0]
        if prev is not None:
            d = ci - prev
            notes.append(("normal", "Inflation was %s %% in %d, so it %s by %s points." % (
                money(prev), y - 1, "rose" if d > 0 else ("fell" if d < 0 else "did not change"), money(abs(d)))))
        if ci > 0:
            notes.append(("normal", "What cost Rs. 100 in %d costs about Rs. %s in %d." % (y - 1, money(100.0 * (1 + ci / 100.0)), y)))
        else:
            notes.append(("normal", "Prices fell, so money bought more than the year before."))
    else:
        notes.append(("normal", "CPI inflation is not available: %s." % why_ci))
    if di is not None:
        notes.append(("normal", "GDP deflator inflation is %s %% - %s (it measures price changes across the whole economy)." % (
            money(di), inflation_word(di))))
        if ci is not None and abs(ci - di) >= 2:
            notes.append(("normal", "The two measures differ by %s points, because the CPI follows household shopping and the deflator "
                                    "follows everything produced." % money(abs(ci - di))))
    else:
        notes.append(("normal", "Deflator inflation is not available: %s." % why_di))
    if r.f[F_INTEREST].has and (ci is not None or di is not None):
        infl = ci if ci is not None else di
        real = ((1 + r.f[F_INTEREST].v / 100.0) / (1 + infl / 100.0) - 1) * 100.0
        notes.append(("good" if real >= 0 else "bad", "Nominal interest rate is %s %%, so the real interest rate is %s %% (%s)." % (
            money(r.f[F_INTEREST].v), money(real), "savers earn above inflation" if real >= 0 else "inflation is higher than the interest rate")))
    _emit(res, notes)

    # ---------------------------------------------------------------- 3. OTHER
    res.heading("3. OTHER ECONOMIC ANALYSIS")
    x, m = c.nominal_comp(y, COMP_X), c.nominal_comp(y, COMP_M)
    tb = None if x is None or m is None else x - m
    bb, bb_basis = _budget(c, st, y)
    sv, why_sv = c.national_saving(y)
    mis = _misery(c, st, y)
    res.stats([("Trade balance", _o(tb), unit), ("Budget balance", _o(bb), unit),
               ("Saving rate", _o(sv.rate if sv else None, " %"), "of GDP"), ("Misery index", _o(mis), "inflation + unemployment")])
    notes = []
    if tb is not None:
        notes.append(("good" if tb >= 0 else "bad", "Trade balance is Rs. %s: a trade %s%s." % (
            money(tb), "surplus" if tb >= 0 else "DEFICIT",
            "" if gdp in (None, 0) else " (%s %% of GDP)" % num(tb / gdp * 100.0))))
        if x and m:
            notes.append(("normal", "Imports are %s %% of exports." % money(m / x * 100.0)))
    else:
        notes.append(("normal", "Trade balance needs Exports and Imports entered by sector."))
    if bb is not None:
        notes.append(("good" if bb >= 0 else "bad", "Budget balance is Rs. %s: a budget %s (%s)." % (
            money(bb), "surplus" if bb >= 0 else "DEFICIT", bb_basis)))
    else:
        notes.append(("normal", "Budget balance is not available: %s." % bb_basis))
    if sv is not None:
        notes.append(("normal", "National saving is Rs. %s, a saving rate of %s %% of GDP (private %s, public %s)." % (
            money(sv.national_saving), money(sv.rate), money(sv.private_saving), money(sv.public_saving))))
        if sv.public_saving < 0:
            notes.append(("bad", "Public saving is negative: the government spends more than it collects in net taxes."))
    else:
        notes.append(("normal", "National saving is not available: needs %s." % why_sv))
    if gdp not in (None, 0) and x is not None and m is not None:
        inv = c.nominal_comp(y, COMP_I)
        gv = c.nominal_comp(y, COMP_G)
        line = "Trade openness (X + M) / GDP = %s %%" % money((x + m) / gdp * 100.0)
        if inv is not None:
            line += "; investment rate = %s %%" % money(inv / gdp * 100.0)
        if gv is not None:
            line += "; government size = %s %%" % money(gv / gdp * 100.0)
        notes.append(("normal", line + "."))
    if mis is not None:
        notes.append(("bad" if mis >= 15 else "normal", "Misery index (inflation + unemployment) is %s - %s." % (
            money(mis), "a heavy burden on households" if mis >= 15 else "a manageable level")))
    _emit(res, notes)


def _emit(res, notes):
    for style, text in notes:
        res.text("• " + text, style)


# ================================================================================================ ALL YEARS
def _all_years(ctx, res, ys):
    st, c = ctx.store, ctx.calc
    unit = st.scale_label

    # ---------------------------------------------------------------- 1. GDP
    res.heading("1. GDP ANALYSIS")
    rows, real_g, nom_g, gdps, pcs = [], [], [], [], []
    for y in ys:
        g = c.nominal_gdp(y)[0]
        rg, ng, pc = c.gdp_growth(y, 1)[0], c.gdp_growth(y, 0)[0], c.per_capita(y, 0)[0]
        sh = _shares(c, y)
        lead = max(sh, key=lambda t: t[1])[0] if sh else None
        rows.append([str(y), _o(g), _o(rg), _o(ng), _o(pc), lead or "N/A"])
        gdps.append((y, g))
        real_g.append((y, rg))
        nom_g.append((y, ng))
    res.table(["Year", "Nominal GDP", "Real growth %", "Nominal growth %", "Per capita", "Biggest factor"], rows,
              "GDP for every year (%s)" % unit, name="GDP all years")
    notes = []
    have = [(y, g) for y, g in gdps if g is not None]
    if len(have) >= 2:
        (y0, g0), (y1, g1) = have[0], have[-1]
        tot = (g1 - g0) / g0 * 100.0 if g0 else None
        if tot is not None:
            notes.append(("good" if tot >= 0 else "bad", "Nominal GDP went from %s (%d) to %s (%d): a change of %s %% over %d years." % (
                money(g0), y0, money(g1), y1, money(tot), y1 - y0)))
    elif len(have) == 1:
        notes.append(("normal", "Only one year has a calculated GDP (%d: Rs. %s)." % (have[0][0], money(have[0][1]))))
    else:
        notes.append(("normal", "No year has a complete GDP yet."))
    rgv = [v for _y, v in real_g if v is not None]
    use, lbl = (real_g, "real") if rgv else (nom_g, "nominal")
    vals = [v for _y, v in use if v is not None]
    if vals:
        notes.append(("normal", "Average %s GDP growth is %s %% over %d year(s) with a growth figure." % (lbl, money(_avg(vals)), len(vals))))
        hi, lo = _pair(use, 0, True), _pair(use, 0, False)
        notes.append(("good", "Best growth: %d (%s %%) - %s." % (hi[0], money(hi[1]), growth_word(hi[1]))))
        if lo[0] != hi[0]:
            notes.append(("bad" if lo[1] < 0 else "normal", "Weakest growth: %d (%s %%) - %s." % (lo[0], money(lo[1]), growth_word(lo[1]))))
        neg = [y for y, v in use if v is not None and v < 0]
        if neg:
            notes.append(("bad", "The economy contracted in: %s." % ", ".join(str(y) for y in neg)))
    else:
        notes.append(("normal", "Growth needs GDP in two consecutive years (and the same base year for real GDP)."))
    sums = {}
    for y in ys:
        sh = _shares(c, y)
        if sh:
            for n, p in sh:
                sums.setdefault(n, []).append(p)
    if sums:
        avg = sorted(((n, _avg(v)) for n, v in sums.items()), key=lambda t: -t[1])
        notes.append(("normal", "On average the biggest factor in GDP is %s (%s %% of GDP), then %s (%s %%)." % (
            avg[0][0], money(avg[0][1]), avg[1][0], money(avg[1][1]))))
        nxs = sums.get("Net exports", [])
        if nxs and _avg(nxs) < 0:
            notes.append(("bad", "Net exports are negative on average (%s %% of GDP): the country imports more than it exports." % money(_avg(nxs))))
        n_years = len(next(iter(sums.values())))
        notes.append(("normal", "Factor shares could be compared for %d of %d year(s); the rest need all five components entered by sector." % (
            n_years, len(ys))))
    else:
        notes.append(("normal", "The factors of GDP (C, I, G, X, M) cannot be compared: no year has all five components entered by sector."))
    _emit(res, notes)
    yy = [y for y, v in use if v is not None]
    if len(yy) >= 2:
        res.chart(chart_lines("GDP growth (%s)" % lbl, yy, [{"name": "%s growth %%" % lbl.capitalize(),
                                                            "values": [v for _y, v in use if v is not None], "forecast_from": None}], "%",
                              text="\n".join("%d  %s %%" % (y, money(v)) for y, v in use if v is not None)))

    # ---------------------------------------------------------------- 2. INFLATION
    res.heading("2. INFLATION ANALYSIS")
    cpi_l, def_l, rows = [], [], []
    for y in ys:
        ci, di = c.cpi_inflation(y)[0], c.deflator_inflation(y)[0]
        cpi_l.append((y, ci))
        def_l.append((y, di))
        rows.append([str(y), _o(ci), _o(di), inflation_word(ci) if ci is not None else (inflation_word(di) if di is not None else "N/A")])
    res.table(["Year", "CPI inflation %", "Deflator inflation %", "Level"], rows, "Inflation for every year", name="Inflation all years")
    notes = []
    series, lbl2 = (cpi_l, "CPI") if any(v is not None for _y, v in cpi_l) else (def_l, "GDP deflator")
    vals = [(y, v) for y, v in series if v is not None]
    if vals:
        a = _avg([v for _y, v in vals])
        notes.append(("normal", "Average %s inflation is %s %% (%s)." % (lbl2, money(a), inflation_word(a))))
        hi, lo = _pair(vals, 0, True), _pair(vals, 0, False)
        notes.append(("bad" if hi[1] >= 10 else "normal", "Highest inflation: %d (%s %%) - %s." % (hi[0], money(hi[1]), inflation_word(hi[1]))))
        if lo[0] != hi[0]:
            notes.append(("good", "Lowest inflation: %d (%s %%) - %s." % (lo[0], money(lo[1]), inflation_word(lo[1]))))
        high = [y for y, v in vals if v >= 10]
        if high:
            notes.append(("bad", "Inflation was 10 %% or more in %d year(s): %s." % (len(high), ", ".join(str(y) for y in high))))
        if len(vals) >= 2:
            (py, pv), (ly, lv) = vals[-2], vals[-1]
            notes.append(("normal", "Latest: %s %% in %d, which is %s than %s %% in %d." % (
                money(lv), ly, "higher" if lv > pv else ("lower" if lv < pv else "the same as"), money(pv), py)))
        if len(vals) >= 3:
            half = len(vals) // 2
            early, late = _avg([v for _y, v in vals[:half]]), _avg([v for _y, v in vals[half:]])
            notes.append(("normal", "Trend: average inflation in the later years (%s %%) is %s the earlier years (%s %%)." % (
                money(late), "above" if late > early else "below", money(early))))
        if len(vals) >= 2:
            res.chart(chart_lines("Inflation (%s)" % lbl2, [y for y, _v in vals], [{"name": "%s inflation %%" % lbl2,
                                                                                     "values": [v for _y, v in vals], "forecast_from": None}], "%",
                                  text="\n".join("%d  %s %%" % (y, money(v)) for y, v in vals)))
    else:
        notes.append(("normal", "No inflation figure can be calculated yet: it needs a CPI (or GDP deflator) for two consecutive years, "
                                "both of the same kind."))
    _emit(res, notes)

    # ---------------------------------------------------------------- 3. OTHER
    res.heading("3. OTHER ECONOMIC ANALYSIS")
    rows, tbs, bbs, svs, mis = [], [], [], [], []
    for y in ys:
        x, m = c.nominal_comp(y, COMP_X), c.nominal_comp(y, COMP_M)
        tb = None if x is None or m is None else x - m
        bb = _budget(c, st, y)[0]
        sv = c.national_saving(y)[0]
        ms = _misery(c, st, y)
        tbs.append((y, tb))
        bbs.append((y, bb))
        svs.append((y, sv.rate if sv else None))
        mis.append((y, ms))
        rows.append([str(y), _o(tb), _o(bb), _o(sv.rate if sv else None), _o(ms)])
    res.table(["Year", "Trade balance", "Budget balance", "Saving rate %", "Misery index"], rows,
              "Trade, budget, saving and misery index (%s)" % unit, name="Other analysis all years")
    notes = []
    t = [(y, v) for y, v in tbs if v is not None]
    if t:
        deficits = [y for y, v in t if v < 0]
        notes.append(("bad" if len(deficits) > len(t) / 2 else "normal", "Trade: %d of %d year(s) are in DEFICIT%s." % (
            len(deficits), len(t), " (" + ", ".join(str(y) for y in deficits) + ")" if deficits else "")))
        w = _pair(t, 0, False)
        notes.append(("normal", "The weakest trade balance is %s in %d." % (money(w[1]), w[0])))
    else:
        notes.append(("normal", "Trade balance needs Exports and Imports entered by sector."))
    b = [(y, v) for y, v in bbs if v is not None]
    if b:
        deficits = [y for y, v in b if v < 0]
        notes.append(("bad" if len(deficits) > len(b) / 2 else "normal", "Budget: %d of %d year(s) are in DEFICIT (the government spent more than it collected)." % (
            len(deficits), len(b))))
    else:
        notes.append(("normal", "Budget balance needs government revenue and expenditure."))
    s = [(y, v) for y, v in svs if v is not None]
    if s:
        hi, lo = _pair(s, 0, True), _pair(s, 0, False)
        notes.append(("normal", "Average national saving rate is %s %% of GDP. Highest: %d (%s %%). Lowest: %d (%s %%)." % (
            money(_avg([v for _y, v in s])), hi[0], money(hi[1]), lo[0], money(lo[1]))))
    else:
        notes.append(("normal", "National saving needs GDP by sector, tax revenue and transfers."))
    mi = [(y, v) for y, v in mis if v is not None]
    if mi:
        hi = _pair(mi, 0, True)
        notes.append(("bad" if hi[1] >= 15 else "normal", "Misery index (inflation + unemployment) was highest in %d at %s." % (hi[0], money(hi[1]))))
    _emit(res, notes)
