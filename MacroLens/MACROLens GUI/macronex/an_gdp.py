"""an_gdp.py - Module 1: GDP Management (analysis screens). Every function returns a Result."""
from .algorithms import merge_sort, SortStats
from .calc import YearValue, low_to_high, top_k
from .context import Ctx
from .models import *            # noqa: F401,F403
from .models import (NCOMP, COMP_NAME, COMP_C, COMP_I, COMP_G, COMP_X, COMP_M, F_POP, F_DEFL, IND_NAME,
                     IND_NOM_GDP, IND_REAL_GDP, IND_NOM_GROWTH, IND_REAL_GROWTH, IND_PERCAPITA, IND_CPI_INFL,
                     IND_DEFL_INFL, IND_POP, IND_UNEMP, IND_INV_SHARE, IND_EXP_SHARE, IND_CONS_SHARE)
from .dynarray_helpers import to_dynamic
from .result import Result, Notice, chart_bars
from .util import money, num, pct_text


def opt(v, suffix=""):
    return "N/A" if v is None else money(v) + suffix


# ======================================================================================= year details
def year_details(ctx, res, year, with_table_title="GDP details"):
    """Adds the full detail of one year to a Result."""
    st, c = ctx.store, ctx.calc
    r = ctx.need_record(year)
    nom, w1 = c.nominal_gdp(year)
    real, w2 = c.real_gdp(year)
    defl, _ = c.deflator_of(year)
    gn, _ = c.gdp_growth(year, 0)
    gr, gr_why = c.gdp_growth(year, 1)
    pc, _ = c.per_capita(year, 0)
    res.stats([
        ("Nominal GDP", opt(nom), st.scale_label if nom is not None else w1),
        ("Real GDP", opt(real), ("base year %d" % r.real_base) if real is not None and r.real_base > 0
         else (w2 if real is None else "")),
        ("Real growth", opt(gr, " %"), "" if gr is not None else gr_why),
        ("GDP deflator", opt(defl), "")])
    res.kv([("Nominal GDP", opt(nom), st.scale_label if nom is not None else "(%s)" % w1),
            ("Real GDP", opt(real), ("(base year %d)" % r.real_base) if real is not None and r.real_base > 0
             else ("" if real is not None else "(%s)" % w2)),
            ("GDP deflator", opt(defl), ""),
            ("Nominal growth", opt(gn, " %"), ""),
            ("Real growth", opt(gr, " %"), "" if gr is not None else "(%s)" % gr_why),
            ("Population (millions)", money(r.f[F_POP].v) if r.f[F_POP].has else "N/A", ""),
            ("GDP per capita (nominal)", opt(pc), "")], with_table_title)
    rows = []
    for k in range(3):
        a = c.nominal_comp(year, k)
        rows.append([COMP_NAME[k], opt(a), pct_text(a is not None and nom is not None, a or 0, nom or 0)])
    nx = c.net_exports(year)
    rows.append(["Net exports (NX = X - M)", opt(nx), pct_text(nx is not None and nom is not None, nx or 0, nom or 0)])
    res.table(["Component", "Amount (%s)" % st.scale_label, "% of GDP"], rows, "Components of nominal GDP",
              name="Components")
    return r


# ======================================================================================= deflator
def gdp_deflator(ctx, year):
    year = ctx.need_year(year)
    r = ctx.store.find(year)
    res = Result("GDP Deflator", "Year %d" % year, "GDP_Deflator_%d" % year)
    if r is not None and r.f[F_DEFL].has:
        d = r.f[F_DEFL].v
        res.stats([("GDP deflator (typed in)", money(d), "year %d" % year)])
        res.text("This is the deflator you typed for %d. It is used instead of calculating one." % year)
        ctx.history("GDP deflator %d" % year, "typed value", money(d))
        return res
    n = ctx.ensure_gdp(year, 0)
    re = ctx.ensure_gdp(year, 1)
    if re <= 0:
        raise Notice("Real GDP is zero, so the deflator cannot be calculated.")
    d = n / re * 100.0
    r = ctx.store.find(year)
    res.stats([("GDP deflator", money(d), "base year " + (str(r.real_base) if r.real_base > 0 else "not stated")),
               ("Nominal GDP", money(n), ctx.store.scale_label), ("Real GDP", money(re), ctx.store.scale_label)])
    res.formula("GDP Deflator = (Nominal GDP / Real GDP) x 100\n"
                "             = (%s / %s) x 100 = %s" % (money(n), money(re), money(d)))
    if d > 100:
        res.text("Prices are %s %% above the base-year level." % money(d - 100))
    elif d < 100:
        res.text("Prices are %s %% below the base-year level." % money(100 - d))
    else:
        res.text("Prices are at the base-year level.")
    ctx.history("GDP deflator %d" % year, "nominal / real x 100", money(d))
    return res


