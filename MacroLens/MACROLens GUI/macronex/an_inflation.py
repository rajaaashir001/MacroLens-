"""an_inflation.py - Module 2: Inflation (deflator method, CPI method, purchasing power, interest rates, CPI views)."""
from .an_gdp import ranking, INFL_RANK_INDS, opt
from .models import (F_CPI, F_INTEREST, N_ITEMS, NGROUPS, GROUP_NAME, NATIONAL_GROUP_WEIGHT, PBS_ITEMS, SRC_NONE,
                     group_weight_total, src_name)
from .result import Result, Notice, chart_lines, chart_bars
from .util import num, pct_text


def inflation_meaning(rate):
    if rate > 0:
        return "Prices rose by %s %% compared with the previous year." % num(rate)
    if rate < 0:
        return "Prices fell by %s %% (deflation)." % num(-rate)
    return "Prices did not change."


def same_cpi_kind(ctx, y1, y2):
    """Raises a Notice when two years hold different kinds of CPI (they are never mixed)."""
    _, _, s1 = ctx.calc.cpi_of_src(y1)
    _, _, s2 = ctx.calc.cpi_of_src(y2)
    if s1 != s2:
        raise Notice("CPI %d is a %s but CPI %d is a %s.\n\nDifferent kinds of CPI are never mixed, so this cannot be "
                     "calculated." % (y1, src_name(s1), y2, src_name(s2)), "Different kinds of CPI")


# ======================================================================================= 1. calculate
def calculate_inflation(ctx, year, method):
    """method 0 = by GDP deflator, 1 = by CPI."""
    year = ctx.need_year(year)
    if method == 0:
        now = ctx.ensure_deflator(year)
        before = ctx.ensure_deflator(year - 1)
        name = "Deflator"
    else:
        now, _ = ctx.ensure_cpi(year)
        before, _ = ctx.ensure_cpi(year - 1)
        same_cpi_kind(ctx, year, year - 1)
        name = "CPI"
    if before == 0:
        raise Notice("The previous value is zero, so inflation cannot be calculated.")
    rate = (now - before) / before * 100.0
    res = Result("Inflation (%s method)" % ("GDP deflator" if method == 0 else "CPI"), "Year %d vs %d" % (year, year - 1),
                 "Inflation_%d_%s" % (year, name))
    res.stats([("Inflation rate", num(rate) + " %", "%d vs %d" % (year, year - 1)),
               ("%s %d" % (name, year), num(now), ""), ("%s %d" % (name, year - 1), num(before), "")])
    res.formula("Inflation = (({n} {y} - {n} {p}) / {n} {p}) x 100\n          = (({a} - {b}) / {b}) x 100 = {r} %".format(
        n=name, y=year, p=year - 1, a=num(now), b=num(before), r=num(rate)))
    res.text(inflation_meaning(rate), "bad" if rate > 0 else "good")
    ctx.history("%s inflation %d" % (name, year), "(Pt - Pt-1) / Pt-1 x 100", num(rate) + " %")
    return res


# ======================================================================================= 2. history
def annual_history(ctx):
    st, c = ctx.store, ctx.calc
    ctx.need_any_data()
    rows, ys, ci, di = [], [], [], []
    for y in st.years():
        cpi, _ = c.cpi_of(y)
        a, _ = c.cpi_inflation(y)
        d, _ = c.deflator_of(y)
        b, _ = c.deflator_inflation(y)
        rows.append([str(y), opt(cpi), opt(a), opt(d), opt(b)])
        ys.append(y)
        ci.append(a)
        di.append(b)
    res = Result("Annual Inflation History", "", "InflationHistory")
    res.table(["Year", "CPI", "CPI inflation %", "Deflator", "Deflator inflation %"], rows, "Annual inflation history",
              name="Inflation history")
    if any(v is not None for v in ci) or any(v is not None for v in di):
        res.chart(chart_lines("Inflation (%)", ys, [{"name": "CPI inflation", "values": ci},
                                                     {"name": "Deflator inflation", "values": di}], "%"))
    ctx.history("Annual inflation history", "table", "%d years" % len(rows))
    return res


