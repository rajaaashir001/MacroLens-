"""
actions.py - the ONE list of everything the program can do.

Each Action says: its id (shared with guides.ACTION_HELP), its title, the questions to ask (Params) and the
backend function to run. The GUI builds every dialog from this list, so a button can never be "not connected":
a button simply runs run_action(). A calculation's Result is shown on a result screen after the Save Yes/No
question.
"""
from . import (an_gdp as G, an_inflation as I, an_other as O, an_forecast as F, an_data as D, an_intl as N,
               demo_data, reports, formulas_text, guides, dsa_lab, insights)
from .context import Ctx
from .models import (IND_NAME, FIELD_NAME, NFIELDS, YEAR_MIN, YEAR_MAX, field_range_text, FIELD_MIN, FIELD_MAX)
from .result import Result, Notice
from .util import parse_number

DEFAULT_LATEST = "latest"        # a year Param with this default starts on the newest stored year


class Param:
    """One question. kind: year | int | number | choice | bool | text | years | file."""

    def __init__(self, key, label, kind="year", options=None, lo=None, hi=None, default=None, when=None,
                 all_label=None, hint=""):
        self.key, self.label, self.kind = key, label, kind
        self.options = options or []
        self.lo, self.hi, self.default = lo, hi, default
        self.when = when                 # function(values) -> bool : show only when True
        self.all_label = all_label       # year Param: adds an "All years" choice that gives 0
        self.hint = hint


class Values(dict):
    def __getattr__(self, k):
        try:
            return self[k]
        except KeyError:
            raise AttributeError(k)


class Action:
    def __init__(self, aid, title, desc="", params=None, run=None, save=True, confirm=None, children=None,
                 guide=None, needs_data=False, force_ask=False):
        self.id, self.title, self.desc = aid, title, desc
        self.params = params or []
        self.run = run
        self.save = save                 # ask "save to file?" before showing the result
        self.confirm = confirm           # text of a Yes/No question to ask before running
        self.children = children         # a sub-menu: list of Actions
        self.guide = guide               # module-guide key for the sub-menu's User Guide button
        self.needs_data = needs_data
        self.force_ask = force_ask       # always ask 'save to file?', even if the 'ask to save' setting is off

    @property
    def help(self):
        return guides.ACTION_HELP.get(self.id, "")


class Module:
    def __init__(self, key, title, tagline, guide, actions, icon=""):
        self.key, self.title, self.tagline, self.guide, self.actions, self.icon = key, title, tagline, guide, actions, icon


# ------------------------------------------------------------------------------------------ small helpers
def _yr(key="year", label="Year", **kw):
    kw.setdefault("default", DEFAULT_LATEST)
    return Param(key, label, "year", **kw)


def _scope(extra_when=None):
    return Param("scope", "Show", "choice", ["One year", "All years"], default=0)


def _one(v):
    return v.scope == 0


def _years_list(text):
    out = []
    for part in (text or "").replace(";", ",").replace(" ", ",").split(","):
        if part.strip():
            n = parse_number(part)
            if n is None or n != int(n) or not (YEAR_MIN <= n <= YEAR_MAX):
                raise Notice("'%s' is not a valid year (%d - %d)." % (part, YEAR_MIN, YEAR_MAX), "Invalid year")
            out.append(int(n))
    return out


def _gdp_entry(mode):
    def run(ctx, v):
        year = ctx.need_year(v.year)
        ctx.ui.gdp_entry(mode, year)
        if ctx.store.find(year) is None:
            raise Notice("No GDP was entered for %d." % year, "Nothing entered")
        return G.gdp_search(ctx, 0, year)
    return run


def _cpi_entry(kind, show):
    def run(ctx, v):
        year = ctx.need_year(v.year)
        ctx.ui.cpi_entry(year, kind)
        return show(ctx, year)
    return run


def _rank_params(names):
    return [Param("measure", "Rank the years by", "choice", names, default=0),
            Param("order", "Order", "choice", ["Lowest first", "Highest first"], default=1),
            Param("k", "Top-K list (0 = skip)", "int", lo=0, hi=50, default=0, hint="Uses a min-heap"),
            Param("which", "Top-K shows", "choice", ["Highest values", "Lowest values"], default=0, when=lambda v: v.k > 0)]