# ======================================================================================= search
def _all_gdp_table(ctx, res):
    st, c = ctx.store, ctx.calc
    rows = []
    for y in st.years():
        gdp, _ = c.nominal_gdp(y)
        ok = gdp is not None
        row = [str(y), opt(gdp), opt(c.real_gdp(y)[0]), opt(c.deflator_of(y)[0])]
        for k in range(3):
            a = c.nominal_comp(y, k)
            row.append(pct_text(a is not None and ok, a or 0, gdp or 0))
        nx = c.net_exports(y)
        row.append(pct_text(nx is not None and ok, nx or 0, gdp or 0))
        row.append(opt(c.per_capita(y, 0)[0]))
        rows.append(row)
    res.table(["Year", "Nominal", "Real", "Deflator", "C %", "I %", "G %", "NX %", "Per capita"], rows,
              "All GDP values (%s)" % st.scale_label, name="All GDP")


def gdp_search(ctx, mode, year=None):
    """mode 0 = a specific year, 1 = the latest year, 2 = all years in a table."""
    st = ctx.store
    if mode == 2:
        ctx.need_any_data()
        res = Result("All GDP Values", "%d year(s) - %s" % (st.year_count(), st.scale_label), "GDP_All")
        _all_gdp_table(ctx, res)
        ctx.history("Search GDP", "all years table", "%d years" % st.year_count())
        return res
    if mode == 1:
        ys = ctx.need_any_data()
        year = ys[-1]
    else:
        year = ctx.need_year(year)
    res = Result("GDP Details", "Year %d" % year, "GDP_Details_%d" % year)
    year_details(ctx, res, year)
    ctx.history("Search GDP %d" % year, "lookup", "shown")
    return res


# ======================================================================================= per capita
def gdp_percapita(ctx, scope, year=None, basis=0):
    """scope 0 = one year, 1 = all years. basis 0 nominal, 1 real."""
    st, c = ctx.store, ctx.calc
    if scope == 1:
        ctx.need_any_data()
        rows = []
        for y in st.years():
            r = st.find(y)
            rows.append([str(y), money(r.f[F_POP].v) if r.f[F_POP].has else "N/A",
                         opt(c.per_capita(y, 0)[0]), opt(c.per_capita(y, 1)[0])])
        res = Result("GDP Per Capita by Year", "", "PerCapita_All")
        res.table(["Year", "Population (millions)", "Nominal per capita", "Real per capita"], rows,
                  "GDP per capita by year", name="Per capita")
        res.note("Per capita = GDP / (population x 1,000,000). The unit is Rs. per person.")
        return res
    year = ctx.need_year(year)
    g = ctx.ensure_gdp(year, basis)
    pop = ctx.ensure_field(year, F_POP)
    pc = g / (pop * 1e6)
    name = "nominal" if basis == 0 else "real"
    res = Result("GDP Per Capita (%s)" % name, "Year %d" % year, "PerCapita_%d_%s" % (year, name))
    res.stats([("GDP per capita", money(pc), "Rs. per person"),
               ("GDP", money(g), st.scale_label), ("Population", money(pop), "millions")])
    res.formula("GDP per capita = GDP / (Population x 1,000,000)\n               = %s / (%s million x 1,000,000) = Rs. %s" % (money(g), money(pop), money(pc)))
    res.note("Unit: Rs. per person (GDP in rupees divided by population; the population is typed in millions).")
    ctx.history("GDP per capita %d %s" % (year, name), "GDP / population", money(pc))
    return res


