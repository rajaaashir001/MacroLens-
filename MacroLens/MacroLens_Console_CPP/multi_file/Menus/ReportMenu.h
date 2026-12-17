#pragma once
// ReportMenu.h
// Module 9: Reports. Every report is written to any output stream, so the same code
// writes the report file (ofstream) and shows it on the screen (cout).
// A report never asks questions and never prints 0.00 or NaN for missing data.


const int RW = 82;   // report width

inline void rptTitle(ostream& out, const string& title, int year) {
    out << rep('=', RW) << "\n";
    int space = (RW - (int)title.size()) / 2;
    if (space < 0) space = 0;
    out << rep(' ', space) << title << "\n";
    out << rep('=', RW) << "\n";
    out << "Country: Pakistan      Year: " << year << "\n";
    out << "Generated: " << nowText() << "      Unit: " << store.scaleLabel << "\n";
    out << rep('-', RW) << "\n";
}

inline void rptSection(ostream& out, const string& name) {
    out << "\n" << name << "\n" << rep('-', RW) << "\n";
}

inline void rptLine(ostream& out, const string& label, const string& value, const string& note = "") {
    out << "  " << padR(label, 34) << padL(value, 16);
    if (!note.empty()) out << "   " << note;
    out << "\n";
}

// ------------------------------------------------------------------ nominal / real GDP report
inline void writeGdpReport(ostream& out, int year, int mode) {
    string name = (mode == 0) ? "NOMINAL GDP REPORT" : "REAL GDP REPORT";
    rptTitle(out, "MACROLENS - " + name, year);
    YearRecord* r = store.find(year);
    if (r == nullptr || store.modeOf(r, mode) == 0) {
        out << "\nNo data entered for this year.\n\n" << rep('=', RW) << "\n";
        return;
    }
    int m = store.modeOf(r, mode);
    out << "Entry mode: " << (m == 1 ? "full amount" : "by sector");
    if (mode == 1) out << "      Base year: " << (r->realBase > 0 ? intText(r->realBase) : "not stated");
    out << "\n";

    string w;
    double gdp = 0, v;
    bool gdpOk = gdpOf(r, mode, gdp, w);

    rptSection(out, "SUMMARY");
    rptLine(out, mode == 0 ? "Nominal GDP" : "Real GDP", gdpOk ? money(gdp) : "N/A", gdpOk ? "" : "(" + w + ")");
    rptLine(out, "Population (millions)", r->f[F_POP].has ? money(r->f[F_POP].v) : "N/A");
    rptLine(out, "GDP per capita", perCapita(year, mode, v, w) ? money(v) : "N/A");
    rptLine(out, "Growth over " + intText(year - 1), gdpGrowth(year, mode, v, w) ? money(v) + " %" : "N/A");
    rptLine(out, "GDP deflator", deflatorOf(year, v, w) ? money(v) : "N/A");

    if (m == 2) {
        rptSection(out, "COMPONENTS");
        out << "  " << padR("Component", 30) << padL("Amount", 16) << padL("% of GDP", 14) << "\n";
        for (int c = 0; c < NCOMP; c++) {
            double t = 0;
            bool ok = compTotal(r, mode, c, t);
            out << "  " << padR(COMP_NAME[c], 30) << padL(ok ? money(t) : "N/A", 16) << padL(pctText(ok && gdpOk, t, gdp), 14) << "\n";
        }
        double x = 0, mm = 0;
        if (compTotal(r, mode, COMP_X, x) && compTotal(r, mode, COMP_M, mm)) {
            out << "  " << padR("Net exports (X - M)", 30) << padL(money(x - mm), 16) << padL(pctText(gdpOk, x - mm, gdp), 14) << "\n";
        }
        for (int c = 0; c < NCOMP; c++) {
            rptSection(out, string(COMP_NAME[c]) + " - sectors");
            LinkedList<Entry>& list = store.items(r, mode, c);
            if (list.size() == 0) {
                bool zero = (mode == 0) ? r->nomZero[c] : r->realZero[c];
                out << (zero ? "  Marked as zero.\n" : "  No data entered.\n");
                continue;
            }
            double total = listTotal(list);
            out << "  " << padR("Sector", 31) << padL(mode == 0 ? "Price" : "Base price", 11) << padL("Qty", 17)
                << padL("Value", 17) << padL("% of comp.", 12) << "\n";
            for (LinkedList<Entry>::Node* p = list.first(); p != nullptr; p = p->next) {
                out << "  " << padR(p->data.sector, 31) << padL(money(p->data.price), 11) << padL(money(p->data.qty), 17)
                    << padL(money(p->data.value()), 17) << padL(pctText(true, p->data.value(), total), 12) << "\n";
            }
            out << "  " << padR("Total", 59) << padL(money(total), 17) << padL("100.00 %", 12) << "\n";
        }
    }

    rptSection(out, "INTERPRETATION");
    bool said = false;
    if (m == 2 && gdpOk && gdp != 0) {
        int big = -1;
        double bigVal = 0;
        for (int c = 0; c < 3; c++) {
            double t = 0;
            if (compTotal(r, mode, c, t) && (big < 0 || t > bigVal)) { big = c; bigVal = t; }
        }
        if (big >= 0) {
            out << "  " << COMP_NAME[big] << " is the largest component at " << money(bigVal / gdp * 100) << " % of GDP.\n";
            said = true;
        }
    }
    if (gdpGrowth(year, mode, v, w)) {
        out << "  GDP " << (v >= 0 ? "grew" : "fell") << " by " << money(v < 0 ? -v : v) << " % compared with " << (year - 1) << ".\n";
        said = true;
    }
    if (!said) out << "  Not enough data for an interpretation.\n";

    rptSection(out, "DATA NOTES");
    bool note = false;
    if (!gdpOk) { out << "  " << (mode == 0 ? "Nominal" : "Real") << " GDP cannot be calculated: " << w << ".\n"; note = true; }
    if (!r->f[F_POP].has) { out << "  Population not entered, so GDP per capita is N/A.\n"; note = true; }
    if (!gdpGrowth(year, mode, v, w)) { out << "  Growth is N/A (" << w << ").\n"; note = true; }
    if (mode == 0 && store.modeOf(r, 1) == 0) { out << "  Real GDP not entered for this year.\n"; note = true; }
    if (mode == 1 && store.modeOf(r, 0) == 0) { out << "  Nominal GDP not entered for this year.\n"; note = true; }
    if (!note) out << "  No missing data.\n";

    rptSection(out, "FORMULAS USED");
    out << "  GDP = C + I + G + (X - M)\n";
    out << "  Value = Price x Quantity\n";
    if (mode == 1) out << "  Real GDP = sum (Quantity this year x Base-year price)\n";
    out << "  GDP per capita = GDP / (Population x 1,000,000)\n";
    out << "  Growth % = (GDP this year - GDP last year) / GDP last year x 100\n";
    out << "\n" << rep('=', RW) << "\n";
}

