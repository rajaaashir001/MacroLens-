"""
calc.py - ALL the economic calculations (GDP, deflator, growth, CPI, inflation, saving, statistics,
forecasting, indicators, ranking).

These functions never print and never ask the user anything. Every one returns the answer together with
a reason ("why") when something is missing - a missing value is NEVER treated as zero:
        value, why = calc.nominal_gdp(2023)        # value is None when it cannot be calculated
"""
import math

from .structures import DynamicArray, MinHeap
from .models import *          # noqa: F401,F403  (constants and record types)
from .models import (COMP_C, COMP_I, COMP_G, COMP_X, COMP_M, NCOMP, COMP_NAME, F_POP, F_UNEMP, F_CPI, F_DEFL,
                     F_TAX, F_TRANS, N_ITEMS, NGROUPS, NATIONAL_GROUP_WEIGHT, PBS_ITEMS, group_weight_total,
                     SRC_NONE, SRC_MANUAL, SRC_CUSTOM, SRC_PBS, src_name)


class PbsResult:
    def __init__(self):
        self.used = 0            # items with both a base price and a price for the year
        self.missing = 0         # items without one of the two prices
        self.groups_used = 0     # groups that have at least one usable item
        self.weight_used = 0.0   # sum of the official weights of those groups
        self.cpi = 0.0


class SavingResult:
    def __init__(self):
        self.Y = self.C = self.G = self.T = self.tax = self.transfers = 0.0
        self.private_saving = self.public_saving = self.national_saving = self.rate = 0.0


class Fit:
    """Result of a linear regression  y = a + b x  with the Pearson correlation r."""

    def __init__(self):
        self.a = self.b = self.r = self.r2 = 0.0
        self.n = 0


class YearValue:
    def __init__(self, year=0, value=0.0):
        self.year = year
        self.value = value


def low_to_high(a, b):
    return a.value < b.value


def high_to_low(a, b):
    return a.value > b.value


def list_total(lst):
    total = 0.0
    for e in lst:
        total += e.value()
    return total


def mean_of(values):
    n = len(values)
    return sum(values) / n if n else 0.0


# ======================================================================================= statistics
def linear_fit(x, y):
    """Least-squares line y = a + b x and Pearson r. Returns a Fit, or None if x never changes / n < 2.
    (x is centred on its mean first, so years like 2023 never cause rounding trouble.)"""
    n = len(x)
    if n < 2:
        return None
    xm = sum(x) / n
    ym = sum(y) / n
    sxx = syy = sxy = 0.0
    for i in range(n):
        dx = x[i] - xm
        dy = y[i] - ym
        sxx += dx * dx
        syy += dy * dy
        sxy += dx * dy
    if sxx <= 1e-12:
        return None
    f = Fit()
    f.n = n
    f.b = sxy / sxx
    f.a = ym - f.b * xm
    if syy <= 1e-12:
        f.r = 0.0                  # y never changes: no correlation can be measured
        f.r2 = 0.0
    else:
        f.r = max(-1.0, min(1.0, sxy / math.sqrt(sxx * syy)))
        f.r2 = f.r * f.r
    return f


def strength_label(r):
    a = abs(r)
    if a < 0.3:
        return "weak"
    if a <= 0.7:
        return "moderate"
    return "strong"


def forecast_series(method, k, years, y, horizon):
    """method 0 = moving average (window k), method 1 = linear regression on the year.
    Returns a list of 'horizon' forecasts, or None when there is not enough data."""
    n = len(y)
    if method == 0:
        if k < 1 or n < k:
            return None
        work = list(y)
        out = []
        for _ in range(horizon):
            s = 0.0
            for i in range(len(work) - k, len(work)):
                s += work[i]
            nxt = s / k
            work.append(nxt)
            out.append(nxt)
        return out
    f = linear_fit(years, y) if n >= 2 else None
    if f is None:
        return None
    last = years[n - 1]
    return [f.a + f.b * (last + h) for h in range(1, horizon + 1)]


def back_test(method, k, years, y, hidden):
    """Hide the last 'hidden' values, forecast them, compare. Returns (mae, rmse) or None."""
    n = len(y)
    train = n - hidden
    if hidden < 1 or train < 2:
        return None
    pred = forecast_series(method, k, years[:train], y[:train], hidden)
    if pred is None:
        return None
    sum_abs = sum_sq = 0.0
    for i in range(hidden):
        err = y[train + i] - pred[i]
        sum_abs += abs(err)
        sum_sq += err * err
    return sum_abs / hidden, math.sqrt(sum_sq / hidden)