# ======================================================================================= growth
def gdp_growth(ctx, scope, year=None, basis=0):
    """scope 0 = one year, 1 = all years. basis 0 = real (recommended), 1 = nominal."""
    st, c = ctx.store, ctx.calc
    if scope == 1:
        ctx.need_any_data()
        rows, labels, vals = [], [], []
        best = worst = None
        for y in st.years():
            n, _ = c.gdp_growth(y, 0)
            re, _ = c.gdp_growth(y, 1)
            rows.append([str(y), opt(n), opt(re)])
            if re is not None:
                labels.append(y)
                vals.append(re)
                if best is None or re > best[1]:
                    best = (y, re)
                if worst is None or re < worst[1]:
                    worst = (y, re)
        res = Result("GDP Growth Rates", "All years", "GDP_Growth_All")
        if best:
            res.stats([("Highest real growth", money(best[1]) + " %", str(best[0])),
                       ("Lowest real growth", money(worst[1]) + " %", str(worst[0]))])
        res.table(["Year", "Nominal growth %", "Real growth %"], rows, "GDP growth rates", name="Growth")
        if vals:
            res.chart(chart_bars("Real GDP growth (%)", labels, vals, "%",
                                 text="\n".join("%s  %s %%" % (a, money(b)) for a, b in zip(labels, vals))))
        else:
            res.note("Real growth needs real GDP for two consecutive years with the same base year.")
        ctx.history("GDP growth", "all years", "%d years listed" % len(rows))
        return res
    year = ctx.need_year(year)
    mode = 1 if basis == 0 else 0
    now = ctx.ensure_gdp(year, mode)
    before = ctx.ensure_gdp(year - 1, mode)
    g, why = c.gdp_growth(year, mode)
    if g is None:
        raise Notice("Growth cannot be calculated: %s." % why)
    name = "real" if mode == 1 else "nominal"
    res = Result("GDP Growth Rate (%s)" % name, "Year %d vs %d" % (year, year - 1), "GDP_Growth_%d_%s" % (year, name))
    res.stats([("Growth rate", money(g) + " %", name + " GDP"), ("GDP %d" % year, money(now), st.scale_label),
               ("GDP %d" % (year - 1), money(before), st.scale_label)])
    res.formula("Growth = ((GDP %d - GDP %d) / GDP %d) x 100\n       = ((%s - %s) / %s) x 100 = %s %%"
                % (year, year - 1, year - 1, money(now), money(before), money(before), money(g)))
    if mode == 0:
        res.note("Nominal growth includes price changes. Real growth shows the change in output.")
    res.text("The economy %s by %s %% compared with %d." % ("grew" if g >= 0 else "shrank", money(abs(g)), year - 1),
             "good" if g >= 0 else "bad")
    ctx.history("GDP growth %d %s" % (year, name), "(GDPt - GDPt-1) / GDPt-1 x 100", money(g) + " %")
    return res


# ======================================================================================= contribution
def gdp_contribution(ctx, year):
    year = ctx.need_year(year)
    gdp = ctx.ensure_gdp(year, 0)
    r = ctx.ensure_components(year)
    st, c = ctx.store, ctx.calc
    if gdp == 0:
        raise Notice("GDP is zero, so shares cannot be calculated.")
    res = Result("GDP Component Contribution", "Year %d" % year, "GDP_Contribution_%d" % year)
    rows, labels, vals = [], [], []
    for k in range(3):
        a = c.nominal_comp(year, k)
        rows.append([COMP_NAME[k], opt(a), pct_text(a is not None, a or 0, gdp)])
        if a is not None:
            labels.append(COMP_NAME[k].split(" (")[0])
            vals.append(a / gdp * 100)
    nx = c.net_exports(year)
    rows.append(["Net exports (X - M)", opt(nx), pct_text(nx is not None, nx or 0, gdp)])
    if nx is not None:
        labels.append("Net exports")
        vals.append(nx / gdp * 100)
    res.stats([("Nominal GDP", money(gdp), st.scale_label)])
    res.table(["Component", "Amount (%s)" % st.scale_label, "% of GDP"], rows, "Contribution of each component",
              name="Contribution")
    res.chart(chart_bars("Share of GDP (%)", labels, vals, "%",
                         text="\n".join("%s  %s %%" % (a, money(b)) for a, b in zip(labels, vals))))
    if nx is not None and nx < 0:
        res.text("Net exports are negative: imports are larger than exports (a trade deficit).", "warn")
    for k in range(NCOMP):
        total = c.comp_total(r, 0, k)
        if total is None or total == 0:
            continue
        srows = [[e.sector, money(e.value()), pct_text(True, e.value(), total)] for e in r.nom_items[k]]
        res.table(["Sector", "Value", "% of component"], srows, "%s (total %s)" % (COMP_NAME[k], money(total)),
                  name="Sectors")
    ctx.history("GDP component contribution %d" % year, "component / GDP x 100", "shown")
    return res


# ======================================================================================= ranking (shared)
GDP_RANK_INDS = [IND_NOM_GDP, IND_REAL_GDP, IND_NOM_GROWTH, IND_REAL_GROWTH, IND_PERCAPITA]
INFL_RANK_INDS = [IND_CPI_INFL, IND_DEFL_INFL]