// ------------------------------------------------------------------ both
inline void writeBothReport(ostream& out, int year) {
    writeGdpReport(out, year, 0);
    out << "\n\n";
    writeGdpReport(out, year, 1);
    out << "\n\n";
    rptTitle(out, "MACROLENS - NOMINAL AND REAL GDP", year);
    string w;
    double n = 0, re = 0, d = 0;
    rptLine(out, "Nominal GDP", nominalGdp(year, n, w) ? money(n) : "N/A");
    rptLine(out, "Real GDP", realGdp(year, re, w) ? money(re) : "N/A");
    rptLine(out, "GDP deflator", deflatorOf(year, d, w) ? money(d) : "N/A", "(nominal / real x 100)");
    double g1 = 0, g2 = 0;
    rptLine(out, "Nominal growth", gdpGrowth(year, 0, g1, w) ? money(g1) + " %" : "N/A");
    rptLine(out, "Real growth", gdpGrowth(year, 1, g2, w) ? money(g2) + " %" : "N/A");
    out << rep('=', RW) << "\n";
}

// ------------------------------------------------------------------ inflation report
inline void writeInflationReport(ostream& out, int year) {
    rptTitle(out, "MACROLENS - INFLATION REPORT", year);
    string w;
    double v = 0, now = 0, before = 0;
    YearRecord* r = store.find(year);
    if (r == nullptr) {
        out << "\nNo data entered for this year.\n\n" << rep('=', RW) << "\n";
        return;
    }
    rptSection(out, "CPI INFLATION");
    int srcNow = SRC_NONE, srcBefore = SRC_NONE;
    bool a = cpiOfSrc(year, now, w, srcNow);
    rptLine(out, "CPI " + intText(year), a ? money(now) : "N/A", a ? "(" + srcName(srcNow) + ")" : "(" + w + ")");
    bool b = cpiOfSrc(year - 1, before, w, srcBefore);
    rptLine(out, "CPI " + intText(year - 1), b ? money(before) : "N/A", b ? "(" + srcName(srcBefore) + ")" : "");
    if (a && b && srcNow == srcBefore && before != 0) {
        double rate = (now - before) / before * 100.0;
        out << "  Inflation = ((" << money(now) << " - " << money(before) << ") / " << money(before) << ") x 100 = " << money(rate) << " %\n";
    } else if (a && b && srcNow != srcBefore) {
        out << "  CPI inflation: N/A (the two CPIs are of different kinds)\n";
    } else {
        out << "  CPI inflation: N/A\n";
    }

    rptSection(out, "GDP DEFLATOR INFLATION");
    a = deflatorOf(year, now, w);
    rptLine(out, "Deflator " + intText(year), a ? money(now) : "N/A");
    b = deflatorOf(year - 1, before, w);
    rptLine(out, "Deflator " + intText(year - 1), b ? money(before) : "N/A");
    if (a && b && before != 0) {
        double rate = (now - before) / before * 100.0;
        out << "  Inflation = ((" << money(now) << " - " << money(before) << ") / " << money(before) << ") x 100 = " << money(rate) << " %\n";
    } else {
        out << "  Deflator inflation: N/A\n";
    }

    if (a && srcNow == SRC_CUSTOM) {
        rptSection(out, "CUSTOM LASPEYRES CALCULATION (base year " + intText(store.basketBase) + ")");
        out << "  " << padR("Item", 18) << padL("Q0", 9) << padL("P0", 9) << padL("Pt", 9) << "\n";
        for (LinkedList<BasketItem>::Node* p = store.basket.first(); p != nullptr; p = p->next) {
            double price = p->data.basePrice;
            if (year != store.basketBase) basketPriceOf(r, p->data.name, price);
            out << "  " << padR(p->data.name, 18) << padL(money(p->data.qty), 9) << padL(money(p->data.basePrice), 9) << padL(money(price), 9) << "\n";
        }
        out << "  CPI = sum(Pt x Q0) / sum(P0 x Q0) x 100. Q0 is user-defined (not an official PBS quantity).\n";
    } else if (a && srcNow == SRC_PBS) {
        PbsResult res;
        string w3;
        if (cpiPbs(r, res, w3)) {
            rptSection(out, "PBS-WEIGHTED CALCULATION (base year " + intText(store.pbsBaseYear) + ")");
            out << "  Fixed official PBS 2015-16 national group weights. Items available: " << res.used << " of " << N_ITEMS
                << ", missing prices: " << res.missing << ", groups with prices: " << res.groupsUsed << " of " << NGROUPS << "\n";
        }
    }

    rptSection(out, "ALL YEARS (CPI inflation %)");
    DynamicArray<int> ys;
    store.years(ys);
    int count = 0, hiYear = 0, loYear = 0;
    double hi = 0, lo = 0;
    for (int i = 0; i < ys.size(); i++) {
        if (!cpiInflation(ys[i], v, w)) continue;
        count++;
        out << "  " << ys[i] << "   " << padL(money(v), 10) << " %\n";
        if (count == 1 || v > hi) { hi = v; hiYear = ys[i]; }
        if (count == 1 || v < lo) { lo = v; loYear = ys[i]; }
    }
    if (count == 0) out << "  No CPI inflation values available.\n";
    else {
        out << "  Highest: " << hiYear << " (" << money(hi) << " %)   Lowest: " << loYear << " (" << money(lo) << " %)\n";
    }
    rptSection(out, "FORMULAS USED");
    out << "  Inflation % = (Price index this year - last year) / last year x 100\n";
    out << "  Deflator = Nominal GDP / Real GDP x 100\n";
    out << "  PBS-weighted CPI = sum(Wg x group index) / sum(Wg)\n";
    out << "  Custom Laspeyres CPI = sum(Pt x Q0) / sum(P0 x Q0) x 100\n";
    out << "\n" << rep('=', RW) << "\n";
}

