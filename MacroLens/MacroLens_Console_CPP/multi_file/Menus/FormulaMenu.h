#pragma once
// FormulaMenu.h
// Module 10: Formulas - a read-only list of every formula the program uses.


inline void formulaLine(const string& formula, const string& meaning, const string& example) {
    cout << "  " << formula << "\n";
    cout << "      Meaning: " << meaning << "\n";
    cout << "      Example: " << example << "\n\n";
}

inline void formulasGdp() {
    banner("GDP FORMULAS");
    cout << "\n";
    formulaLine("Value = Price x Quantity", "value of one sector entry", "10 x 30 = 300");
    formulaLine("GDP = C + I + G + (X - M)", "expenditure approach", "700 + 250 + 200 + (400 - 300) = 1,250");
    formulaLine("Net exports = X - M", "exports minus imports", "400 - 300 = 100");
    formulaLine("Real GDP = sum of (Quantity this year x Base-year price)", "GDP at constant prices", "30 x 8 = 240 for one sector");
    formulaLine("GDP deflator = (Nominal GDP / Real GDP) x 100", "price index from GDP", "(1,250 / 1,000) x 100 = 125");
    formulaLine("Growth % = ((GDP this year - GDP last year) / GDP last year) x 100", "change from the previous year", "((1,100 - 1,000) / 1,000) x 100 = 10 %");
    formulaLine("GDP per capita = GDP / (Population x 1,000,000)", "GDP per person in Rs. (population typed in millions)", "31.8 trillion / (234 million x 1,000,000) = Rs. 135,897");
    formulaLine("Component share % = Component / GDP x 100", "contribution to GDP", "700 / 1,250 x 100 = 56 %");
}

inline void formulasInflation() {
    banner("INFLATION FORMULAS");
    cout << "\n";
    formulaLine("PBS-weighted CPI = sum(Wg x group index) / sum(Wg)", "fixed PBS group weights; group index = average relative", "W 60 and 40, indices 115 and 105: 111");
    formulaLine("Custom Laspeyres CPI = sum(Pt x Q0) / sum(P0 x Q0) x 100", "fixed user-defined base quantities", "(1,320 / 1,200) x 100 = 110");
    formulaLine("CPI inflation % = ((CPI this year - CPI last year) / CPI last year) x 100", "change in consumer prices", "((165 - 150) / 150) x 100 = 10 %");
    formulaLine("Deflator inflation % = ((Deflator this year - last year) / last year) x 100", "change in the GDP deflator", "((132 - 120) / 120) x 100 = 10 %");
    formulaLine("Value in year B = Amount x (CPI B / CPI A)", "purchasing power conversion", "1,000 x (165 / 150) = 1,100");
    formulaLine("Real = (1 + Nominal) / (1 + Inflation) - 1", "interest after inflation", "(1.12 / 1.08) - 1 = 3.70 %");
    formulaLine("Nominal = (1 + Real) x (1 + Inflation) - 1", "interest before inflation", "(1.04 x 1.08) - 1 = 12.32 %");
}

inline void formulasOther() {
    banner("SAVING, BUDGET AND RATIO FORMULAS");
    cout << "\n";
    formulaLine("Net taxes T = Tax revenue - Transfers", "taxes after transfers", "300 - 50 = 250");
    formulaLine("Private saving = Y - T - C", "household saving", "1,250 - 250 - 700 = 300");
    formulaLine("Public saving = T - G", "government saving", "250 - 200 = 50");
    formulaLine("National saving = Y - C - G", "private + public saving", "1,250 - 700 - 200 = 350");
    formulaLine("Saving rate % = National saving / GDP x 100", "saving as a share of GDP", "350 / 1,250 x 100 = 28 %");
    formulaLine("Budget balance = Government revenue - Government expenditure", "surplus or deficit", "400 - 450 = -50 (deficit)");
    formulaLine("Trade balance = Exports - Imports", "surplus or deficit", "400 - 300 = 100 (surplus)");
    formulaLine("Trade openness % = (X + M) / GDP x 100", "exposure to trade", "(400 + 300) / 1,250 x 100 = 56 %");
    formulaLine("Investment rate % = I / GDP x 100", "investment share", "250 / 1,250 x 100 = 20 %");
    formulaLine("Government size % = G / GDP x 100", "government share", "200 / 1,250 x 100 = 16 %");
    formulaLine("Misery index = Inflation + Unemployment", "economic hardship", "8 + 6 = 14");
    cout << "  Note: Y (national income) is approximated by GDP.\n";
}

inline void formulasStats() {
    banner("RELATIONSHIP FORMULAS");
    cout << "\n";
    formulaLine("Mean = sum(x) / n", "average", "(4 + 6 + 8) / 3 = 6");
    formulaLine("Slope b = (n.sum(xy) - sum(x).sum(y)) / (n.sum(x^2) - (sum(x))^2)", "regression slope", "computed from the data");
    formulaLine("Intercept a = mean(y) - b x mean(x)", "regression intercept", "computed from the data");
    formulaLine("Pearson r = (n.sum(xy) - sum(x).sum(y)) / sqrt((n.sum(x^2) - (sum(x))^2) x (n.sum(y^2) - (sum(y))^2))", "strength of the linear link, -1 to +1", "0.8 is a strong positive link");
    formulaLine("R-squared = r x r", "share of variation explained", "0.8 x 0.8 = 0.64");
    cout << "  Correlation does not prove causation.\n";
}

inline void formulaMenu() {
    const char* items[] = {"GDP formulas", "Inflation formulas", "Saving, budget and ratios", "Relationships (correlation, regression)", "Show all"};
    while (true) {
        int c = showMenu("FORMULAS", items, 5);
        if (c == 0) return;
        if (c == 1 || c == 5) formulasGdp();
        if (c == 2 || c == 5) formulasInflation();
        if (c == 3 || c == 5) formulasOther();
        if (c == 4 || c == 5) formulasStats();
    }
}
