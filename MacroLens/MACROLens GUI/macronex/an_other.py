"""an_other.py - Module 3: Other Economic Analysis (trade, budget, consumption, saving, ratios, misery index)."""
from .an_gdp import opt
from .an_inflation import same_cpi_kind
from .models import COMP_C, COMP_I, COMP_G, COMP_X, COMP_M, F_GOVREV, F_GOVEXP, F_TAX, F_TRANS, F_UNEMP
from .result import Result, Notice, chart_bars
from .util import money, num, pct_text


# ======================================================================================= 1. trade balance
def trade_balance(ctx, scope, year=None):
    """scope 0 = one year, 1 = all years."""
    st, c = ctx.store, ctx.calc
    if scope == 1:
        ctx.need_any_data()
        rows, labels, vals = [], [], []
        for y in st.years():
            x, m = c.nominal_comp(y, COMP_X), c.nominal_comp(y, COMP_M)
            gdp, _ = c.nominal_gdp(y)
            ok = x is not None and m is not None
            rows.append([str(y), opt(x), opt(m), money(x - m) if ok else "N/A",
                         pct_text(ok and gdp is not None, (x or 0) - (m or 0), gdp or 0)])
            if ok:
                labels.append(y)
                vals.append(x - m)
        res = Result("Trade Balance - All Years", st.scale_label, "TradeBalance_All")
        res.table(["Year", "Exports", "Imports", "Trade balance", "% of GDP"], rows, "Trade balance (%s)" % st.scale_label,
                  name="Trade balance")
        if vals:
            res.chart(chart_bars("Trade balance (%s)" % st.scale_label, labels, vals, "",
                                 text="\n".join("%s  %s" % (a, money(b)) for a, b in zip(labels, vals))))
        else:
            res.note("No year has exports and imports entered by sector yet.")
        ctx.history("Trade balance", "all years", "%d years" % len(rows))
        return res
    year = ctx.need_year(year)
    ctx.ensure_components(year)
    x, m = c.nominal_comp(year, COMP_X), c.nominal_comp(year, COMP_M)
    gdp, _ = c.nominal_gdp(year)
    tb = x - m
    res = Result("Trade Balance", "Year %d" % year, "TradeBalance_%d" % year)
    res.stats([("Trade balance", money(tb), st.scale_label), ("Exports (X)", money(x), ""), ("Imports (M)", money(m), ""),
               ("Share of GDP", pct_text(True, tb, gdp), "")])
    res.formula("Trade balance = Exports - Imports = %s - %s = %s %s" % (money(x), money(m), money(tb), st.scale_label))
    if tb > 0:
        res.text("Trade SURPLUS: exports are larger than imports.", "good")
    elif tb < 0:
        res.text("Trade DEFICIT: imports are larger than exports.", "bad")
    else:
        res.text("Trade is balanced.")
    res.text("As a share of GDP: %s" % pct_text(True, tb, gdp))
    ctx.history("Trade balance %d" % year, "X - M", money(tb))
    return res