// ------------------------------------------------------------------ other analysis report
inline void writeOtherReport(ostream& out, int year) {
    rptTitle(out, "MACROLENS - OTHER ANALYSIS REPORT", year);
    YearRecord* r = store.find(year);
    if (r == nullptr) {
        out << "\nNo data entered for this year.\n\n" << rep('=', RW) << "\n";
        return;
    }
    string w;
    double gdp = 0, x, m, c, inv, g;
    bool gOk = nominalGdp(year, gdp, w);
    rptSection(out, "TRADE BALANCE");
    if (nominalComp(year, COMP_X, x) && nominalComp(year, COMP_M, m)) {
        rptLine(out, "Exports", money(x));
        rptLine(out, "Imports", money(m));
        rptLine(out, "Trade balance (X - M)", money(x - m), x - m >= 0 ? "surplus" : "deficit");
        rptLine(out, "% of GDP", pctText(gOk, x - m, gdp));
    } else out << "  N/A (needs GDP entered by sector)\n";

    rptSection(out, "BUDGET BALANCE");
    if (r->f[F_GOVREV].has) {
        double exp = 0;
        string basis;
        bool ok = false;
        if (r->f[F_GOVEXP].has) { exp = r->f[F_GOVEXP].v; basis = "typed total expenditure"; ok = true; }
        else if (nominalComp(year, COMP_G, exp)) { basis = "government purchases (G) from GDP"; ok = true; }
        if (ok) {
            rptLine(out, "Government revenue", money(r->f[F_GOVREV].v));
            rptLine(out, "Government expenditure", money(exp), basis);
            rptLine(out, "Budget balance", money(r->f[F_GOVREV].v - exp), r->f[F_GOVREV].v - exp >= 0 ? "surplus" : "deficit");
            rptLine(out, "% of GDP", pctText(gOk, r->f[F_GOVREV].v - exp, gdp));
        } else out << "  N/A (expenditure not available)\n";
    } else out << "  N/A (government revenue not entered)\n";

    rptSection(out, "CONSUMPTION");
    if (nominalComp(year, COMP_C, c)) {
        rptLine(out, "Consumption", money(c));
        rptLine(out, "% of GDP", pctText(gOk, c, gdp));
    } else out << "  N/A\n";

    rptSection(out, "NATIONAL SAVING");
    SavingResult s;
    string missing;
    if (nationalSaving(year, s, missing)) {
        rptLine(out, "Net taxes T", money(s.T));
        rptLine(out, "Private saving (Y - T - C)", money(s.privateSaving));
        rptLine(out, "Public saving (T - G)", money(s.publicSaving));
        rptLine(out, "National saving (Y - C - G)", money(s.nationalSaving));
        rptLine(out, "Saving rate", money(s.rate) + " %");
        out << "  GDP is used as a proxy for national income.\n";
    } else out << "  N/A. Missing: " << missing << "\n";

    rptSection(out, "RATIOS");
    if (gOk && nominalComp(year, COMP_X, x) && nominalComp(year, COMP_M, m) && nominalComp(year, COMP_I, inv) && nominalComp(year, COMP_G, g)) {
        rptLine(out, "Trade openness (X + M) / GDP", pctText(true, x + m, gdp));
        rptLine(out, "Investment rate I / GDP", pctText(true, inv, gdp));
        rptLine(out, "Government size G / GDP", pctText(true, g, gdp));
    } else out << "  N/A\n";
    out << "\n" << rep('=', RW) << "\n";
}