def _rel(aid, title, x_ind, extra=None):
    params = ([extra] if extra else []) + [
        Param("lo", "Start year", "int", lo=YEAR_MIN, hi=YEAR_MAX, default=YEAR_MIN),
        Param("hi", "End year", "int", lo=YEAR_MIN, hi=YEAR_MAX, default=YEAR_MAX)]

    def run(ctx, v):
        x = x_ind if not extra else (F.IND_CPI_INFL if v.measure == 0 else F.IND_DEFL_INFL)
        return F.relationship(ctx, x, v.lo, v.hi, ask_predict=True)
    return Action(aid, title, params=params, run=run, needs_data=True)


def _intl_load(ctx, v):
    return N.load_countries(ctx, v.path)


def _guide(key):
    return lambda ctx, v: guides.module_guide_result(key)


# ------------------------------------------------------------------------------------------ data actions
def _edit_run(ctx, v):
    msg = D.edit_field(ctx, v.field, v.year, v.action, v.value)
    return msg


def _csv_run(ctx, v):
    return D.load_csv(ctx, v.dataset, v.path, v.base or 0)


def _demo_run(ctx, v):
    n = demo_data.load_demo(ctx.store)
    ctx.history("Demo data loaded", "illustrative", "%d years" % n)
    return "Illustrative demo data for %d years (2018-2024) was loaded.\n\nIt is NOT official data - clear or " \
           "overwrite it with your own numbers when you are ready." % n


def _save_run(ctx, v):
    ok, msg = D.save_now(ctx)
    return msg


def _settings_run(ctx, v):
    msgs = []
    if (v.label or "").strip():
        msgs.append(D.set_scale_label(ctx, v.label))
    ctx.store.ask_save = (v.ask == 0)
    ctx.store.save_settings()
    msgs.append("The 'Save to file?' question is %s." % ("ON" if ctx.store.ask_save else "OFF"))
    return "\n".join(msgs)


def _undo_run(ctx, v):
    done, msg = D.undo(ctx)
    return msg


def _browse_actions():
    out = []
    for i, name in enumerate(D.TABLE_NAMES):
        out.append(Action("data.browse.%d" % i, name, "View-only table", run=(lambda i: lambda ctx, v: D.browse_table(ctx, i))(i),
                          save=False))
    return out


