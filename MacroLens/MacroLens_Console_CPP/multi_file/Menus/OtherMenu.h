#pragma once
// OtherMenu.h
// Module 3: Other Economic Analysis (trade, budget, consumption, national saving, ratios, misery index)


// Some analyses need the GDP components. If they are missing, offer to enter GDP by item.
inline bool ensureComponents(int year) {
    double gdp = 0;
    string w;
    YearRecord* r = store.find(year);
    if (r != nullptr && r->nomMode == 2 && nominalGdp(year, gdp, w)) return true;
    cout << "  This analysis needs nominal GDP entered BY ITEM for " << year << " (all five components).\n";
    if (!askYes("  Enter or complete it now?")) return false;
    gdpEntryFlow(0, year);
    r = store.find(year);
    return r != nullptr && r->nomMode == 2 && nominalGdp(year, gdp, w);
}

// ------------------------------------------------------------------ 1. trade balance
inline void tradeBalance() {
    const char* items[] = {"Trade balance for one year", "Trade balance for all years"};
    while (true) {
        int c = showMenu("TRADE BALANCE", items, 2);
        if (c == 0) return;
        if (c == 1) {
            int year = askYear("Year");
            if (year == 0 || !ensureComponents(year)) continue;
            double x = 0, m = 0, gdp = 0;
            string w;
            nominalComp(year, COMP_X, x);
            nominalComp(year, COMP_M, m);
            nominalGdp(year, gdp, w);
            double tb = x - m;
            cout << "\nTrade balance = Exports - Imports = " << money(x) << " - " << money(m) << " = " << money(tb) << " " << store.scaleLabel << "\n";
            cout << (tb > 0 ? "Trade SURPLUS: exports are larger than imports." : (tb < 0 ? "Trade DEFICIT: imports are larger than exports." : "Trade is balanced.")) << "\n";
            cout << "As a share of GDP: " << pctText(true, tb, gdp) << "\n";
            store.addHistory("Trade balance " + intText(year) + " | X - M | " + money(tb));
        } else {
            DynamicArray<int> ys;
            store.years(ys);
            const char* heads[5] = {"Year", "Exports", "Imports", "Trade balance", "% of GDP"};
            Table t;
            t.title = "TRADE BALANCE (" + store.scaleLabel + ")";
            t.setHeaders(5, heads);
            for (int i = 0; i < ys.size(); i++) {
                double x = 0, m = 0, gdp = 0;
                string w;
                bool ok = nominalComp(ys[i], COMP_X, x) && nominalComp(ys[i], COMP_M, m);
                bool gOk = nominalGdp(ys[i], gdp, w);
                t.addCell(intText(ys[i]));
                t.addCell(ok ? money(x) : "N/A");
                t.addCell(ok ? money(m) : "N/A");
                t.addCell(ok ? money(x - m) : "N/A");
                t.addCell(pctText(ok && gOk, x - m, gdp));
            }
            t.showAndOffer("TradeBalance");
        }
    }
}

// ------------------------------------------------------------------ 2. budget balance
inline void budgetBalance() {
    banner("BUDGET BALANCE");
    int year = askYear("Year");
    if (year == 0) return;
    double revenue = 0;
    if (!ensureField(year, F_GOVREV, revenue)) return;
    YearRecord* r = store.find(year);
    double expenditure = 0;
    string basis;
    if (r->f[F_GOVEXP].has) {
        expenditure = r->f[F_GOVEXP].v;
        basis = "typed total government expenditure";
    } else {
        double g = 0;
        if (!nominalComp(year, COMP_G, g)) {
            cout << "  Government expenditure is not available for " << year << ".\n";
            cout << "  1. Type the total expenditure   2. Enter GDP by item (uses Government Spending G)   0. Cancel\n";
            int c = readInt("Choose: ", 0, 2);
            if (c == 0) return;
            if (c == 1) {
                double v = readNonNegative("  Total government expenditure: ");
                store.setField(r, F_GOVEXP, v);
            } else {
                gdpEntryFlow(0, year);
            }
            r = store.find(year);
        }
        if (r->f[F_GOVEXP].has) {
            expenditure = r->f[F_GOVEXP].v;
            basis = "typed total government expenditure";
        } else if (nominalComp(year, COMP_G, expenditure)) {
            basis = "based on government purchases (G) from GDP";
        } else {
            cout << "  Still not available.\n";
            return;
        }
    }
    double balance = revenue - expenditure;
    cout << "\nBudget balance = Government revenue - Government expenditure\n";
    cout << "               = " << money(revenue) << " - " << money(expenditure) << " = " << money(balance) << "\n";
    cout << "Expenditure basis: " << basis << ".\n";
    cout << (balance > 0 ? "Budget SURPLUS." : (balance < 0 ? "Budget DEFICIT." : "The budget is balanced.")) << "\n";
    double gdp = 0;
    string w;
    if (nominalGdp(year, gdp, w)) cout << "As a share of GDP: " << pctText(true, balance, gdp) << "\n";
    store.addHistory("Budget balance " + intText(year) + " | revenue - expenditure | " + money(balance));
}