# ======================================================================================= 2. budget balance
def budget_balance(ctx, year):
    year = ctx.need_year(year)
    st, c = ctx.store, ctx.calc
    revenue = ctx.ensure_field(year, F_GOVREV)
    r = st.find(year)
    if r.f[F_GOVEXP].has:
        expenditure, basis = r.f[F_GOVEXP].v, "typed total government expenditure"
    else:
        g = c.nominal_comp(year, COMP_G)
        if g is None:
            k = ctx.ui.ask_choice("Government expenditure is not available for %d." % year,
                                  ["Type the total government expenditure",
                                   "Enter GDP by sector (uses Government Spending G)"], "Expenditure needed")
            if k == 0:
                v = ctx.ui.ask_number("Total government expenditure for %d" % year, 0, 1e15, True,
                                      title="Government expenditure")
                st.set_field(r, F_GOVEXP, v)
            else:
                ctx.ui.gdp_entry(0, year)
            r = st.find(year)
        if r.f[F_GOVEXP].has:
            expenditure, basis = r.f[F_GOVEXP].v, "typed total government expenditure"
        else:
            g = c.nominal_comp(year, COMP_G)
            if g is None:
                raise Notice("Government expenditure is still not available for %d." % year, "Data missing")
            expenditure, basis = g, "government purchases (G) from the GDP data"
    balance = revenue - expenditure
    gdp, _ = c.nominal_gdp(year)
    res = Result("Budget Balance", "Year %d" % year, "BudgetBalance_%d" % year)
    res.stats([("Budget balance", money(balance), st.scale_label), ("Revenue", money(revenue), ""),
               ("Expenditure", money(expenditure), ""),
               ("Share of GDP", pct_text(gdp is not None, balance, gdp or 0), "")])
    res.formula("Budget balance = Government revenue - Government expenditure\n               = %s - %s = %s"
                % (money(revenue), money(expenditure), money(balance)))
    res.text("Expenditure basis: %s." % basis)
    if balance > 0:
        res.text("Budget SURPLUS.", "good")
    elif balance < 0:
        res.text("Budget DEFICIT.", "bad")
    else:
        res.text("The budget is balanced.")
    if gdp is not None:
        res.text("As a share of GDP: %s" % pct_text(True, balance, gdp))
    ctx.history("Budget balance %d" % year, "revenue - expenditure", money(balance))
    return res


# ======================================================================================= 3. consumption
def consumption_analysis(ctx, scope, year=None):
    st, c = ctx.store, ctx.calc
    if scope == 1:
        ctx.need_any_data()
        rows, labels, vals = [], [], []
        for y in st.years():
            gdp, _ = c.nominal_gdp(y)
            cons = c.nominal_comp(y, COMP_C)
            ok = gdp is not None and cons is not None
            rows.append([str(y), opt(gdp), opt(cons), pct_text(ok, cons or 0, gdp or 0)])
            if ok and gdp != 0:
                labels.append(y)
                vals.append(cons / gdp * 100)
        res = Result("Consumption by Year", st.scale_label, "Consumption_All")
        res.table(["Year", "GDP", "Consumption", "C % of GDP"], rows, "Consumption by year (%s)" % st.scale_label,
                  name="Consumption")
        if vals:
            res.chart(chart_bars("Consumption as % of GDP", labels, vals, "%"))
        ctx.history("Consumption analysis", "all years", "%d years" % len(rows))
        return res
    year = ctx.need_year(year)
    r = ctx.ensure_components(year)
    gdp, _ = c.nominal_gdp(year)
    cons = c.nominal_comp(year, COMP_C)
    res = Result("Consumption Analysis", "Year %d" % year, "Consumption_%d" % year)
    res.stats([("Consumption % of GDP", pct_text(True, cons, gdp), ""), ("Total GDP", money(gdp), st.scale_label),
               ("Consumption", money(cons), st.scale_label)])
    rows = [[e.sector, money(e.value()), pct_text(True, e.value(), cons)] for e in r.nom_items[COMP_C]]
    if rows:
        res.table(["Item (sector)", "Value", "% of consumption"], rows, "Consumption by sector", name="Consumption sectors")
        res.chart(chart_bars("Share of consumption (%)", [e.sector for e in r.nom_items[COMP_C]],
                             [(e.value() / cons * 100 if cons else 0) for e in r.nom_items[COMP_C]], "%"))
    ctx.history("Consumption analysis %d" % year, "C / GDP", pct_text(True, cons, gdp))
    return res