# ------------------------------------------------------------------------------------------ the module tree
def _build():
    gdp_rank = [IND_NAME[i] for i in G.GDP_RANK_INDS]
    infl_rank = [IND_NAME[i] for i in I.INFL_RANK_INDS]

    gdp = [
        Action("gdp.nominal", "Nominal GDP (enter / edit)", "Enter GDP in full or by sector", [_yr()],
               _gdp_entry(0), save=True),
        Action("gdp.real", "Real GDP (enter / edit)", "Constant-price GDP with a base year", [_yr()],
               _gdp_entry(1), save=True),
        Action("gdp.deflator", "GDP Deflator", "Nominal / Real x 100", [_yr()], lambda c, v: G.gdp_deflator(c, v.year)),
        Action("gdp.search", "Search / View GDP", "One year, the latest year, or all years",
               [Param("mode", "Show", "choice", ["A specific year", "The latest year", "All years in one table"], default=2),
                _yr(when=lambda v: v.mode == 0)], lambda c, v: G.gdp_search(c, v.mode, v.year), needs_data=True),
        Action("gdp.percapita", "Per Capita GDP", "GDP per person",
               [_scope(), _yr(when=_one), Param("basis", "Based on", "choice", ["Nominal GDP", "Real GDP"], default=0)],
               lambda c, v: G.gdp_percapita(c, v.scope, v.year, v.basis)),
        Action("gdp.growth", "GDP Growth Rate", "Real or nominal growth",
               [_scope(), _yr(when=_one),
                Param("basis", "Growth type", "choice", ["Real growth (recommended)", "Nominal growth"], default=0)],
               lambda c, v: G.gdp_growth(c, v.scope, v.year, v.basis)),
        Action("gdp.contribution", "GDP Contribution (C, I, G, X, M)", "Share of each component", [_yr()],
               lambda c, v: G.gdp_contribution(c, v.year)),
        Action("gdp.ranking", "Max / Min and Ranking", "Merge sort + Top-K", _rank_params(gdp_rank),
               lambda c, v: G.gdp_ranking(c, v.measure, v.order, v.k, v.which), needs_data=True),
        Action("gdp.summary", "Detailed GDP Analysis", "Everything about one year in one screen", [_yr()],
               lambda c, v: G.gdp_summary(c, v.year)),
    ]

    cpi = [
        Action("cpi.pbs", "PBS-Weighted CPI", "Official group weights, commodity prices", [_yr()],
               _cpi_entry("pbs", I.pbs_result)),
        Action("cpi.custom", "My Own CPI Basket", "Laspeyres index of a basket you define", [_yr()],
               _cpi_entry("custom", I.custom_result)),
        Action("cpi.manual", "Type a Published CPI", "One CPI number for a year",
               [_yr(), Param("value", "CPI index", "number", lo=0, hi=1e9, default=100.0)],
               lambda c, v: I.manual_cpi(c, v.year, v.value)),
        Action("cpi.overview", "All CPIs and Comparison", "Every stored CPI, optionally compare two years",
               [Param("compare", "Compare two years?", "bool", default=False),
                _yr("year_a", "First year", when=lambda v: v.compare), _yr("year_b", "Second year", when=lambda v: v.compare)],
               lambda c, v: I.cpi_overview(c, v.year_a if v.compare else None, v.year_b if v.compare else None),
               needs_data=True),
    ]
    infl = [
        Action("infl.calculate", "Calculate Inflation", "From the CPI or the GDP deflator",
               [Param("method", "Method", "choice", ["GDP deflator", "CPI"], default=1), _yr()],
               lambda c, v: I.calculate_inflation(c, v.year, v.method)),
        Action("infl.history", "Annual Inflation History", "Every year in one table", [],
               lambda c, v: I.annual_history(c), needs_data=True),
        Action("infl.compare", "Compare Years", "Inflation of 2-10 years side by side",
               [Param("method", "Measure", "choice", ["CPI inflation", "Deflator inflation"], default=0),
                Param("years", "Years (comma separated)", "years", default="", hint="e.g. 2019, 2020, 2021")],
               lambda c, v: I.compare_inflation(c, v.method, _years_list(v.years))),
        Action("infl.ranking", "Max / Min and Ranking", "Merge sort + Top-K", _rank_params(infl_rank),
               lambda c, v: I.inflation_ranking(c, v.measure, v.order, v.k, v.which), needs_data=True),
        Action("infl.purchasing", "Purchasing Power", "What an amount is worth in another year",
               [Param("amount", "Amount (Rs.)", "number", lo=0, hi=1e15, default=1000.0),
                _yr("year_a", "From year"), _yr("year_b", "To year")],
               lambda c, v: I.purchasing_power(c, v.amount, v.year_a, v.year_b)),
        Action("infl.summary", "Inflation Summary", "Average, highest, lowest",
               [Param("method", "Measure", "choice", ["CPI inflation", "Deflator inflation"], default=0)],
               lambda c, v: I.inflation_summary(c, v.method), needs_data=True),
        Action("infl.interest_real", "Real Interest Rate", "Fisher: real from nominal",
               _interest_params("Nominal interest rate (%)"), lambda c, v: _interest(c, 0, v)),
        Action("infl.interest_nominal", "Nominal Interest Rate", "Fisher: nominal from real",
               _interest_params("Real interest rate (%)"), lambda c, v: _interest(c, 1, v)),
        Action("infl.cpi", "CPI Module", "PBS-weighted, custom basket, manual", children=cpi, guide="cpi", save=False),
    ]

    other = [
        Action("other.trade", "Trade Balance", "Exports - Imports", [_scope(), _yr(when=_one)],
               lambda c, v: O.trade_balance(c, v.scope, v.year)),
        Action("other.budget", "Budget Balance", "Revenue - Expenditure", [_yr()], lambda c, v: O.budget_balance(c, v.year)),
        Action("other.consumption", "Consumption Analysis", "Household consumption share", [_scope(), _yr(when=_one)],
               lambda c, v: O.consumption_analysis(c, v.scope, v.year)),
        Action("other.saving", "National Saving", "Private, public and national saving", [_yr()],
               lambda c, v: O.national_saving(c, v.year)),
        Action("other.ratios", "Economic Ratios", "Openness, investment rate, government size", [_yr()],
               lambda c, v: O.economic_ratios(c, v.year)),
        Action("other.misery", "Misery Index", "Inflation + unemployment",
               [_yr(), Param("method", "Inflation from", "choice", ["CPI", "GDP deflator"], default=0)],
               lambda c, v: O.misery_index(c, v.year, v.method)),
    ]

    rel = [
        _rel("rel.growth_unemp", "GDP Growth vs Unemployment", F.IND_UNEMP),
        _rel("rel.infl_growth", "Inflation vs GDP Growth", None,
             Param("measure", "Inflation measure", "choice", ["CPI inflation", "Deflator inflation"], default=0)),
        _rel("rel.inv_growth", "Investment vs GDP Growth", F.IND_INV_SHARE),
        _rel("rel.exp_growth", "Exports vs GDP Growth", F.IND_EXP_SHARE),
        _rel("rel.cons_growth", "Consumption vs GDP Growth", F.IND_CONS_SHARE),
    ]
    fc_inds = [IND_NAME[i] for i in F.FORECAST_INDS]
    forecast = [
        Action("fc.run", "Run a Forecast", "Moving average or regression, with back-test",
               [Param("ind", "Forecast", "choice", fc_inds, default=0),
                Param("method", "Method", "choice", ["Moving average", "Linear regression on the year"], default=0),
                Param("k", "Moving-average window", "int", lo=2, hi=5, default=3, when=lambda v: v.method == 0),
                Param("lo", "History: start year", "int", lo=YEAR_MIN, hi=YEAR_MAX, default=YEAR_MIN),
                Param("hi", "History: end year", "int", lo=YEAR_MIN, hi=YEAR_MAX, default=YEAR_MAX),
                Param("horizon", "Years to forecast", "int", lo=1, hi=5, default=1)],
               lambda c, v: F.run_forecast(c, F.FORECAST_INDS[v.ind], v.method, v.k if v.method == 0 else 3, v.lo, v.hi, v.horizon),
               needs_data=True),
        Action("fc.guide", "Forecasting User Guide", "How forecasting works", run=lambda c, v: guides.forecast_guide_result(), save=False),
        Action("fc.examples", "Worked Examples", "Illustrative numbers", run=lambda c, v: guides.forecast_examples_result(), save=False),
        Action("fc.sample", "Try Sample Forecast", "Demo with built-in data (never touches your records)",
               [Param("mode", "Show", "choice", ["Both standard samples", "Sample 1 with my own settings"], default=0),
                Param("method", "Method", "choice", ["Moving average", "Linear regression"], default=0, when=lambda v: v.mode == 1),
                Param("k", "Window", "int", lo=2, hi=4, default=3, when=lambda v: v.mode == 1 and v.method == 0),
                Param("horizon", "Years ahead", "int", lo=1, hi=5, default=1, when=lambda v: v.mode == 1)],
               lambda c, v: F.sample_forecast(None if v.mode == 0 else v.method, v.k if v.mode else 3, v.horizon if v.mode else 1),
               save=False),
    ]

    intl = [
        Action("intl.load", "Load Country Data", "A CSV: country,metric1,metric2,...",
               [Param("path", "CSV file", "file", default="")], _intl_load, save=False),
        Action("intl.compare", "Compare Countries", "Rank countries on one metric",
               [Param("metric", "Metric", "choice", [], default=0), Param("order", "Order", "choice",
                                                                         ["Lowest first", "Highest first"], default=1)],
               lambda c, v: N.compare(c, v.metric, v.order)),
    ]

    fields = list(FIELD_NAME)
    data = [
        Action("data.browse", "Browse Tables", "View every table", children=_browse_actions(), guide="data", save=False),
        Action("data.fulldata", "Show All Years (Full Data)", "Every stored value, every year, sorted",
               run=lambda c, v: D.full_data(c), save=True, force_ask=True, needs_data=True),
        Action("data.complete", "Completeness Check", "What is entered and what is missing", run=lambda c, v: D.completeness(c),
               save=False, needs_data=True),
        Action("data.edit", "Edit Simple Inputs", "Population, unemployment, tax, ...",
               [Param("field", "Input", "choice", fields, default=0), _yr(),
                Param("action", "Do", "choice", ["Add / update the value", "Delete the value"], default=0),
                Param("value", "New value", "number", lo=-1e15, hi=1e15, default=0.0, when=lambda v: v.action == 0)],
               _edit_run, save=False),
        Action("data.delete", "Delete a Year", "Remove everything stored for a year", [_yr()],
               lambda c, v: D.delete_year(c, v.year), save=False,
               confirm="Delete EVERYTHING stored for this year?\n\n(You can still use Undo.)"),
        Action("data.undo", "Undo Last Change", "Uses the undo stack", run=_undo_run, save=False),
        Action("data.csv", "Load CSV File", "Rows are checked through a queue",
               [Param("dataset", "The file holds", "choice", fields + ["Nominal GDP (full amount)", "Real GDP (full amount)"], default=0),
                Param("base", "Base year of the real GDP", "int", lo=YEAR_MIN, hi=YEAR_MAX, default=2015,
                      when=lambda v: v.dataset == NFIELDS + 1),
                Param("path", "CSV file", "file", default="")], _csv_run, save=False),
        Action("data.search", "Find a Year", "Hash-table lookup", [_yr()], lambda c, v: D.find_year(c, v.year), save=False),
        Action("data.list", "List All Years", "In order, from the binary search tree", run=lambda c, v: D.list_years(c), save=False,
               needs_data=True),
        Action("data.save", "Save Data File Now", "Writes the data file", run=_save_run, save=False),
        Action("data.settings", "Settings", "Value label and the Save question",
               [Param("label", "Value label (blank = keep)", "text", default=""),
                Param("ask", "Ask 'Save to file?' after each calculation", "choice", ["Yes", "No"], default=0)],
               _settings_run, save=False),
        Action("data.demo", "Load Demo Data", "Illustrative numbers to try everything", run=_demo_run, save=False,
               confirm="Load the illustrative demo data (2018-2024)?\n\nSame-year values are added or overwritten; "
                       "it is NOT official data."),
    ]

    dsa = [Action(aid, title, desc, run=(lambda aid: lambda c, v: dsa_lab.run_demo(aid, c.store, c.calc))(aid), save=False)
           for aid, title, desc, _fn in dsa_lab.DEMOS]

    rep = [Action("rep.%s" % k, name, run=(lambda kind: lambda c, v: reports.report_result(c.store, c.calc, kind, v.year or 0))(i),
                  params=[_yr(all_label="All years")], needs_data=True)
           for i, (k, name) in enumerate(zip(["nominal", "real", "both", "inflation", "other", "profile"], reports.REPORT_NAMES))]
    rep += [Action("rep.history", "Calculation History", run=lambda c, v: reports.history_result(c.store), save=False),
            Action("rep.saved", "Saved Reports", run=lambda c, v: reports.saved_reports_result(c.store), save=False)]

    frm = [Action("frm.%s" % k, title, run=(lambda k: lambda c, v: formulas_text.formulas_result(k))(k), save=False)
           for k, title in [("gdp", "GDP formulas"), ("inflation", "Inflation formulas"), ("other", "Other analysis formulas"),
                            ("stats", "Statistics formulas"), ("all", "All formulas")]]

    return [
        Module("gdp", "GDP Management", "Nominal and real GDP, deflator, growth and per capita.", "gdp", gdp, "bars"),
        Module("inflation", "Inflation", "CPI (PBS weights or your own basket), deflator and interest rates.", "inflation", infl, "percent"),
        Module("other", "Other Economic Analysis", "Trade, budget balance, consumption, national saving and ratios.", "other", other, "trend"),
        Module("relationship", "Relationship Analysis", "Correlation and regression between two indicators.", "relationship", rel, "link"),
        Module("data", "Data Management", "Load CSV files, browse tables, edit, undo, save and load data.", "data", data, "db"),
        Module("dsa", "DSA Laboratory", "Live demonstration of every hand-written data structure and algorithm.", "dsa", dsa, "flask"),
        Module("reports", "Reports", "Formatted reports, saved as text files.", "reports", rep, "doc"),
        Module("formulas", "Formulas", "Every formula with a worked example.", "formulas", frm, "calc"),
    ]


