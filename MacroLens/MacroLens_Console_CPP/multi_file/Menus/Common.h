#pragma once
// Common.h
// Helpers shared by the menus: choosing a year, asking for a missing number, ranking screen.


// "+ 1.2345" or "- 1.2345", so a negative slope does not print as "+ -1.2345".
inline string signedTerm(double b) {
    if (b < 0) return "- " + money(-b, 4);
    return "+ " + money(b, 4);
}

// Defined later in ReportMenu.h
inline void saveYearSummaryReport(int year);

// Ask for a year. Returns 0 if the user cancels.
inline int askYear(const string& prompt) {
    DynamicArray<int> ys;
    store.years(ys);
    if (ys.size() > 0) {
        cout << "Years with data: ";
        for (int i = 0; i < ys.size(); i++) cout << ys[i] << " ";
        cout << "\n";
    }
    while (true) {
        int y = readInt(prompt + " (1960-2100, 0 = cancel): ", 0, 2100);
        if (y == 0) return 0;
        if (y >= 1960) return y;
        cout << "  The year must be from 1960 to 2100.\n";
    }
}

// If a simple input (population, tax, ...) is missing, ask for it here and save it.
inline bool ensureField(int year, int field, double& v) {
    YearRecord* r = store.find(year);
    if (r != nullptr && r->f[field].has) {
        v = r->f[field].v;
        return true;
    }
    cout << "  " << FIELD_NAME[field] << " for " << year << " is missing.\n";
    if (!askYes("  Enter it now (it will be saved)?")) return false;
    v = readNumber(string("  ") + FIELD_NAME[field] + ": ", FIELD_MIN[field], FIELD_MAX[field],
                   FIELD_MIN_INCLUSIVE[field]);
    store.setField(store.getOrCreate(year), field, v);
    cout << "  Saved.\n";
    return true;
}

// Short text for a GDP calculation result.
inline string gdpText(int year, int mode) {
    double v = 0;
    string w;
    if (gdpOf(store.find(year), mode, v, w)) return money(v);
    return "N/A";
}

// ---------------------------------------------------------------- ranking screen
// Used by GDP Management and Inflation. 'inds' are the indicators the user may rank.
inline void rankingScreen(const string& title, const int inds[], int nInds) {
    cout << "\n" << title << "\nChoose the measure:\n";
    for (int i = 0; i < nInds; i++) cout << "  " << (i + 1) << ". " << IND_NAME[inds[i]] << "\n";
    cout << "  0. Back\n";
    int c = readInt("Choose: ", 0, nInds);
    if (c == 0) return;
    int ind = inds[c - 1];

    DynamicArray<int> ys;
    store.years(ys);
    DynamicArray<YearValue> all;
    int skipped = 0;
    for (int i = 0; i < ys.size(); i++) {
        double v = 0;
        if (indicatorValue(ind, ys[i], v)) {
            YearValue yv;
            yv.year = ys[i];
            yv.value = v;
            all.push_back(yv);
        } else {
            skipped++;
        }
    }
    if (all.size() == 0) {
        cout << "  No year has this value yet (" << IND_NAME[ind] << ").\n";
        return;
    }
    if (skipped > 0) cout << "  " << skipped << " year(s) skipped because the value is missing.\n";

    SortStats stats;
    mergeSort(all, lowToHigh, stats);   // merge sort: O(n log n), stable
    int n = all.size();
    cout << "\nLowest : " << all[0].year << "  (" << money(all[0].value) << ")\n";
    cout << "Highest: " << all[n - 1].year << "  (" << money(all[n - 1].value) << ")\n";

    cout << "\n1. Rank lowest to highest\n2. Rank highest to lowest\n";
    int order = readInt("Choose: ", 1, 2);
    const char* heads[3] = {"Rank", "Year", IND_NAME[ind]};
    Table t;
    t.title = string("RANKING OF YEARS BY ") + IND_NAME[ind] + (order == 1 ? " (lowest first)" : " (highest first)");
    t.setHeaders(3, heads);
    for (int i = 0; i < n; i++) {
        int pos = (order == 1) ? i : n - 1 - i;
        t.addCell(intText(i + 1));
        t.addCell(intText(all[pos].year));
        t.addCell(money(all[pos].value));
    }
    t.showAndOffer("Ranking");
    cout << "Merge sort used " << stats.comparisons << " comparisons.\n";

    int k = readInt("\nTop-K with a min-heap: enter K (0 to skip): ", 0, n);
    if (k > 0) {
        cout << "1. K highest   2. K lowest\n";
        int which = readInt("Choose: ", 1, 2);
        DynamicArray<YearValue> best;
        long comps = 0;
        topK(all, k, which == 1, best, comps);
        cout << "\n" << (which == 1 ? "Top " : "Bottom ") << k << " years (heap comparisons: " << comps << ")\n";
        for (int i = 0; i < best.size(); i++) {
            cout << "  " << (i + 1) << ". " << best[i].year << "  " << money(best[i].value) << "\n";
        }
    }
    store.addHistory(string("Ranking of years by ") + IND_NAME[ind] + " | merge sort | " + intText(n) + " years ranked");
}
