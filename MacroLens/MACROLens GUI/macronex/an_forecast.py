"""an_forecast.py - Module 4 (Forecasting) and Module 5 (Relationship analysis)."""
from .calc import forecast_series, back_test, linear_fit, strength_label
from .models import (IND_NAME, IND_REAL_GROWTH, IND_CPI_INFL, IND_NOM_GDP, IND_POP, IND_UNEMP, IND_DEFL_INFL,
                     IND_INV_SHARE, IND_EXP_SHARE, IND_CONS_SHARE, YEAR_MIN, YEAR_MAX)
from .result import Result, Notice, Cancelled, chart_lines, chart_scatter
from .util import num, signed_term

FORECAST_INDS = [IND_REAL_GROWTH, IND_CPI_INFL, IND_NOM_GDP, IND_POP]
SAMPLE_YEARS = [2019, 2020, 2021, 2022, 2023]
SAMPLE_1 = [10, 12, 11, 13, 14]
SAMPLE_2 = [10, 12, 13, 15, 16]


def _method_text(method, k):
    return "Moving average, window %d" % k if method == 0 else "Linear regression on the year"


def _forecast_table(res, years, values, pred, label, name):
    rows = [[str(int(y)), num(v), "actual"] for y, v in zip(years, values)]
    last = int(years[-1])
    rows += [[str(last + i + 1), num(p), "FORECAST"] for i, p in enumerate(pred)]
    res.table(["Year", "Value", "Type"], rows, label, name=name)
    labels = [int(y) for y in years] + [last + i + 1 for i in range(len(pred))]
    res.chart(chart_lines(label, labels,
                          [{"name": "actual", "values": list(values) + [None] * len(pred), "forecast_from": None},
                           {"name": "forecast", "values": [None] * (len(values) - 1) + [values[-1]] + list(pred),
                            "forecast_from": len(values) - 1}],
                          "", text="\n".join("%s  %s" % (r[0], r[1]) for r in rows)))


def _error_lines(method, k, years, values, max_hidden):
    hidden = max_hidden
    while hidden >= 1:
        bt = back_test(method, k, years, values, hidden)
        if bt:
            return hidden, bt
        hidden -= 1
    return None, None


def run_forecast(ctx, ind, method, k, lo, hi, horizon):
    st, c = ctx.store, ctx.calc
    if ind not in FORECAST_INDS:
        raise Notice("Choose what to forecast.", "Indicator needed")
    if not (YEAR_MIN <= lo <= hi <= YEAR_MAX):
        raise Notice("Choose a valid start and end year (%d-%d)." % (YEAR_MIN, YEAR_MAX), "Years needed")
    if not 1 <= horizon <= 5:
        raise Notice("The horizon must be 1 to 5 years.", "Horizon")
    ys = st.years_in_range(lo, hi)
    years, values = c.indicator_series(ind, ys)
    if len(years) < 2:
        raise Notice("Not enough data: %d year(s) with a value in %d-%d.\n\nEnter more years first, or load the "
                     "demo data (Data Management)." % (len(years), lo, hi), "Not enough data")
    warnings = []
    if any(years[i] - years[i - 1] != 1 for i in range(1, len(years))):
        warnings.append("The available years are not consecutive.")
        if ctx.ui.ask_yes("The available years are not consecutive.\n\nUse only the latest run of consecutive years?",
                          "Gaps in the years"):
            start = len(years) - 1
            while start > 0 and years[start] - years[start - 1] == 1:
                start -= 1
            years, values = years[start:], values[start:]
    n = len(years)
    if n < 5:
        warnings.append("Only %d observations - a short history gives unreliable forecasts." % n)
    pred = forecast_series(method, k, years, values, horizon)
    if pred is None:
        raise Notice("Not enough observations for this method (the moving average needs at least %d years; "
                     "regression needs 2)." % k, "Not enough data")
    res = Result("Forecast: " + IND_NAME[ind], _method_text(method, k), "Forecast_%d" % ind)
    res.stats([("Next forecast (%d)" % (int(years[-1]) + 1), num(pred[0]), ""), ("Years used", str(n), "%d to %d" % (years[0], years[-1])),
               ("Horizon", "%d year(s)" % horizon, "")])
    res.kv([("Method", _method_text(method, k)), ("Years used", "%d to %d (%d observations)" % (years[0], years[-1], n)),
            ("Assumption", "the recent pattern continues; no policy changes, shocks or breaks")], "Settings")
    for w in warnings:
        res.text("Warning: " + w, "bad")
    _forecast_table(res, years, values, pred, "Actual and forecast - " + IND_NAME[ind], "Forecast")
    if method == 1:
        f = linear_fit(years, values)
        res.formula("Regression line: value = %s %s x year" % (num(f.a, 4), signed_term(f.b)))
    else:
        res.formula("Forecast = average of the last %d known values" % k)
    hidden, bt = _error_lines(method, k, years, values, 3)
    if bt:
        res.kv([("Hidden known years", str(hidden)), ("MAE (mean absolute error)", num(bt[0], 4)),
                ("RMSE (root mean square error)", num(bt[1], 4))], "Back-test")
    else:
        res.note("Back-test: not enough observations to test the method.")
    res.note("Limitation: a forecast only extends past trends. Treat it as a guide, not a promise.")
    ctx.history("Forecast of %s" % IND_NAME[ind], "moving average" if method == 0 else "linear regression",
                "next value " + num(pred[0]))
    return res


