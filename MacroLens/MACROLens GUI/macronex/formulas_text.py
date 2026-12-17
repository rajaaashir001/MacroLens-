"""formulas_text.py - every formula used by MacroLens, each with its meaning and a worked example."""
from .result import Result

# each group: (key, heading, [(formula, meaning, example), ...])
GDP_FORMULAS = [
    ("Value = Price x Quantity", "value of one sector entry", "10 x 30 = 300"),
    ("GDP = C + I + G + (X - M)", "expenditure approach", "700 + 250 + 200 + (400 - 300) = 1,250"),
    ("Net exports = X - M", "exports minus imports", "400 - 300 = 100"),
    ("Real GDP = sum of (Quantity this year x Base-year price)", "GDP at constant prices", "30 x 8 = 240 for one sector"),
    ("GDP deflator = (Nominal GDP / Real GDP) x 100", "price index from GDP", "(1,250 / 1,000) x 100 = 125"),
    ("Growth % = ((GDP this year - GDP last year) / GDP last year) x 100", "change from the previous year",
     "((1,100 - 1,000) / 1,000) x 100 = 10 %"),
    ("Real GDP growth compares only GDP values with the same base year",
     "two real GDPs with different base years are at different price levels, so no growth is calculated",
     "2021 (base 2015) vs 2020 (base 2015): allowed; vs 2020 (base 2010): N/A"),
    ("GDP per capita = GDP / Population", "GDP per person (GDP in Rs. / (population in millions x 1,000,000) = Rs. per person)",
     "1,250 / 3 = 416.67"),
    ("Component share % = Component / GDP x 100", "contribution to GDP", "700 / 1,250 x 100 = 56 %"),
]

INFLATION_FORMULAS = [
    ("PBS-weighted CPI = sum(Wg x group index) / sum(Wg)", "fixed PBS group weights; group index = average relative",
     "W 60 and 40, indices 115 and 105: 111"),
    ("Custom Laspeyres CPI = sum(Pt x Q0) / sum(P0 x Q0) x 100", "fixed user-defined base quantities",
     "(1,320 / 1,200) x 100 = 110"),
    ("CPI inflation % = ((CPI this year - CPI last year) / CPI last year) x 100", "change in consumer prices",
     "((165 - 150) / 150) x 100 = 10 %"),
    ("Deflator inflation % = ((Deflator this year - last year) / last year) x 100", "change in the GDP deflator",
     "((132 - 120) / 120) x 100 = 10 %"),
    ("Value in year B = Amount x (CPI B / CPI A)", "purchasing power conversion", "1,000 x (165 / 150) = 1,100"),
    ("Real = (1 + Nominal) / (1 + Inflation) - 1", "interest after inflation", "(1.12 / 1.08) - 1 = 3.70 %"),
    ("Nominal = (1 + Real) x (1 + Inflation) - 1", "interest before inflation", "(1.04 x 1.08) - 1 = 12.32 %"),
    ("CPIs of different kinds (PBS, custom, manual) are never mixed",
     "inflation needs two CPIs of the same kind", "PBS 2023 vs manual 2022: N/A"),
]

OTHER_FORMULAS = [
    ("Net taxes T = Tax revenue - Transfers", "taxes after transfers", "300 - 50 = 250"),
    ("Private saving = Y - T - C", "household saving", "1,250 - 250 - 700 = 300"),
    ("Public saving = T - G", "government saving", "250 - 200 = 50"),
    ("National saving = Y - C - G", "private + public saving", "1,250 - 700 - 200 = 350"),
    ("Saving rate % = National saving / GDP x 100", "saving as a share of GDP", "350 / 1,250 x 100 = 28 %"),
    ("Budget balance = Government revenue - Government expenditure", "surplus or deficit", "400 - 450 = -50 (deficit)"),
    ("Trade balance = Exports - Imports", "surplus or deficit", "400 - 300 = 100 (surplus)"),
    ("Trade openness % = (X + M) / GDP x 100", "exposure to trade", "(400 + 300) / 1,250 x 100 = 56 %"),
    ("Investment rate % = I / GDP x 100", "investment share", "250 / 1,250 x 100 = 20 %"),
    ("Government size % = G / GDP x 100", "government share", "200 / 1,250 x 100 = 16 %"),
    ("Misery index = Inflation + Unemployment", "economic hardship", "8 + 6 = 14"),
]

STATS_FORMULAS = [
    ("Mean = sum(x) / n", "average", "(4 + 6 + 8) / 3 = 6"),
    ("Moving-average forecast = average of the last k values", "short-term projection", "(4 + 6 + 8) / 3 = 6"),
    ("Slope b = (n.sum(xy) - sum(x).sum(y)) / (n.sum(x^2) - (sum(x))^2)", "regression slope", "computed from the data"),
    ("Intercept a = mean(y) - b x mean(x)", "regression intercept", "computed from the data"),
    ("Forecast = a + b x year", "regression forecast", "a = -100, b = 0.05, year 2027: 1.35"),
    ("MAE = sum(|actual - predicted|) / n", "mean absolute error", "(1 + 2 + 3) / 3 = 2"),
    ("RMSE = square root of (sum((actual - predicted)^2) / n)", "root mean square error", "sqrt((1 + 4 + 9) / 3) = 2.16"),
    ("Pearson r = (n.sum(xy) - sum(x).sum(y)) / sqrt((n.sum(x^2) - (sum(x))^2) x (n.sum(y^2) - (sum(y))^2))",
     "strength of the linear link, -1 to +1", "0.8 is a strong positive link"),
    ("R-squared = r x r", "share of variation explained", "0.8 x 0.8 = 0.64"),
]

FORMULA_GROUPS = [
    ("gdp", "GDP formulas", GDP_FORMULAS),
    ("inflation", "Inflation formulas", INFLATION_FORMULAS),
    ("other", "Saving, budget and ratio formulas", OTHER_FORMULAS),
    ("stats", "Forecasting and relationship formulas", STATS_FORMULAS),
]

_NOTES = {
    "other": "Y (national income) is approximated by GDP.",
    "stats": "Correlation does not prove causation.",
}


def formulas_result(which="all"):
    keys = [k for k, _h, _r in FORMULA_GROUPS] if which == "all" else [which]
    r = Result("Formulas" if which == "all" else dict((k, h) for k, h, _ in FORMULA_GROUPS)[which],
               "Every formula used by MacroLens", file_base="Formulas_" + which)
    for key, heading, rows in FORMULA_GROUPS:
        if key not in keys:
            continue
        r.heading(heading)
        r.table(["Formula", "Meaning", "Worked example"], [list(x) for x in rows], align=["l", "l", "l"],
                name="Formulas_" + key)
    for key in keys:
        if key in _NOTES:
            r.note(_NOTES[key])
    return r