# ======================================================================================= 3. compare
def compare_inflation(ctx, method, years):
    """method 0 = CPI inflation, 1 = deflator inflation. years = list of 2..10 years."""
    c = ctx.calc
    if len(years) < 2:
        raise Notice("Enter at least two years, for example: 2019, 2020, 2021", "Years needed")
    if len(years) > 10:
        raise Notice("Compare at most 10 years at a time.", "Too many years")
    rows, labels, vals = [], [], []
    prev = None
    for y in years:
        v, _ = c.cpi_inflation(y) if method == 0 else c.deflator_inflation(y)
        change = "-"
        if v is not None and prev is not None:
            change = num(v - prev) + " points"
        rows.append([str(y), opt(v), change])
        if v is not None:
            prev = v
            labels.append(y)
            vals.append(v)
    res = Result("Inflation Comparison (%s)" % ("CPI" if method == 0 else "GDP deflator"),
                 ", ".join(str(y) for y in years), "InflationCompare")
    res.table(["Year", "Inflation %", "Change from previous row"], rows, "Inflation comparison", name="Compare")
    if vals:
        res.chart(chart_bars("Inflation (%)", labels, vals, "%"))
    else:
        res.note("None of these years has an inflation value yet (it needs data for the year and the year before).")
    ctx.history("Inflation comparison", "years side by side", "%d years" % len(years))
    return res


# ======================================================================================= 4. ranking
def inflation_ranking(ctx, measure, order=1, k=0, which=0):
    return ranking(ctx, "Inflation Max / Min and Ranking", INFL_RANK_INDS, measure, order, k, which)


# ======================================================================================= 5. purchasing power
def purchasing_power(ctx, amount, year_a, year_b):
    if amount is None or amount <= 0:
        raise Notice("The amount must be greater than 0.", "Amount needed")
    a, b = ctx.need_year(year_a), ctx.need_year(year_b)
    cpi_a, _ = ctx.ensure_cpi(a)
    cpi_b, _ = ctx.ensure_cpi(b)
    same_cpi_kind(ctx, a, b)
    value_b = amount * cpi_b / cpi_a
    change = (cpi_a / cpi_b - 1.0) * 100.0
    res = Result("Purchasing Power", "Rs. %s of %d compared with %d" % (num(amount), a, b), "PurchasingPower_%d_%d" % (a, b))
    res.stats([("Same buying power in %d" % b, "Rs. " + num(value_b), "for Rs. %s in %d" % (num(amount), a)),
               ("CPI %d" % a, num(cpi_a), ""), ("CPI %d" % b, num(cpi_b), "")])
    res.formula("Value in year B = Amount x (CPI B / CPI A)\n                = %s x (%s / %s) = %s"
                % (num(amount), num(cpi_b), num(cpi_a), num(value_b)))
    res.text("Rs. %s in %d has the same buying power as Rs. %s in %d." % (num(amount), a, num(value_b), b))
    if change < 0:
        res.text("Rs. %s from %d buys %s %% LESS in %d." % (num(amount), a, num(-change), b), "bad")
    elif change > 0:
        res.text("Rs. %s from %d buys %s %% MORE in %d." % (num(amount), a, num(change), b), "good")
    else:
        res.text("The buying power is the same.")
    ctx.history("Purchasing power %d to %d" % (a, b), "amount x CPIb / CPIa", num(value_b))
    return res