// ------------------------------------------------------------------ 3. consumption analysis
inline void consumptionAnalysis() {
    const char* items[] = {"Consumption analysis for one year", "Compare consumption across years"};
    while (true) {
        int c = showMenu("CONSUMPTION ANALYSIS", items, 2);
        if (c == 0) return;
        if (c == 1) {
            int year = askYear("Year");
            if (year == 0 || !ensureComponents(year)) continue;
            double gdp = 0, cons = 0;
            string w;
            nominalGdp(year, gdp, w);
            nominalComp(year, COMP_C, cons);
            YearRecord* r = store.find(year);
            cout << "\nYear: " << year << "    Country: Pakistan\n";
            cout << "Total GDP        : " << money(gdp) << " " << store.scaleLabel << "\n";
            cout << "Consumption      : " << money(cons) << "\n";
            cout << "Consumption % GDP: " << pctText(true, cons, gdp) << "\n";
            cout << "\n  " << padR("Item (sector)", 20) << padL("Value", 14) << padL("% of consumption", 20) << "\n";
            for (LinkedList<Entry>::Node* p = r->nomItems[COMP_C].first(); p != nullptr; p = p->next) {
                cout << "  " << padR(p->data.sector, 20) << padL(money(p->data.value()), 14) << padL(pctText(true, p->data.value(), cons), 20) << "\n";
            }
            store.addHistory("Consumption analysis " + intText(year) + " | C / GDP | " + pctText(true, cons, gdp));
        } else {
            DynamicArray<int> ys;
            store.years(ys);
            const char* heads[4] = {"Year", "GDP", "Consumption", "C % of GDP"};
            Table t;
            t.title = "CONSUMPTION BY YEAR (" + store.scaleLabel + ")";
            t.setHeaders(4, heads);
            for (int i = 0; i < ys.size(); i++) {
                double gdp = 0, cons = 0;
                string w;
                bool gOk = nominalGdp(ys[i], gdp, w);
                bool cOk = nominalComp(ys[i], COMP_C, cons);
                t.addCell(intText(ys[i]));
                t.addCell(gOk ? money(gdp) : "N/A");
                t.addCell(cOk ? money(cons) : "N/A");
                t.addCell(pctText(gOk && cOk, cons, gdp));
            }
            t.showAndOffer("Consumption");
        }
    }
}