def ranking(ctx, title, inds, measure, order=1, k=0, which=0):
    """Rank the years by an indicator with the hand-written merge sort; optional Top-K with a min-heap.
    measure = position in inds. order 0 = lowest first, 1 = highest first. which 0 = K highest, 1 = K lowest."""
    c = ctx.calc
    ys = ctx.need_any_data()
    ind = inds[measure]
    allv = []
    skipped = 0
    for y in ys:
        v = c.indicator_value(ind, y)
        if v is None:
            skipped += 1
        else:
            allv.append(YearValue(y, v))
    if not allv:
        raise Notice("No year has this value yet (%s).\n\nEnter the missing data first." % IND_NAME[ind], "No values")
    arr = to_dynamic(allv)
    stats = SortStats()
    merge_sort(arr, low_to_high, stats)
    n = arr.size()
    res = Result(title, IND_NAME[ind], "Ranking_%s" % IND_NAME[ind].split(" ")[0])
    res.stats([("Lowest", money(arr[0].value), str(arr[0].year)), ("Highest", money(arr[n - 1].value), str(arr[n - 1].year)),
               ("Years ranked", str(n), "%d skipped (value missing)" % skipped if skipped else "")])
    rows = []
    for i in range(n):
        pos = i if order == 0 else n - 1 - i
        rows.append([str(i + 1), str(arr[pos].year), money(arr[pos].value)])
    res.table(["Rank", "Year", IND_NAME[ind]], rows,
              "Ranking of years (%s first)" % ("lowest" if order == 0 else "highest"), name="Ranking")
    res.chart(chart_bars(IND_NAME[ind] + " by year", [yv.year for yv in allv], [yv.value for yv in allv], "",
                         text=""))
    res.note("Sorted with the hand-written merge sort: %d comparisons for %d years (O(n log n))." % (stats.comparisons, n))
    if k and k > 0:
        k = min(k, n)
        best, comps = top_k(allv, k, which == 0)
        res.table(["#", "Year", IND_NAME[ind]], [[str(i + 1), str(b.year), money(b.value)] for i, b in enumerate(best)],
                  "%s %d years (min-heap, %d comparisons)" % ("Top" if which == 0 else "Bottom", k, comps),
                  name="Top-K")
    ctx.history("Ranking of years by " + IND_NAME[ind], "merge sort", "%d years ranked" % n)
    return res


def gdp_ranking(ctx, measure, order=1, k=0, which=0):
    return ranking(ctx, "GDP Max / Min and Ranking", GDP_RANK_INDS, measure, order, k, which)


# ======================================================================================= summary
def gdp_summary(ctx, year):
    year = ctx.need_year(year)
    st, c = ctx.store, ctx.calc
    ctx.need_record(year)
    res = Result("GDP Summary and Detailed Analysis", "Year %d" % year, "GDP_Summary_%d" % year)
    r = year_details(ctx, res, year)
    notes = []
    gdp, _ = c.nominal_gdp(year)
    if gdp is not None and r.nom_mode == 2:
        big = None
        for k in range(3):
            a = c.nominal_comp(year, k)
            if a is not None and (big is None or a > big[1]):
                big = (k, a)
        if big is not None and gdp != 0:
            notes.append("%s is the largest component at %s %% of GDP." % (COMP_NAME[big[0]], money(big[1] / gdp * 100)))
        nx = c.net_exports(year)
        if nx is not None:
            notes.append("Net exports are %s." % ("positive (trade surplus)" if nx >= 0 else "negative (trade deficit)"))
    g, _ = c.gdp_growth(year, 1)
    if g is not None:
        notes.append("Real GDP %s by %s %% compared with %d." % ("grew" if g >= 0 else "fell", money(abs(g)), year - 1))
    else:
        gn, _ = c.gdp_growth(year, 0)
        if gn is not None:
            notes.append("Nominal GDP %s by %s %% (real growth needs real GDP for both years with the same base year)."
                         % ("grew" if gn >= 0 else "fell", money(abs(gn))))
    d, _ = c.deflator_of(year)
    if d is not None:
        notes.append("The GDP deflator is %s, so prices are %s the base-year level." %
                     (money(d), "above" if d >= 100 else "below"))
    res.heading("Observations")
    if notes:
        for n in notes:
            res.text("- " + n)
    else:
        res.text("Not enough data yet. Enter more GDP data for this year.", "warn")
    ctx.history("GDP summary %d" % year, "detailed analysis", "shown")
    return res