# ======================================================================================= 6. summary
def inflation_summary(ctx, method):
    c = ctx.calc
    ys = ctx.need_any_data()
    pts = []
    for y in ys:
        v, _ = c.cpi_inflation(y) if method == 0 else c.deflator_inflation(y)
        if v is not None:
            pts.append((y, v))
    if not pts:
        raise Notice("No inflation values can be calculated yet.\n\nEnter CPI or GDP data for consecutive years.", "No values")
    total = sum(v for _, v in pts)
    lo = min(pts, key=lambda p: p[1])
    hi = max(pts, key=lambda p: p[1])
    last = pts[-1]
    res = Result("Inflation Summary and Analysis", "CPI inflation" if method == 0 else "GDP deflator inflation",
                 "InflationSummary")
    res.stats([("Average inflation", num(total / len(pts)) + " %", "%d years" % len(pts)),
               ("Lowest", num(lo[1]) + " %", str(lo[0])), ("Highest", num(hi[1]) + " %", str(hi[0])),
               ("Latest", num(last[1]) + " %", str(last[0]))])
    if len(pts) >= 2:
        prev = pts[-2]
        word = "rose" if last[1] > prev[1] else ("fell" if last[1] < prev[1] else "stayed the same")
        res.text("Trend: inflation %s from %s %% (%d) to %s %% (%d)." % (word, num(prev[1]), prev[0], num(last[1]), last[0]))
    res.chart(chart_lines("Inflation (%)", [p[0] for p in pts], [{"name": "Inflation", "values": [p[1] for p in pts]}], "%"))
    ctx.history("Inflation summary", "average / min / max", "%d years" % len(pts))
    return res


# ======================================================================================= 7. interest rates
def _inflation_for_rate(ctx, source, year, typed):
    """Returns (inflation %, year used or 0)."""
    c = ctx.calc
    if source == 1:
        if typed is None:
            raise Notice("Type the inflation rate (%).", "Inflation needed")
        return typed, 0
    year = ctx.need_year(year)
    v, why = c.cpi_inflation(year)
    if v is None:
        if not ctx.ui.ask_yes("CPI inflation for %d is not available (%s).\n\nAdd the missing CPI now?" % (year, why),
                              "CPI inflation needed"):
            raise Notice("CPI inflation for %d is not available. Choose 'Type the inflation rate' instead, or add "
                         "the CPI values first." % year, "Inflation needed")
        ctx.ensure_cpi(year)
        ctx.ensure_cpi(year - 1)
        same_cpi_kind(ctx, year, year - 1)
        v, why = c.cpi_inflation(year)
        if v is None:
            raise Notice("CPI inflation is still not available (%s)." % why)
    return v, year


def interest_rate(ctx, kind, rate, source=1, year=None, inflation=None, save=False):
    """kind 0 = real rate from nominal; kind 1 = nominal rate from real. source 0 = CPI inflation of a year, 1 = typed."""
    if rate is None:
        raise Notice("Enter the interest rate (%).", "Rate needed")
    for name, x in (("Interest rate", rate), ("Inflation", inflation)):
        if x is not None and not (-99.99 <= x <= 10000):
            raise Notice("%s must be between -99.99 and 10000 percent." % name, "Value out of range")
    infl, used_year = _inflation_for_rate(ctx, source, year, inflation)
    if not (-99.99 <= infl <= 10000):
        raise Notice("Inflation must be between -99.99 and 10000 percent.", "Value out of range")
    d = infl / 100.0
    if kind == 0:
        nom = rate / 100.0
        real = (1 + nom) / (1 + d) - 1
        res = Result("Real Interest Rate", "Fisher relation", "InterestRate_Real")
        res.stats([("Real interest rate", num(real * 100) + " %", ""), ("Nominal rate", num(rate) + " %", ""),
                   ("Inflation", num(infl) + " %", ("CPI inflation %d" % used_year) if used_year else "typed")])
        res.formula("Real = (1 + Nominal) / (1 + Inflation) - 1\n     = (1 + %s) / (1 + %s) - 1 = %s"
                    % (num(nom, 4), num(d, 4), num(real, 4)))
        if real < 0:
            res.text("The real rate is negative: inflation is eroding the return.", "bad")
        if save and used_year:
            ctx.store.set_field(ctx.store.get_or_create(used_year), F_INTEREST, rate)
            res.note("The nominal rate was saved for %d." % used_year)
        ctx.history("Real interest rate", "(1+Nominal)/(1+Inflation)-1", num(real * 100) + " %")
    else:
        real = rate / 100.0
        nom = (1 + real) * (1 + d) - 1
        res = Result("Nominal Interest Rate", "Fisher relation", "InterestRate_Nominal")
        res.stats([("Nominal interest rate", num(nom * 100) + " %", ""), ("Real rate", num(rate) + " %", ""),
                   ("Inflation", num(infl) + " %", ("CPI inflation %d" % used_year) if used_year else "typed")])
        res.formula("Nominal = (1 + Real) x (1 + Inflation) - 1\n        = (1 + %s) x (1 + %s) - 1 = %s"
                    % (num(real, 4), num(d, 4), num(nom, 4)))
        if save and used_year:
            ctx.store.set_field(ctx.store.get_or_create(used_year), F_INTEREST, nom * 100)
            res.note("The nominal rate was saved for %d." % used_year)
        ctx.history("Nominal interest rate", "(1+Real)(1+Inflation)-1", num(nom * 100) + " %")
    return res


