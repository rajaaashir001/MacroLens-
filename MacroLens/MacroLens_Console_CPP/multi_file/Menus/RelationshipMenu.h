#pragma once
// RelationshipMenu.h
// Module 4: Relationship Analysis


// ================================================================== Relationship analysis
inline string strengthLabel(double r) {
    double a = r < 0 ? -r : r;
    if (a < 0.3) return "weak";
    if (a <= 0.7) return "moderate";
    return "strong";
}

// Simple text scatter plot with the regression line drawn with dots.
inline void scatterPlot(double* x, double* y, int n, const Fit& f) {
    const int W = 50, H = 15;
    double minX = x[0], maxX = x[0], minY = y[0], maxY = y[0];
    for (int i = 1; i < n; i++) {
        if (x[i] < minX) minX = x[i];
        if (x[i] > maxX) maxX = x[i];
        if (y[i] < minY) minY = y[i];
        if (y[i] > maxY) maxY = y[i];
    }
    if (maxX == minX) { minX -= 1; maxX += 1; }
    if (maxY == minY) { minY -= 1; maxY += 1; }
    char grid[H][W];
    for (int r = 0; r < H; r++) {
        for (int c = 0; c < W; c++) grid[r][c] = ' ';
    }
    // regression line
    for (int c = 0; c < W; c++) {
        double xv = minX + (maxX - minX) * c / (W - 1);
        double yv = f.a + f.b * xv;
        if (yv < minY || yv > maxY) continue;
        int r = (int)((maxY - yv) / (maxY - minY) * (H - 1) + 0.5);
        grid[r][c] = '.';
    }
    // points
    for (int i = 0; i < n; i++) {
        int c = (int)((x[i] - minX) / (maxX - minX) * (W - 1) + 0.5);
        int r = (int)((maxY - y[i]) / (maxY - minY) * (H - 1) + 0.5);
        grid[r][c] = '*';
    }
    cout << "\nScatter plot (* = year, . = regression line)\n";
    for (int r = 0; r < H; r++) {
        double label = maxY - (maxY - minY) * r / (H - 1);
        cout << padL(money(label, 1), 8) << " |";
        for (int c = 0; c < W; c++) cout << grid[r][c];
        cout << "\n";
    }
    cout << rep(' ', 9) << "+" << rep('-', W) << "\n";
    cout << rep(' ', 10) << padR(money(minX, 1), W - 8) << padL(money(maxX, 1), 8) << "\n";
}

inline void relationshipMenu() {
    const char* items[] = {"GDP growth vs unemployment", "Inflation vs GDP growth", "Investment vs GDP growth",
                           "Exports vs GDP growth", "Consumption vs GDP growth"};
    while (true) {
        int c = showMenu("RELATIONSHIP ANALYSIS", items, 5);
        if (c == 0) return;
        int xInd = IND_UNEMP;
        if (c == 2) {
            cout << "Inflation measure: 1. CPI inflation   2. Deflator inflation\n";
            xInd = (readInt("Choose: ", 1, 2) == 1) ? IND_CPI_INFL : IND_DEFL_INFL;
        } else if (c == 3) xInd = IND_INV_SHARE;
        else if (c == 4) xInd = IND_EXP_SHARE;
        else if (c == 5) xInd = IND_CONS_SHARE;
        int yInd = IND_REAL_GROWTH;

        int lo = readInt("Start year (1960-2100): ", 1960, 2100);
        int hi = readInt("End year: ", lo, 2100);
        DynamicArray<int> ys;
        store.yearsInRange(lo, hi, ys);

        // Only years where BOTH values exist are used.
        DynamicArray<double> xs, vs, used;
        string skippedText = "";
        int skipped = 0;
        for (int i = 0; i < ys.size(); i++) {
            double xv = 0, yv = 0;
            if (indicatorValue(xInd, ys[i], xv) && indicatorValue(yInd, ys[i], yv)) {
                xs.push_back(xv);
                vs.push_back(yv);
                used.push_back(ys[i]);
            } else {
                skipped++;
                skippedText += intText(ys[i]) + " ";
            }
        }
        int n = xs.size();
        banner("RELATIONSHIP: " + string(IND_NAME[xInd]) + " vs " + IND_NAME[yInd]);
        cout << "Years used (n = " << n << "): ";
        for (int i = 0; i < used.size(); i++) cout << (int)used[i] << " ";
        cout << "\n";
        if (skipped > 0) cout << "Years skipped (a value is missing): " << skippedText << "\n";
        if (n < 3) {
            cout << "At least 3 matching years are needed.\n";
            continue;
        }
        if (n < 5) cout << "Warning: n is below 5, so the result is not reliable.\n";

        Fit f;
        if (!linearFit(&xs[0], &vs[0], n, f)) {
            cout << "The x values never change, so no regression can be calculated.\n";
            continue;
        }
        cout << "\nPearson r  = " << money(f.r, 4) << "  (" << strengthLabel(f.r) << (f.r < 0 ? " negative" : " positive") << " relationship)\n";
        cout << "Regression : " << IND_NAME[yInd] << " = " << money(f.a, 4) << " " << signedTerm(f.b) << " x (" << IND_NAME[xInd] << ")\n";
        cout << "R-squared  = " << money(f.r2, 4) << "  (" << money(f.r2 * 100, 1) << " % of the variation in y is explained by x)\n";
        scatterPlot(&xs[0], &vs[0], n, f);

        if (askYes("\nPredict y for a chosen x value?")) {
            double xv = readNumber("  x value: ", -1e9, 1e9, true);
            cout << "  Predicted " << IND_NAME[yInd] << " = " << money(f.a + f.b * xv, 4) << "\n";
        }
        cout << "\nNOTE: correlation does not prove causation. Two series can move together by coincidence\n";
        cout << "or because a third factor drives both.\n";
        store.addHistory(string("Relationship ") + IND_NAME[xInd] + " vs " + IND_NAME[yInd] + " | Pearson r | " + money(f.r, 4) + " (n=" + intText(n) + ")");
    }
}