def _interest_params(rate_label):
    return [Param("rate", rate_label, "number", lo=-99.99, hi=10000, default=10.0),
            Param("source", "Inflation", "choice", ["CPI inflation of a year", "I will type the inflation rate"], default=0),
            _yr(when=lambda v: v.source == 0),
            Param("inflation", "Inflation rate (%)", "number", lo=-99.99, hi=10000, default=5.0, when=lambda v: v.source == 1),
            Param("save", "Save the nominal rate to that year", "bool", default=False, when=lambda v: v.source == 0)]


def _interest(ctx, kind, v):
    return I.interest_rate(ctx, kind, v.rate, 1 if v.source == 1 else 0, v.year if v.source == 0 else None,
                           v.inflation if v.source == 1 else None, bool(v.get("save")) if v.source == 0 else False)


MODULES = _build()


def _index():
    out = {}

    def walk(a):
        out[a.id] = a
        for c in a.children or []:
            walk(c)
    for m in MODULES:
        for a in m.actions:
            walk(a)
    return out


REGISTRY = _index()


def module_by_key(key):
    for m in MODULES:
        if m.key == key:
            return m
    raise KeyError(key)


def visible(param, values):
    return param.when is None or bool(param.when(values))


def default_values(action, store):
    """Starting values for the action's dialog. 'latest' becomes the newest stored year."""
    ys = store.years()
    v = Values()
    for p in action.params:
        d = p.default
        if p.kind == "year":
            d = (ys[-1] if ys else 2023) if d == DEFAULT_LATEST else d
            if p.all_label and (d is None):
                d = 0
        elif p.kind == "choice" and d is None:
            d = 0
        v[p.key] = d
    return v