# ======================================================================================= CPI views
def cpi_overview(ctx, year_a=None, year_b=None):
    """Table of all stored CPI values; with two years it also compares them (same kind only)."""
    st, c = ctx.store, ctx.calc
    ctx.need_any_data()
    rows = []
    for y in st.years():
        v, _, src = c.cpi_of_src(y)
        f, _ = c.cpi_inflation(y)
        rows.append([str(y), opt(v), src_name(src) if v is not None else "-", opt(f)])
    res = Result("Stored CPI Values", "", "CPI_Overview")
    res.table(["Year", "CPI", "Kind of CPI", "Inflation %"], rows, "Stored CPI values", name="CPI")
    if year_a and year_b:
        ca, w1, sa = c.cpi_of_src(year_a)
        cb, w2, sb = c.cpi_of_src(year_b)
        if ca is None:
            res.text("CPI %d: N/A (%s)" % (year_a, w1), "warn")
        elif cb is None:
            res.text("CPI %d: N/A (%s)" % (year_b, w2), "warn")
        elif sa != sb:
            res.text("CPI %d is a %s and CPI %d is a %s. Different kinds of CPI are not compared."
                     % (year_a, src_name(sa), year_b, src_name(sb)), "warn")
        else:
            infl = (cb - ca) / ca * 100.0
            res.heading("Comparison %d to %d" % (year_a, year_b))
            res.formula("Inflation = (CPI %d - CPI %d) / CPI %d x 100\n          = (%s - %s) / %s x 100 = %s %%   [%s]"
                        % (year_b, year_a, year_a, num(cb), num(ca), num(ca), num(infl), src_name(sa)))
    return res


def pbs_result(ctx, year):
    """The PBS-weighted CPI calculation of a year, group by group."""
    st, c = ctx.store, ctx.calc
    r = ctx.need_record(year)
    pr, why = c.cpi_pbs(r)
    if pr is None:
        raise Notice("PBS-weighted CPI for %d: N/A - %s." % (year, why), "CPI not available")
    res = Result("PBS-Weighted CPI", "Year %d" % year, "CPI_PBS_%d" % year)
    res.stats([("PBS-weighted CPI", num(pr.cpi), "base year %d = 100" % st.pbs_base_year),
               ("Items used", "%d of %d" % (pr.used, N_ITEMS), "%d missing (left out, never zero)" % pr.missing
                if year != st.pbs_base_year else "base year"),
               ("Weight coverage", num(pr.weight_used / group_weight_total() * 100.0) + " %",
                "%d of %d groups" % (pr.groups_used, NGROUPS))])
    if year == st.pbs_base_year:
        res.text("The CPI of the base year is 100 by definition.")
    else:
        rows = []
        for g in range(NGROUPS):
            index, used, missing = c.pbs_group_index(r, g)
            rows.append([GROUP_NAME[g], num(NATIONAL_GROUP_WEIGHT[g]), "%d/%d" % (used, used + missing),
                         opt(index), num(NATIONAL_GROUP_WEIGHT[g] * index / pr.weight_used) if index is not None else "N/A"])
        res.table(["Group", "Weight", "Items", "Index", "Contribution"], rows, "Groups", align=["l", "r", "r", "r", "r"],
                  name="PBS groups")
        res.formula("Group index = average of its item price relatives (Pit / Pi0 x 100)\n"
                    "CPI = sum(Wg x group index) / sum(Wg)   over the groups that have prices")
    prev = st.find(year - 1)
    pp = c.cpi_pbs(prev)[0] if prev is not None else None
    if pp is not None and pr.cpi is not None and pp.cpi != 0:
        rate = (pr.cpi - pp.cpi) / pp.cpi * 100.0
        res.text("Inflation %d -> %d = (%s - %s) / %s x 100 = %s %%" % (year - 1, year, num(pr.cpi), num(pp.cpi), num(pp.cpi),
                                                                       num(rate)), "bad" if rate > 0 else "good")
    else:
        res.note("Inflation %d -> %d = N/A (a PBS-weighted CPI for %d is not available)." % (year - 1, year, year - 1))
    ctx.history("PBS-weighted CPI %d" % year, "sum(Wg x group index)/sum(Wg)", num(pr.cpi))
    return res