def sample_forecast(method=None, k=3, horizon=1):
    """Illustrative demo. Never touches real records. method None = show both standard samples."""
    res = Result("Sample Forecast (demonstration)", "ILLUSTRATIVE DATA - not real Pakistan data", "SampleForecast")
    res.note("This uses built-in illustrative numbers. It does not read, change or save any of your records.")
    combos = [("Sample 1: moving average", 0, 3, SAMPLE_1, 1), ("Sample 2: linear regression", 1, 0, SAMPLE_2, 1)]
    if method is not None:
        combos = [("Sample 1 with your settings", method, k, SAMPLE_1, horizon)]
    for title, m, kk, vals, h in combos:
        pred = forecast_series(m, kk, SAMPLE_YEARS, vals, h)
        res.heading(title)
        if pred is None:
            res.text("Not enough sample values for this method.")
            continue
        _forecast_table(res, SAMPLE_YEARS, vals, pred, title, title)
        if m == 1:
            f = linear_fit(SAMPLE_YEARS, vals)
            res.formula("Regression line: value = %s %s x year" % (num(f.a, 4), signed_term(f.b)))
        bt = back_test(m, kk, SAMPLE_YEARS, vals, 2)
        if bt:
            res.text("Back-test (last 2 sample years hidden): MAE = %s, RMSE = %s" % (num(bt[0], 4), num(bt[1], 4)))
    return res


# ======================================================================================= relationships
REL_X = {"growth_unemp": IND_UNEMP, "infl_growth_cpi": IND_CPI_INFL, "infl_growth_defl": IND_DEFL_INFL,
         "inv_growth": IND_INV_SHARE, "exp_growth": IND_EXP_SHARE, "cons_growth": IND_CONS_SHARE}


def relationship(ctx, x_ind, lo, hi, predict_x=None, ask_predict=False):
    st, c = ctx.store, ctx.calc
    y_ind = IND_REAL_GROWTH
    if not (YEAR_MIN <= lo <= hi <= YEAR_MAX):
        raise Notice("Choose a valid start and end year (%d-%d)." % (YEAR_MIN, YEAR_MAX), "Years needed")
    xs, vs, used, skipped = [], [], [], []
    for y in st.years_in_range(lo, hi):
        xv, yv = c.indicator_value(x_ind, y), c.indicator_value(y_ind, y)
        if xv is not None and yv is not None:
            xs.append(xv); vs.append(yv); used.append(y)
        else:
            skipped.append(y)
    n = len(xs)
    if n < 3:
        raise Notice("At least 3 years with both values are needed (found %d in %d-%d).\n\nSkipped (a value is missing): %s"
                     % (n, lo, hi, " ".join(map(str, skipped)) or "none"), "Not enough data")
    f = linear_fit(xs, vs)
    if f is None:
        raise Notice("The x values never change, so no regression can be calculated.", "No variation")
    xn, yn = IND_NAME[x_ind], IND_NAME[y_ind]
    res = Result("Relationship: %s vs %s" % (xn, yn), "%d-%d, n = %d" % (lo, hi, n), "Relationship_%d" % x_ind)
    res.stats([("Pearson r", num(f.r, 4), "%s %s" % (strength_label(f.r), "negative" if f.r < 0 else "positive")),
               ("R-squared", num(f.r2, 4), "%s %% explained" % num(f.r2 * 100, 1)), ("Years used", str(n), "")])
    res.formula("%s = %s %s x (%s)" % (yn, num(f.a, 4), signed_term(f.b), xn))
    if n < 5:
        res.text("Warning: n is below 5, so the result is not reliable.", "bad")
    if skipped:
        res.note("Years skipped (a value is missing): " + " ".join(map(str, skipped)))
    res.table(["Year", xn, yn], [[str(y), num(a), num(b)] for y, a, b in zip(used, xs, vs)], "Data used", name="Relationship data")
    res.chart(chart_scatter("%s vs %s" % (xn, yn), xs, vs, used, fit=(f.a, f.b), x_name=xn, y_name=yn,
                            text="\n".join("%d: x=%s y=%s" % (y, num(a), num(b)) for y, a, b in zip(used, xs, vs))))
    if predict_x is None and ask_predict and ctx.ui.ask_yes("Predict %s for a chosen x value?" % yn, "Prediction"):
        try:
            predict_x = ctx.ui.ask_number("x value (%s)" % xn, -1e9, 1e9, True, title="Predict")
        except Cancelled:
            predict_x = None
    if predict_x is not None:
        res.text("Predicted %s at x = %s:  %s" % (yn, num(predict_x), num(f.a + f.b * predict_x, 4)), "good")
    res.note("Correlation does not prove causation. Two series can move together by coincidence or because a "
             "third factor drives both.")
    ctx.history("Relationship %s vs %s" % (xn, yn), "Pearson r", "%s (n=%d)" % (num(f.r, 4), n))
    return res