def choice_options(action_param, ctx):
    """Options of a choice Param (the international metrics are only known at run time)."""
    if action_param.key == "metric":
        return N.metrics(ctx)
    return action_param.options


def validate(action, values, ctx=None):
    """Checks the dialog's values. Returns an error text or None."""
    for p in action.params:
        if not visible(p, values):
            continue
        x = values.get(p.key)
        if p.kind in ("int", "number") and (x is None or isinstance(x, str)):
            return "%s: type a number." % p.label
        if p.kind in ("int", "number") and p.lo is not None and not (p.lo <= x <= p.hi):
            return "%s must be between %s and %s." % (p.label, p.lo, p.hi)
        if p.kind == "year":
            if x == 0 and p.all_label:
                continue
            if x is None or not (YEAR_MIN <= x <= YEAR_MAX):
                return "%s: choose a year from %d to %d." % (p.label, YEAR_MIN, YEAR_MAX)
        if p.kind == "file" and not (x or "").strip():
            return "%s: choose a file." % p.label
    if "lo" in values and "hi" in values and action.id in ("fc.run",) or action.id.startswith("rel."):
        if values["lo"] > values["hi"]:
            return "The start year must not be after the end year."
    return None


# "Run Analysis" button (next to User Guide): one year or all years -> GDP, inflation and other-analysis insights
ANALYSIS_ACTION = Action("analysis.run", "Run Analysis",
                         "Choose one year or all years. Shows insights in three sections: GDP, Inflation, Other Economic Analysis.",
                         params=[_yr(all_label="All years")], needs_data=True,
                         run=lambda c, v: insights.run_analysis(c, v.year or 0))


def run_action(action, store, ui, values):
    """Runs one action with the backend. Returns a Result, or a plain message (str). May raise Notice / Cancelled."""
    ctx = Ctx(store, ui)
    if action.needs_data:
        ctx.need_any_data()
    if action.run is None:
        raise Notice("This item opens a sub-menu.", "Menu")
    v = Values(values)
    for p in action.params:                       # missing hidden values fall back to the defaults
        v.setdefault(p.key, p.default if p.default != DEFAULT_LATEST else None)
    return action.run(ctx, v)