# ======================================================================================= 4. national saving
def national_saving(ctx, year):
    year = ctx.need_year(year)
    st, c = ctx.store, ctx.calc
    ctx.ensure_field(year, F_TAX)
    ctx.ensure_field(year, F_TRANS)
    s, missing = c.national_saving(year)
    if s is None:
        r = st.find(year)
        if r is not None and r.nom_mode != 2:
            msg = "Consumption and government spending need GDP entered by sector.\n\nEnter it now?"
        else:
            msg = "Missing: %s\n\nComplete the GDP data now?" % missing
        if ctx.ui.ask_yes(msg, "Data missing"):
            ctx.ui.gdp_entry(0, year)
        s, missing = c.national_saving(year)
        if s is None:
            raise Notice("National saving cannot be calculated yet.\n\nMissing: %s" % missing, "Data missing")
    res = Result("National Saving Analysis", "Year %d (GDP is used as a proxy for national income Y)" % year,
                 "NationalSaving_%d" % year)
    res.stats([("National saving", money(s.national_saving), st.scale_label), ("Saving rate", money(s.rate) + " %", "of GDP"),
               ("Private saving", money(s.private_saving), ""), ("Public saving", money(s.public_saving), "")])
    res.formula("Net taxes T       = %s - %s = %s\n"
                "Private saving    = Y - T - C = %s - %s - %s = %s\n"
                "Public saving     = T - G     = %s - %s = %s\n"
                "National saving   = Y - C - G = %s - %s - %s = %s\n"
                "Saving rate       = National saving / GDP x 100 = %s %%"
                % (money(s.tax), money(s.transfers), money(s.T),
                   money(s.Y), money(s.T), money(s.C), money(s.private_saving),
                   money(s.T), money(s.G), money(s.public_saving),
                   money(s.Y), money(s.C), money(s.G), money(s.national_saving), money(s.rate)))
    if s.public_saving < 0:
        res.text("Public saving is negative: the government is spending more than it collects in net taxes.", "bad")
    ctx.history("National saving %d" % year, "Y - C - G", "%s (rate %s %%)" % (money(s.national_saving), money(s.rate)))
    return res


# ======================================================================================= 5. ratios
def economic_ratios(ctx, year):
    year = ctx.need_year(year)
    c = ctx.calc
    ctx.ensure_components(year)
    gdp, _ = c.nominal_gdp(year)
    x, m = c.nominal_comp(year, COMP_X), c.nominal_comp(year, COMP_M)
    inv, g = c.nominal_comp(year, COMP_I), c.nominal_comp(year, COMP_G)
    res = Result("Economic Ratios", "Year %d (GDP = %s)" % (year, money(gdp)), "Ratios_%d" % year)
    res.stats([("Trade openness", pct_text(True, x + m, gdp), "(X + M) / GDP"),
               ("Investment rate", pct_text(True, inv, gdp), "I / GDP"),
               ("Government size", pct_text(True, g, gdp), "G / GDP")])
    res.formula("Trade openness  = (X + M) / GDP x 100 = %s\n"
                "Investment rate = I / GDP x 100       = %s\n"
                "Government size = G / GDP x 100       = %s"
                % (pct_text(True, x + m, gdp), pct_text(True, inv, gdp), pct_text(True, g, gdp)))
    ctx.history("Economic ratios %d" % year, "openness / investment / government size", "shown")
    return res


# ======================================================================================= 6. misery index
def misery_index(ctx, year, method):
    """method 0 = inflation from CPI, 1 = inflation from the GDP deflator."""
    year = ctx.need_year(year)
    if method == 0:
        now, _ = ctx.ensure_cpi(year)
        before, _ = ctx.ensure_cpi(year - 1)
        same_cpi_kind(ctx, year, year - 1)
    else:
        now = ctx.ensure_deflator(year)
        before = ctx.ensure_deflator(year - 1)
    if before == 0:
        raise Notice("The previous value is zero, so inflation cannot be calculated.")
    infl = (now - before) / before * 100.0
    unemp = ctx.ensure_field(year, F_UNEMP)
    res = Result("Misery Index", "Year %d" % year, "MiseryIndex_%d" % year)
    res.stats([("Misery index", money(infl + unemp), "inflation + unemployment"),
               ("Inflation", money(infl) + " %", "CPI" if method == 0 else "GDP deflator"),
               ("Unemployment", money(unemp) + " %", "")])
    res.formula("Misery index = inflation + unemployment = %s + %s = %s" % (money(infl), money(unemp), money(infl + unemp)))
    res.note("A higher value means more economic hardship for households.")
    ctx.history("Misery index %d" % year, "inflation + unemployment", money(infl + unemp))
    return res