// ------------------------------------------------------------------ year profile
inline void profileLine(ostream& out, const string& name, const string& unit, bool ok, double v, const string& status) {
    out << "  " << padR(name, 30) << padL(ok ? money(v) : "N/A", 18) << "  " << padR(unit, 16) << (ok ? status : "missing") << "\n";
}

inline void writeProfileReport(ostream& out, int year) {
    rptTitle(out, "MACROLENS - YEAR PROFILE", year);
    YearRecord* r = store.find(year);
    if (r == nullptr) {
        out << "\nNo data entered for this year.\n\n" << rep('=', RW) << "\n";
        return;
    }
    string w;
    double v = 0;
    out << "  " << padR("Indicator", 30) << padL("Value", 18) << "  " << padR("Unit", 16) << "Status\n";
    out << rep('-', RW) << "\n";
    string gdpStatus = (r->nomMode == 1) ? "entered" : "calculated";
    profileLine(out, "Nominal GDP", store.scaleLabel, nominalGdp(year, v, w), v, gdpStatus);
    profileLine(out, "Real GDP", store.scaleLabel, realGdp(year, v, w), v, (r->realMode == 1) ? "entered" : "calculated");
    profileLine(out, "Nominal GDP growth", "%", gdpGrowth(year, 0, v, w), v, "calculated");
    profileLine(out, "Real GDP growth", "%", gdpGrowth(year, 1, v, w), v, "calculated");
    profileLine(out, "GDP per capita (nominal)", "Rs. per person", perCapita(year, 0, v, w), v, "calculated");
    profileLine(out, "CPI", "index", cpiOf(year, v, w), v, r->f[F_CPI].has ? "entered" : "calculated");
    profileLine(out, "CPI inflation", "%", cpiInflation(year, v, w), v, "calculated");
    profileLine(out, "GDP deflator", "index", deflatorOf(year, v, w), v, r->f[F_DEFL].has ? "entered" : "calculated");
    profileLine(out, "Deflator inflation", "%", deflatorInflation(year, v, w), v, "calculated");
    for (int c = 0; c < 3; c++) {
        profileLine(out, COMP_NAME[c], store.scaleLabel, nominalComp(year, c, v), v, "calculated");
    }
    profileLine(out, "Net exports (X - M)", store.scaleLabel, netExports(year, v), v, "calculated");
    SavingResult s;
    string missing;
    bool sOk = nationalSaving(year, s, missing);
    profileLine(out, "Private saving", store.scaleLabel, sOk, s.privateSaving, "calculated");
    profileLine(out, "Public saving", store.scaleLabel, sOk, s.publicSaving, "calculated");
    profileLine(out, "National saving", store.scaleLabel, sOk, s.nationalSaving, "calculated");
    profileLine(out, "Population", "millions", r->f[F_POP].has, r->f[F_POP].v, "entered");
    profileLine(out, "Unemployment", "%", r->f[F_UNEMP].has, r->f[F_UNEMP].v, "entered");
    out << rep('=', RW) << "\n";
}