def top_k(all_values, k, highest):
    """Top-K with a heap of size K. Returns (list of YearValue best first, heap comparisons)."""
    # For the K biggest we keep a min-heap (the smallest kept value is on top and is thrown out).
    # For the K smallest we keep a max-heap (the biggest kept value is on top and is thrown out).
    heap = MinHeap(low_to_high if highest else high_to_low)
    for yv in all_values:
        heap.insert(yv)
        if heap.size() > k:
            heap.extract_min()
    comps = heap.comparisons
    reversed_out = []
    while not heap.is_empty():
        reversed_out.append(heap.extract_min())
    return list(reversed(reversed_out)), comps          # best first


# ======================================================================================= the calculator
class Calc:
    """All formulas, working on one DataStore."""

    def __init__(self, store):
        self.store = store

    # ================================================================= GDP
    def comp_total(self, r, mode, comp):
        """Total of one component (needs entries or an explicit 'zero'). None if not entered."""
        if self.store.mode_of(r, mode) != 2:
            return None
        lst = self.store.items(r, mode, comp)
        if lst.size() > 0:
            return list_total(lst)
        zero = r.nom_zero[comp] if mode == 0 else r.real_zero[comp]
        return 0.0 if zero else None

    def gdp_of(self, r, mode):
        """GDP of a year. Full amount, or C + I + G + (X - M) from the sector entries. (value, why)."""
        label = "nominal" if mode == 0 else "real"
        if r is None:
            return None, "no data for this year"
        m = self.store.mode_of(r, mode)
        if m == 0:
            return None, label + " GDP not entered"
        if m == 1:
            return (r.nom_full if mode == 0 else r.real_full), ""
        t = []
        for c in range(NCOMP):
            v = self.comp_total(r, mode, c)
            if v is None:
                return None, COMP_NAME[c] + " not entered"
            t.append(v)
        return t[COMP_C] + t[COMP_I] + t[COMP_G] + (t[COMP_X] - t[COMP_M]), ""

    def nominal_gdp(self, year):
        return self.gdp_of(self.store.find(year), 0)

    def real_gdp(self, year):
        return self.gdp_of(self.store.find(year), 1)

    def gdp(self, year, mode):
        return self.gdp_of(self.store.find(year), mode)

    def nominal_comp(self, year, comp):
        """Nominal component value (only when GDP was entered by sector). None if not available."""
        r = self.store.find(year)
        if r is None:
            return None
        return self.comp_total(r, 0, comp)

    def net_exports(self, year):
        x = self.nominal_comp(year, COMP_X)
        m = self.nominal_comp(year, COMP_M)
        if x is None or m is None:
            return None
        return x - m

    def deflator_of(self, year):
        """GDP deflator = nominal / real x 100 (or the typed deflator). (value, why)."""
        r = self.store.find(year)
        if r is not None and r.f[F_DEFL].has:
            return r.f[F_DEFL].v, ""
        n, w1 = self.nominal_gdp(year)
        if n is None:
            return None, w1
        re, w2 = self.real_gdp(year)
        if re is None:
            return None, w2
        if re <= 0:
            return None, "real GDP is zero"
        return n / re * 100.0, ""

    def real_base_of(self, year):
        r = self.store.find(year)
        return r.real_base if r is not None else 0

    def gdp_growth(self, year, mode):
        """Growth % between year-1 and year. mode 0 = nominal, 1 = real. (value, why).
        Real GDPs are only compared when they use the SAME base year (otherwise the change would be
        mixing two different price levels)."""
        now, w = self.gdp(year, mode)
        if now is None:
            return None, "%d: %s" % (year, w)
        before, w = self.gdp(year - 1, mode)
        if before is None:
            return None, "%d: %s" % (year - 1, w)
        if mode == 1:
            b1, b0 = self.real_base_of(year), self.real_base_of(year - 1)
            if b1 > 0 and b0 > 0 and b1 != b0:
                return None, ("real GDP of %d uses base year %d but %d uses base year %d "
                              "(growth needs the same base year)" % (year, b1, year - 1, b0))
        if before == 0:
            return None, "previous year GDP is zero"
        return (now - before) / before * 100.0, ""

    def per_capita(self, year, mode):
        g, why = self.gdp(year, mode)
        if g is None:
            return None, why
        r = self.store.find(year)
        if not r.f[F_POP].has or r.f[F_POP].v <= 0:
            return None, "population missing"
        return g / (r.f[F_POP].v * 1e6), ""      # GDP in Rs. / people = Rs. per person

    # ================================================================= CPI
    # Three kinds of CPI exist. They are NEVER added together or mixed in one calculation:
    #   1. PBS-weighted CPI : fixed official PBS 2015-16 national group weights with price relatives
    #   2. Custom Laspeyres : the user's own basket with fixed user-defined base quantities
    #   3. Manually entered : a published CPI index typed by the user (an aggregate value only)
    @staticmethod
    def basket_price_of(r, name):
        for p in r.basket_prices:
            if p.name == name:
                return p.price
        return None

    @staticmethod
    def pbs_find(lst, idx):
        for p in lst:
            if p.cov == 0 and p.idx == idx:
                return p.price
        return None

    def pbs_group_index(self, r, g):
        """Group index = average of the price relatives (Pit / Pi0 x 100) of the items entered in the group.
        Returns (index or None, used, missing)."""
        total = 0.0
        used = missing = 0
        for i in range(N_ITEMS):
            if PBS_ITEMS[i][0] != g:
                continue
            p0 = self.pbs_find(self.store.pbs_base, i)
            pt = self.pbs_find(r.pbs_prices, i)
            if p0 is not None and pt is not None and p0 > 0:
                total += pt / p0 * 100.0
                used += 1
            else:
                missing += 1
        if used == 0:
            return None, used, missing
        return total / used, used, missing

    def cpi_pbs(self, r):
        """PBS-weighted CPI = sum(Wg x group index) / sum(Wg) over the groups that have items, where Wg is the
        FIXED official national weight of the group. Missing prices are left out. (PbsResult or None, why)."""
        res = PbsResult()
        if self.store.pbs_base_year == 0:
            return None, "no PBS base year / base prices entered"
        if r.year == self.store.pbs_base_year:     # the base year is 100 by definition
            res.used = N_ITEMS
            res.groups_used = NGROUPS
            res.weight_used = group_weight_total()
            res.cpi = 100.0
            return res, ""
        top = 0.0
        for g in range(NGROUPS):
            index, used, missing = self.pbs_group_index(r, g)
            res.used += used
            res.missing += missing
            if index is None:
                continue
            top += NATIONAL_GROUP_WEIGHT[g] * index
            res.weight_used += NATIONAL_GROUP_WEIGHT[g]
            res.groups_used += 1
        if res.groups_used == 0:
            return None, "no item has both a base price and a %d price" % r.year
        res.cpi = top / res.weight_used
        return res, ""

    def cpi_custom(self, r):
        """Custom Laspeyres CPI = sum(Pt x Q0) / sum(P0 x Q0) x 100. Every item needs Q0, P0 and Pt. (value, why)."""
        st = self.store
        if st.basket.size() == 0:
            return None, "no custom basket created"
        if st.basket_base == 0:
            return None, "no base year chosen for the custom basket"
        sum_base = sum_now = 0.0
        for b in st.basket:
            if b.qty <= 0 or b.base_price <= 0:
                return None, "base quantity or base price of '%s' is missing" % b.name
            if r.year == st.basket_base:
                price = b.base_price
            else:
                price = self.basket_price_of(r, b.name)
                if price is None:
                    return None, "price of '%s' missing for %d" % (b.name, r.year)
            sum_base += b.base_price * b.qty
            sum_now += price * b.qty
        return sum_now / sum_base * 100.0, ""

    def cpi_of_src(self, year):
        """CPI of a year with its kind: a typed index if there is one, otherwise a calculated one.
        Returns (value or None, why, src)."""
        r = self.store.find(year)
        if r is None:
            return None, "no data for %d" % year, SRC_NONE
        if r.f[F_CPI].has:
            return r.f[F_CPI].v, "", SRC_MANUAL
        v, why_custom = self.cpi_custom(r)
        if v is not None:
            return v, "", SRC_CUSTOM
        res, why_pbs = self.cpi_pbs(r)
        if res is not None:
            return res.cpi, "", SRC_PBS
        if self.store.basket.size() > 0:
            why = why_custom
        elif self.store.pbs_base_year != 0:
            why = why_pbs
        else:
            why = "no CPI entered or calculated"
        return None, why, SRC_NONE

    def cpi_of(self, year):
        v, why, _ = self.cpi_of_src(year)
        return v, why

    def cpi_inflation(self, year):
        """Inflation = (CPI now - CPI before) / CPI before x 100. Both CPIs must be of the same kind."""
        now, w, s1 = self.cpi_of_src(year)
        if now is None:
            return None, "CPI %d: %s" % (year, w)
        before, w, s2 = self.cpi_of_src(year - 1)
        if before is None:
            return None, "CPI %d: %s" % (year - 1, w)
        if s1 != s2:
            return None, ("CPI %d is a %s but CPI %d is a %s (different kinds are not mixed)"
                          % (year, src_name(s1), year - 1, src_name(s2)))
        if before == 0:
            return None, "previous CPI is zero"
        return (now - before) / before * 100.0, ""

    def deflator_inflation(self, year):
        now, w = self.deflator_of(year)
        if now is None:
            return None, "deflator %d: %s" % (year, w)
        before, w = self.deflator_of(year - 1)
        if before is None:
            return None, "deflator %d: %s" % (year - 1, w)
        if before == 0:
            return None, "previous deflator is zero"
        return (now - before) / before * 100.0, ""

    # ================================================================= other analysis
    def national_saving(self, year):
        """National saving: needs GDP (as income Y), C, G, tax revenue and transfers.
        Returns (SavingResult or None, text of what is missing)."""
        r = self.store.find(year)
        if r is None:
            return None, "no data for this year"
        missing = []
        s = SavingResult()
        y, _ = self.nominal_gdp(year)
        c = self.nominal_comp(year, COMP_C)
        g = self.nominal_comp(year, COMP_G)
        if y is None:
            missing.append("nominal GDP")
        if c is None:
            missing.append("consumption (by sector)")
        if g is None:
            missing.append("government spending (by sector)")
        if not r.f[F_TAX].has:
            missing.append("tax revenue")
        if not r.f[F_TRANS].has:
            missing.append("transfers")
        if missing:
            return None, ", ".join(missing)
        s.Y, s.C, s.G = y, c, g
        s.tax = r.f[F_TAX].v
        s.transfers = r.f[F_TRANS].v
        s.T = s.tax - s.transfers
        s.private_saving = s.Y - s.T - s.C
        s.public_saving = s.T - s.G
        s.national_saving = s.Y - s.C - s.G
        s.rate = s.national_saving / s.Y * 100.0 if s.Y != 0 else 0.0
        return s, ""

    # ================================================================= indicators
    def share_of_gdp(self, year, comp):
        c = self.nominal_comp(year, comp)
        if c is None:
            return None
        g, _ = self.nominal_gdp(year)
        if g is None or g == 0:
            return None
        return c / g * 100.0

    def indicator_value(self, ind, year):
        """The value of an indicator for a year, or None when it is missing."""
        r = self.store.find(year)
        if r is None:
            return None
        if ind == IND_REAL_GROWTH:
            return self.gdp_growth(year, 1)[0]
        if ind == IND_NOM_GROWTH:
            return self.gdp_growth(year, 0)[0]
        if ind == IND_CPI_INFL:
            return self.cpi_inflation(year)[0]
        if ind == IND_DEFL_INFL:
            return self.deflator_inflation(year)[0]
        if ind == IND_NOM_GDP:
            return self.nominal_gdp(year)[0]
        if ind == IND_REAL_GDP:
            return self.real_gdp(year)[0]
        if ind == IND_POP:
            return r.f[F_POP].v if r.f[F_POP].has else None
        if ind == IND_UNEMP:
            return r.f[F_UNEMP].v if r.f[F_UNEMP].has else None
        if ind == IND_INV_SHARE:
            return self.share_of_gdp(year, COMP_I)
        if ind == IND_EXP_SHARE:
            return self.share_of_gdp(year, COMP_X)
        if ind == IND_CONS_SHARE:
            return self.share_of_gdp(year, COMP_C)
        if ind == IND_PERCAPITA:
            return self.per_capita(year, 0)[0]
        return None

    def indicator_series(self, ind, years):
        """(list of years that have a value, list of those values)."""
        ys, vs = [], []
        for y in years:
            v = self.indicator_value(ind, y)
            if v is not None:
                ys.append(y)
                vs.append(v)
        return ys, vs

    # ================================================================= data completeness helpers
    @staticmethod
    def year_has_item_prices(r):
        return r.basket_prices.size() > 0 or r.pbs_prices.size() > 0


# the indicator constants are re-exported for the other modules
from .models import (IND_REAL_GROWTH, IND_NOM_GROWTH, IND_CPI_INFL, IND_DEFL_INFL, IND_NOM_GDP, IND_REAL_GDP,  # noqa: E402
                     IND_POP, IND_UNEMP, IND_INV_SHARE, IND_EXP_SHARE, IND_CONS_SHARE, IND_PERCAPITA)