def custom_result(ctx, year):
    """The custom Laspeyres CPI calculation of a year, item by item."""
    st, c = ctx.store, ctx.calc
    r = ctx.need_record(year)
    rows, sum_base, sum_now, missing = [], 0.0, 0.0, 0
    for b in st.basket:
        if year == st.basket_base:
            pt = b.base_price
        else:
            pt = c.basket_price_of(r, b.name)
        full = pt is not None and b.qty > 0
        rows.append([b.name, b.unit or "-", opt(b.qty if b.qty > 0 else None), num(b.base_price), opt(pt),
                     num(b.base_price * b.qty) if b.qty > 0 else "N/A", num(pt * b.qty) if full else "N/A"])
        if full:
            sum_base += b.base_price * b.qty
            sum_now += pt * b.qty
        else:
            missing += 1
    cpi, why = c.cpi_custom(r)
    if cpi is None:
        raise Notice("Custom CPI for %d: N/A - %s.\n\nNo CPI is calculated from incomplete data." % (year, why),
                     "CPI not available")
    res = Result("Custom Laspeyres CPI", "Year %d (base year %d)" % (year, st.basket_base), "CPI_Custom_%d" % year)
    res.stats([("Custom CPI", num(cpi), "base year = 100"), ("Sum(P0 x Q0)", num(sum_base), ""),
               ("Sum(Pt x Q0)", num(sum_now), "")])
    res.table(["Item", "Unit", "Q0", "P0", "Pt", "P0 x Q0", "Pt x Q0"], rows, "Basket", name="Basket",
              align=["l", "l", "r", "r", "r", "r", "r"])
    res.formula("CPI = Sum(Pt x Q0) / Sum(P0 x Q0) x 100 = %s / %s x 100 = %s" % (num(sum_now), num(sum_base), num(cpi)))
    res.note("Q0 is a fixed base quantity defined by you (it is NOT an official PBS quantity).")
    prev = st.find(year - 1)
    pc = c.cpi_custom(prev)[0] if prev is not None else None
    if pc is not None and pc != 0:
        rate = (cpi - pc) / pc * 100.0
        res.text("Inflation %d -> %d = %s %%" % (year - 1, year, num(rate)), "bad" if rate > 0 else "good")
    ctx.history("Custom Laspeyres CPI %d" % year, "sum(Pt x Q0)/sum(P0 x Q0) x 100", num(cpi))
    return res


def manual_cpi(ctx, year, value):
    year = ctx.need_year(year)
    if value is None or value <= 0:
        raise Notice("The CPI index must be greater than 0.", "Value needed")
    r = ctx.store.get_or_create(year)
    if r.basket_prices.size() > 0 or r.pbs_prices.size() > 0:
        raise Notice("%d already has item prices, so its CPI is calculated from them.\n\nA manually entered aggregate CPI "
                     "is never mixed with an item-calculated CPI." % year, "Not allowed")
    old = r.f[F_CPI].v if r.f[F_CPI].has else None
    ctx.store.set_field(r, F_CPI, value)
    res = Result("Published CPI Saved", "Year %d" % year, "CPI_Manual_%d" % year)
    res.stats([("CPI index %d" % year, num(value), "manually entered")])
    if old is not None:
        res.note("It replaced the earlier value %s." % num(old))
    res.text("Stored as a MANUALLY ENTERED historical CPI. It is one aggregate number: it has no item prices or quantities, "
             "so it cannot be used to calculate the CPI of later years.")
    ctx.history("Manual CPI %d" % year, "typed published index", num(value))
    return res