// ------------------------------------------------------------------ 4. national saving
inline void nationalSavingScreen() {
    banner("NATIONAL SAVING ANALYSIS");
    int year = askYear("Year");
    if (year == 0) return;
    double tax = 0, transfers = 0;
    cout << "Net taxes T = tax revenue - transfers (enter 0 for transfers if there are none).\n";
    if (!ensureField(year, F_TAX, tax)) return;
    if (!ensureField(year, F_TRANS, transfers)) return;
    SavingResult s;
    string missing;
    if (!nationalSaving(year, s, missing)) {
        YearRecord* r = store.find(year);
        if (r != nullptr && r->nomMode != 2) {
            if (askYes("  Consumption and government spending need GDP entered by item. Enter it now?")) gdpEntryFlow(0, year);
        } else {
            cout << "  Missing: " << missing << "\n";
            if (askYes("  Complete the GDP items now?")) gdpEntryFlow(0, year);
        }
        if (!nationalSaving(year, s, missing)) {
            cout << "  Cannot calculate yet. Missing: " << missing << "\n";
            return;
        }
    }
    cout << "\nYear " << year << " (GDP is used as a proxy for national income Y)\n";
    cout << "  Net taxes T       = " << money(s.tax) << " - " << money(s.transfers) << " = " << money(s.T) << "\n";
    cout << "  Private saving    = Y - T - C = " << money(s.Y) << " - " << money(s.T) << " - " << money(s.C) << " = " << money(s.privateSaving) << "\n";
    cout << "  Public saving     = T - G     = " << money(s.T) << " - " << money(s.G) << " = " << money(s.publicSaving) << "\n";
    cout << "  National saving   = Y - C - G = " << money(s.Y) << " - " << money(s.C) << " - " << money(s.G) << " = " << money(s.nationalSaving) << "\n";
    cout << "  Saving rate       = National saving / GDP x 100 = " << money(s.rate) << " %\n";
    if (s.publicSaving < 0) cout << "  Public saving is negative: the government is spending more than it collects in net taxes.\n";
    store.addHistory("National saving " + intText(year) + " | Y - C - G | " + money(s.nationalSaving) + " (rate " + money(s.rate) + " %)");
}

// ------------------------------------------------------------------ 5. ratios
inline void ratiosScreen() {
    banner("ECONOMIC RATIOS");
    int year = askYear("Year");
    if (year == 0 || !ensureComponents(year)) return;
    double gdp = 0, x = 0, m = 0, inv = 0, g = 0;
    string w;
    nominalGdp(year, gdp, w);
    nominalComp(year, COMP_X, x);
    nominalComp(year, COMP_M, m);
    nominalComp(year, COMP_I, inv);
    nominalComp(year, COMP_G, g);
    cout << "\nRatios for " << year << " (GDP = " << money(gdp) << ")\n";
    cout << "  Trade openness  = (X + M) / GDP x 100 = " << pctText(true, x + m, gdp) << "\n";
    cout << "  Investment rate = I / GDP x 100       = " << pctText(true, inv, gdp) << "\n";
    cout << "  Government size = G / GDP x 100       = " << pctText(true, g, gdp) << "\n";
}

// ------------------------------------------------------------------ 6. misery index
inline void miseryIndex() {
    banner("MISERY INDEX");
    int year = askYear("Year");
    if (year == 0) return;
    cout << "Inflation from: 1. CPI   2. GDP deflator\n";
    int method = readInt("Choose: ", 1, 2);
    double now = 0, before = 0;
    bool ok = (method == 1) ? (ensureCpi(year, now) && ensureCpi(year - 1, before))
                            : (ensureDeflator(year, now) && ensureDeflator(year - 1, before));
    if (!ok) return;
    if (method == 1 && !sameCpiKind(year, year - 1)) return;
    if (before == 0) { cout << "  The previous value is zero.\n"; return; }
    double infl = (now - before) / before * 100.0;
    double unemp = 0;
    if (!ensureField(year, F_UNEMP, unemp)) return;
    cout << "\nMisery index = inflation + unemployment = " << money(infl) << " + " << money(unemp) << " = " << money(infl + unemp) << "\n";
    cout << "A higher value means more economic hardship for households.\n";
    store.addHistory("Misery index " + intText(year) + " | inflation + unemployment | " + money(infl + unemp));
}

// ------------------------------------------------------------------ module menu
inline void otherMenu() {
    const char* items[] = {"Trade Balance", "Budget Balance", "Consumption Analysis", "National Saving Analysis",
                           "Economic Ratios", "Misery Index"};
    while (true) {
        int c = showMenu("OTHER ECONOMIC ANALYSIS", items, 6);
        if (c == 0) return;
        if (c == 1) tradeBalance();
        else if (c == 2) budgetBalance();
        else if (c == 3) consumptionAnalysis();
        else if (c == 4) nationalSavingScreen();
        else if (c == 5) ratiosScreen();
        else if (c == 6) miseryIndex();
    }
}