// ------------------------------------------------------------------ choosing and saving
enum { RP_NOM = 0, RP_REAL, RP_BOTH, RP_INFL, RP_OTHER, RP_PROFILE };

inline void writeOneReport(ostream& out, int kind, int year) {
    if (kind == RP_NOM) writeGdpReport(out, year, 0);
    else if (kind == RP_REAL) writeGdpReport(out, year, 1);
    else if (kind == RP_BOTH) writeBothReport(out, year);
    else if (kind == RP_INFL) writeInflationReport(out, year);
    else if (kind == RP_OTHER) writeOtherReport(out, year);
    else writeProfileReport(out, year);
}

inline void writeReports(ostream& out, int kind, int year) {
    if (year != 0) {
        writeOneReport(out, kind, year);
        return;
    }
    DynamicArray<int> ys;
    store.years(ys);
    if (ys.size() == 0) out << "No data entered yet.\n";
    for (int i = 0; i < ys.size(); i++) {
        writeOneReport(out, kind, ys[i]);
        out << "\n\n";
    }
}

inline bool saveReport(int kind, int year, const string& baseName) {
    string file = baseName + (year == 0 ? "_AllYears" : "_" + intText(year)) + "_" + fileStamp() + ".txt";
    std::ofstream out(file.c_str());
    if (!out) {
        cout << "  Could not create the file " << file << ".\n";
        return false;
    }
    writeReports(out, kind, year);
    out.flush();
    if (!out) {
        cout << "  Writing the file failed. The report was NOT saved.\n";
        return false;
    }
    out.close();
    std::ofstream index("reports_index.txt", std::ios::app);
    if (index) index << file << "\n";
    cout << "  Report saved as " << file << "\n";
    store.addHistory("Report saved | " + file);
    return true;
}

inline void saveYearSummaryReport(int year) {
    saveReport(RP_PROFILE, year, "YearProfile");
}

inline void reportMenu() {
    const char* items[] = {"Nominal GDP Report", "Real GDP Report", "Nominal and Real GDP Report", "Inflation Report",
                           "Other Analysis Report (trade, budget, saving)", "Economic Year Profile",
                           "Calculation History", "Saved Reports List"};
    const char* names[6] = {"NominalGDP", "RealGDP", "NominalAndRealGDP", "Inflation", "OtherAnalysis", "YearProfile"};
    while (true) {
        int c = showMenu("REPORTS", items, 8);
        if (c == 0) return;
        if (c <= 6) {
            int kind = c - 1;
            cout << "1. One year   2. All years\n";
            int year = 0;
            if (readInt("Choose: ", 1, 2) == 1) {
                year = askYear("Year");
                if (year == 0) continue;
            }
            if (saveReport(kind, year, names[kind]) && askYes("Show the report on the screen?")) {
                cout << "\n";
                writeReports(cout, kind, year);
            }
        } else if (c == 7) {
            cout << "\nCALCULATION HISTORY (date and time | calculation | formula | result)\n" << rep('-', RW) << "\n";
            if (store.history.size() == 0) cout << "  No calculations logged yet.\n";
            for (LinkedList<string>::Node* p = store.history.first(); p != nullptr; p = p->next) cout << "  " << p->data << "\n";
            cout << "(The history is also stored in " << HISTORY_FILE << ".)\n";
        } else {
            std::ifstream in("reports_index.txt");
            cout << "\nSAVED REPORTS\n";
            if (!in) cout << "  No reports saved yet.\n";
            else {
                string lineText;
                int n = 0;
                while (std::getline(in, lineText)) {
                    if (trim(lineText).empty()) continue;
                    n++;
                    cout << "  " << n << ". " << lineText << "\n";
                }
            }
        }
    }
}
