#pragma once
// GdpMenu.h
// Module 1: GDP Management


// ------------------------------------------------------------------ base-year price
// Order: (1) the base year's own sector data, (2) the stored base-year prices, (3) ask the user.
inline double getBasePrice(int baseYear, int comp, const string& sector) {
    YearRecord* b = store.find(baseYear);
    if (b != nullptr && b->nomMode == 2) {
        int pos = findEntry(b->nomItems[comp], sector);
        if (pos >= 0) return b->nomItems[comp].get(pos).price;
    }
    double p = 0;
    if (store.findStoredBasePrice(baseYear, comp, sector, p)) return p;
    cout << "  The " << baseYear << " price of '" << sector << "' is not stored.\n";
    p = readPositive("  Enter the base-year price: ");
    store.saveBasePrice(baseYear, comp, sector, p);
    return p;
}

// ------------------------------------------------------------------ GDP total screen
inline void showGdpTotal(YearRecord* r, int mode) {
    cout << "\n" << (mode == 0 ? "NOMINAL" : "REAL") << " GDP for " << r->year;
    if (mode == 1 && r->realBase > 0) cout << " (base year " << r->realBase << ")";
    cout << "\n" << rep('-', 56) << "\n";
    if (store.modeOf(r, mode) == 1) {
        cout << "Entered as a full amount.\n";
    } else if (store.modeOf(r, mode) == 2) {
        for (int c = 0; c < NCOMP; c++) {
            double t = 0;
            cout << "  " << padR(COMP_NAME[c], 28);
            if (compTotal(r, mode, c, t)) cout << padL(money(t), 16) << "\n";
            else cout << padL("not entered", 16) << "\n";
        }
        double x = 0, m = 0;
        if (compTotal(r, mode, COMP_X, x) && compTotal(r, mode, COMP_M, m)) {
            cout << "  " << padR("Net exports (X - M)", 28) << padL(money(x - m), 16) << "\n";
        }
    }
    double g = 0;
    string why;
    cout << rep('-', 56) << "\n";
    if (gdpOf(r, mode, g, why)) {
        cout << "  " << padR(mode == 0 ? "NOMINAL GDP" : "REAL GDP", 28) << padL(money(g), 16) << "  " << store.scaleLabel << "\n";
    } else {
        cout << "  GDP cannot be calculated yet: " << why << ".\n";
    }
}

// ------------------------------------------------------------------ sector entries of one component
inline void showEntries(YearRecord* r, int mode, int comp) {
    LinkedList<Entry>& list = store.items(r, mode, comp);
    cout << "\n" << COMP_NAME[comp] << " - " << (mode == 0 ? "nominal" : "real (base year " + intText(r->realBase) + ")") << "\n";
    if (list.size() == 0) {
        bool zero = (mode == 0) ? r->nomZero[comp] : r->realZero[comp];
        cout << (zero ? "  Marked as zero.\n" : "  No data entered.\n");
        return;
    }
    cout << "  " << padR("No.", 4) << padR("Sector", 18) << padL(mode == 0 ? "Price" : "Base price", 12)
         << padL("Quantity", 12) << padL("Value", 16) << "\n";
    int i = 1;
    for (LinkedList<Entry>::Node* p = list.first(); p != nullptr; p = p->next) {
        cout << "  " << padR(intText(i), 4) << padR(p->data.sector, 18) << padL(money(p->data.price), 12)
             << padL(money(p->data.qty), 12) << padL(money(p->data.value()), 16) << "\n";
        i++;
    }
    cout << "  " << padR("", 46) << padL(money(listTotal(list)), 16) << "  (total)\n";
}

inline void compItemsMenu(YearRecord* r, int mode, int comp) {
    const char* nomItems[] = {"Add a sector", "Update a sector", "Delete a sector", "Mark this component as zero"};
    const char* realItems[] = {"Add a sector", "Update a sector", "Delete a sector", "Mark this component as zero",
                               "Fill sectors from this year's nominal data"};
    while (true) {
        showEntries(r, mode, comp);
        int n = (mode == 0) ? 4 : 5;
        int c = showMenu(string(COMP_NAME[comp]), mode == 0 ? nomItems : realItems, n, "Return");
        LinkedList<Entry>& list = store.items(r, mode, comp);
        if (c == 0) return;

        if (c == 1) {   // ---- add
            string sector;
            if (!pickFromList(string("Choose the sector for ") + COMP_NAME[comp], sectorList(comp), sectorCount(comp), sector, true)) continue;
            if (findEntry(list, sector) >= 0) {
                cout << "  '" << sector << "' already exists for this year. Use Update instead.\n";
                continue;
            }
            double price = 0, qty = 0;
            if (mode == 0) {
                price = readPositive("  Price per unit: ");
            } else {
                price = getBasePrice(r->realBase, comp, sector);
                cout << "  Base-year price: " << money(price) << "\n";
            }
            qty = readPositive(mode == 0 ? "  Quantity: " : "  Quantity in this year: ");
            store.addEntry(r, mode, comp, sector, price, qty);
            cout << "  Value = " << money(price) << " x " << money(qty) << " = " << money(price * qty) << "\n";
            cout << "  Component total so far: " << money(listTotal(list)) << " " << store.scaleLabel << "\n";
        } else if (c == 2) {   // ---- update
            if (list.size() == 0) { cout << "  Nothing to update.\n"; continue; }
            int pos = readInt("  Number of the sector to update (0 = cancel): ", 0, list.size());
            if (pos == 0) continue;
            double price = 0, qty = 0;
            if (mode == 0) price = readPositive("  New price per unit: ");
            else price = readPositive("  New base-year price: ");
            qty = readPositive("  New quantity: ");
            store.updateEntry(r, mode, comp, pos - 1, price, qty);
            if (mode == 1) store.saveBasePrice(r->realBase, comp, list.get(pos - 1).sector, price);
            cout << "  Updated. Component total: " << money(listTotal(list)) << " " << store.scaleLabel << "\n";
        } else if (c == 3) {   // ---- delete
            if (list.size() == 0) { cout << "  Nothing to delete.\n"; continue; }
            int pos = readInt("  Number of the sector to delete (0 = cancel): ", 0, list.size());
            if (pos == 0) continue;
            if (askYes("  Delete '" + list.get(pos - 1).sector + "'?")) {
                store.deleteEntry(r, mode, comp, pos - 1);
                cout << "  Deleted.\n";
            }
        } else if (c == 4) {   // ---- explicit zero
            if (list.size() > 0) {
                cout << "  This component has sectors. Delete them first.\n";
            } else if (askYes("  Confirm that " + string(COMP_NAME[comp]) + " is zero for this year?")) {
                if (mode == 0) r->nomZero[comp] = true; else r->realZero[comp] = true;
                store.dirty = true;
                cout << "  Marked as zero.\n";
            }
        } else if (c == 5) {   // ---- real GDP: copy the sectors of the nominal data
            if (r->nomMode != 2 || r->nomItems[comp].size() == 0) {
                cout << "  This year has no nominal sector entries for this component.\n";
                continue;
            }
            int added = 0;
            for (LinkedList<Entry>::Node* p = r->nomItems[comp].first(); p != nullptr; p = p->next) {
                if (findEntry(list, p->data.sector) >= 0) continue;
                double price = getBasePrice(r->realBase, comp, p->data.sector);
                store.addEntry(r, 1, comp, p->data.sector, price, p->data.qty);
                added++;
            }
            cout << "  " << added << " sector(s) added using the nominal quantities and base-year prices.\n";
        }
    }
}

// ------------------------------------------------------------------ add GDP (full or by item)
inline int chooseBaseYear(YearRecord* r) {
    if (r != nullptr && r->realMode == 2 && r->realBase > 0) {
        bool hasItems = false;
        for (int c = 0; c < NCOMP; c++) {
            if (r->realItems[c].size() > 0) hasItems = true;
        }
        if (hasItems) {
            cout << "  This year's real GDP already uses base year " << r->realBase << ".\n";
            return r->realBase;
        }
    }
    int b = askYear("  Select the BASE year");
    return b;
}

inline void gdpEntryFlow(int mode, int year) {
    const char* items[] = {"Add Full (type the total amount)", "Add by Item (sector by sector)"};
    string name = (mode == 0) ? "NOMINAL GDP" : "REAL GDP";
    while (true) {
        int c = showMenu(name + " - " + intText(year), items, 2);
        if (c == 0) return;
        YearRecord* existing = store.find(year);
        int base = 0;
        if (mode == 1) {
            base = chooseBaseYear(existing);
            if (base == 0) continue;
        }
        if (c == 1) {
            if (existing != nullptr && store.modeOf(existing, mode) == 2) {
                if (!askYes("  Sector entries exist. A full amount will replace them (they are kept but not used). Continue?")) continue;
            }
            double amount = readPositive("  Total " + name + " (" + store.scaleLabel + "): ");
            YearRecord* r = store.getOrCreate(year);
            store.setMode(r, mode, 1, amount, base);
            cout << "  Saved: " << name << " " << year << " = " << money(amount) << "\n";
            store.addHistory(name + " " + intText(year) + " | entered in full | " + money(amount));
            return;
        }
        // add by item
        YearRecord* r = store.getOrCreate(year);
        if (store.modeOf(r, mode) != 2 || (mode == 1 && r->realBase != base)) {
            store.setMode(r, mode, 2, 0, base);
        }
        while (true) {
            const char* comps[] = {COMP_NAME[0], COMP_NAME[1], COMP_NAME[2], COMP_NAME[3], COMP_NAME[4], "Show GDP total"};
            int k = showMenu(name + " by item - " + intText(year), comps, 6, "Return");
            if (k == 0) break;
            if (k == 6) showGdpTotal(r, mode);
            else compItemsMenu(r, mode, k - 1);
        }
        showGdpTotal(r, mode);
        double g = 0;
        string why;
        if (gdpOf(r, mode, g, why)) store.addHistory(name + " " + intText(year) + " | C + I + G + (X - M) | " + money(g));
        return;
    }
}

// If GDP is missing for a year, offer to enter it and try again.
inline bool ensureGdp(int year, int mode, double& out) {
    string why;
    if (gdpOf(store.find(year), mode, out, why)) return true;
    cout << "  " << (mode == 0 ? "Nominal" : "Real") << " GDP for " << year << " is not available (" << why << ").\n";
    if (!askYes("  Enter it now?")) return false;
    gdpEntryFlow(mode, year);
    return gdpOf(store.find(year), mode, out, why);
}

// ------------------------------------------------------------------ 3. deflator
inline void deflatorScreen() {
    banner("GDP DEFLATOR");
    int year = askYear("Year");
    if (year == 0) return;
    YearRecord* r = store.find(year);
    if (r != nullptr && r->f[F_DEFL].has) {
        cout << "Typed deflator for " << year << ": " << money(r->f[F_DEFL].v) << "\n";
        return;
    }
    double n = 0, re = 0;
    if (!ensureGdp(year, 0, n)) return;
    if (!ensureGdp(year, 1, re)) return;
    if (re <= 0) {
        cout << "  Real GDP is zero, so the deflator cannot be calculated.\n";
        return;
    }
    double d = n / re * 100.0;
    r = store.find(year);
    cout << "\nGDP Deflator = (Nominal GDP / Real GDP) x 100\n";
    cout << "             = (" << money(n) << " / " << money(re) << ") x 100 = " << money(d) << "\n";
    cout << "Real GDP base year: " << (r->realBase > 0 ? intText(r->realBase) : "not stated") << "\n";
    if (d > 100) cout << "Prices are " << money(d - 100) << "% above the base-year level.\n";
    else if (d < 100) cout << "Prices are " << money(100 - d) << "% below the base-year level.\n";
    else cout << "Prices are at the base-year level.\n";
    store.addHistory("GDP deflator " + intText(year) + " | nominal / real x 100 | " + money(d));
}

// ------------------------------------------------------------------ 4. search
inline void showYearGdp(int year) {
    YearRecord* r = store.find(year);
    if (r == nullptr) {
        cout << "\nNo data entered for " << year << ".\n";
        return;
    }
    banner("GDP DETAILS - " + intText(year));
    string w;
    double v = 0;
    cout << "  " << padR("Nominal GDP", 26) << padL(nominalGdp(year, v, w) ? money(v) : "N/A", 14) << "  " << (nominalGdp(year, v, w) ? "" : "(" + w + ")") << "\n";
    cout << "  " << padR("Real GDP", 26) << padL(realGdp(year, v, w) ? money(v) : "N/A", 14) << "  "
         << (realGdp(year, v, w) ? (r->realBase > 0 ? "(base year " + intText(r->realBase) + ")" : "") : "(" + w + ")") << "\n";
    cout << "  " << padR("GDP deflator", 26) << padL(deflatorOf(year, v, w) ? money(v) : "N/A", 14) << "\n";
    cout << "  " << padR("Nominal growth", 26) << padL(gdpGrowth(year, 0, v, w) ? money(v) + " %" : "N/A", 14) << "\n";
    cout << "  " << padR("Real growth", 26) << padL(gdpGrowth(year, 1, v, w) ? money(v) + " %" : "N/A", 14) << "\n";
    cout << "  " << padR("Population (millions)", 26) << padL(r->f[F_POP].has ? money(r->f[F_POP].v) : "N/A", 14) << "\n";
    cout << "  " << padR("GDP per capita (nominal)", 26) << padL(perCapita(year, 0, v, w) ? money(v) : "N/A", 14) << "\n";

    double gdp = 0;
    bool gdpOk = nominalGdp(year, gdp, w);
    cout << "\n  " << padR("Component", 26) << padL("Amount", 14) << padL("% of GDP", 12) << "\n";
    for (int c = 0; c < 3; c++) {
        double a = 0;
        bool ok = nominalComp(year, c, a);
        cout << "  " << padR(COMP_NAME[c], 26) << padL(ok ? money(a) : "N/A", 14) << padL(pctText(ok && gdpOk, a, gdp), 12) << "\n";
    }
    double nx = 0;
    bool nxOk = netExports(year, nx);
    cout << "  " << padR("Net exports (NX)", 26) << padL(nxOk ? money(nx) : "N/A", 14) << padL(pctText(nxOk && gdpOk, nx, gdp), 12) << "\n";
}

inline void searchGdp() {
    const char* items[] = {"Search a specific year", "Search the last (latest) year", "Show all years in a table"};
    while (true) {
        int c = showMenu("SEARCH GDP", items, 3);
        if (c == 0) return;
        DynamicArray<int> ys;
        store.years(ys);
        if (c == 1) {
            int y = askYear("Year");
            if (y != 0) showYearGdp(y);
        } else if (c == 2) {
            if (ys.size() == 0) cout << "\nNo data entered yet.\n";
            else showYearGdp(ys[ys.size() - 1]);
        } else {
            const char* heads[9] = {"Year", "Nominal", "Real", "Deflator", "C %", "I %", "G %", "NX %", "Per capita"};
            Table t;
            t.title = "ALL GDP VALUES (" + store.scaleLabel + ")";
            t.setHeaders(9, heads);
            for (int i = 0; i < ys.size(); i++) {
                int y = ys[i];
                string w;
                double v = 0, gdp = 0;
                bool gdpOk = nominalGdp(y, gdp, w);
                t.addCell(intText(y));
                t.addCell(gdpOk ? money(gdp) : "N/A");
                t.addCell(realGdp(y, v, w) ? money(v) : "N/A");
                t.addCell(deflatorOf(y, v, w) ? money(v) : "N/A");
                for (int k = 0; k < 3; k++) {
                    double a = 0;
                    t.addCell(pctText(nominalComp(y, k, a) && gdpOk, a, gdp));
                }
                double nx = 0;
                t.addCell(pctText(netExports(y, nx) && gdpOk, nx, gdp));
                t.addCell(perCapita(y, 0, v, w) ? money(v) : "N/A");
            }
            t.showAndOffer("GDP_All");
        }
    }
}

// ------------------------------------------------------------------ 5. per capita
inline void perCapitaScreen() {
    const char* items[] = {"GDP per capita for one year", "Compare per-capita GDP of all years"};
    while (true) {
        int c = showMenu("GDP PER CAPITA", items, 2);
        if (c == 0) return;
        if (c == 1) {
            int year = askYear("Year");
            if (year == 0) continue;
            cout << "1. Nominal GDP   2. Real GDP\n";
            int mode = readInt("Choose: ", 1, 2) - 1;
            double g = 0, pop = 0;
            if (!ensureGdp(year, mode, g)) continue;
            if (!ensureField(year, F_POP, pop)) continue;
            double pc = g / (pop * 1e6);
            cout << "\nGDP per capita = GDP / (Population x 1,000,000)\n";
            cout << "               = " << money(g) << " / " << money(pop) << " = " << money(pc) << "\n";
            cout << "Unit: Rs. per person (GDP in rupees divided by population x 1,000,000; population is typed in millions).\n";
            store.addHistory(string("GDP per capita ") + intText(year) + (mode == 0 ? " nominal" : " real") + " | GDP / population | " + money(pc));
        } else {
            DynamicArray<int> ys;
            store.years(ys);
            const char* heads[4] = {"Year", "Population", "Nominal per capita", "Real per capita"};
            Table t;
            t.title = "GDP PER CAPITA BY YEAR";
            t.setHeaders(4, heads);
            for (int i = 0; i < ys.size(); i++) {
                double v = 0;
                string w;
                YearRecord* r = store.find(ys[i]);
                t.addCell(intText(ys[i]));
                t.addCell(r->f[F_POP].has ? money(r->f[F_POP].v) : "N/A");
                t.addCell(perCapita(ys[i], 0, v, w) ? money(v) : "N/A");
                t.addCell(perCapita(ys[i], 1, v, w) ? money(v) : "N/A");
            }
            t.showAndOffer("PerCapita");
        }
    }
}

// ------------------------------------------------------------------ 6. growth
inline void growthScreen() {
    const char* items[] = {"Growth rate for one year", "Compare growth of all years"};
    while (true) {
        int c = showMenu("GDP GROWTH RATE", items, 2);
        if (c == 0) return;
        if (c == 1) {
            int year = askYear("Year");
            if (year == 0) continue;
            cout << "1. Real GDP growth (recommended)   2. Nominal GDP growth\n";
            int mode = (readInt("Choose: ", 1, 2) == 1) ? 1 : 0;
            double now = 0, before = 0;
            if (!ensureGdp(year, mode, now)) continue;
            if (!ensureGdp(year - 1, mode, before)) continue;
            if (before == 0) { cout << "  Previous year GDP is zero.\n"; continue; }
            double g = (now - before) / before * 100.0;
            cout << "\nGrowth = ((GDP " << year << " - GDP " << (year - 1) << ") / GDP " << (year - 1) << ") x 100\n";
            cout << "       = ((" << money(now) << " - " << money(before) << ") / " << money(before) << ") x 100 = " << money(g) << " %\n";
            if (mode == 0) cout << "Note: nominal growth includes price changes. Real growth shows the change in output.\n";
            cout << (g >= 0 ? "The economy grew" : "The economy shrank") << " by " << money(g < 0 ? -g : g) << " % compared with " << (year - 1) << ".\n";
            store.addHistory(string("GDP growth ") + intText(year) + (mode == 0 ? " nominal" : " real") + " | (GDPt - GDPt-1) / GDPt-1 x 100 | " + money(g) + " %");
        } else {
            DynamicArray<int> ys;
            store.years(ys);
            const char* heads[3] = {"Year", "Nominal growth %", "Real growth %"};
            Table t;
            t.title = "GDP GROWTH RATES";
            t.setHeaders(3, heads);
            int bestYear = 0, worstYear = 0;
            double best = 0, worst = 0;
            for (int i = 0; i < ys.size(); i++) {
                double n = 0, re = 0;
                string w;
                bool okN = gdpGrowth(ys[i], 0, n, w);
                bool okR = gdpGrowth(ys[i], 1, re, w);
                t.addCell(intText(ys[i]));
                t.addCell(okN ? money(n) : "N/A");
                t.addCell(okR ? money(re) : "N/A");
                if (okR) {
                    if (bestYear == 0 || re > best) { best = re; bestYear = ys[i]; }
                    if (worstYear == 0 || re < worst) { worst = re; worstYear = ys[i]; }
                }
            }
            t.print();
            if (bestYear != 0) {
                cout << "Highest real growth: " << bestYear << " (" << money(best) << " %)\n";
                cout << "Lowest real growth : " << worstYear << " (" << money(worst) << " %)\n";
            }
        }
    }
}

// ------------------------------------------------------------------ 7. component contribution
inline void contributionScreen() {
    banner("GDP COMPONENT CONTRIBUTION");
    int year = askYear("Year");
    if (year == 0) return;
    double gdp = 0;
    if (!ensureGdp(year, 0, gdp)) return;
    YearRecord* r = store.find(year);
    if (r->nomMode != 2) {
        cout << "  GDP for " << year << " was entered as a full amount, so the components are not available.\n";
        return;
    }
    if (gdp == 0) { cout << "  GDP is zero.\n"; return; }
    cout << "\n  " << padR("Component", 26) << padL("Amount", 14) << padL("% of GDP", 12) << "\n";
    for (int c = 0; c < 3; c++) {
        double a = 0;
        bool ok = nominalComp(year, c, a);
        cout << "  " << padR(COMP_NAME[c], 26) << padL(ok ? money(a) : "N/A", 14) << padL(pctText(ok, a, gdp), 12) << "\n";
    }
    double nx = 0;
    bool nxOk = netExports(year, nx);
    cout << "  " << padR("Net exports (X - M)", 26) << padL(nxOk ? money(nx) : "N/A", 14) << padL(pctText(nxOk, nx, gdp), 12) << "\n";
    if (nxOk && nx < 0) cout << "  Net exports are negative: imports are larger than exports (a trade deficit).\n";
    cout << "\nSector shares inside each component:\n";
    for (int c = 0; c < NCOMP; c++) {
        double total = 0;
        if (!compTotal(r, 0, c, total) || total == 0) continue;
        cout << "  " << COMP_NAME[c] << " (" << money(total) << ")\n";
        for (LinkedList<Entry>::Node* p = r->nomItems[c].first(); p != nullptr; p = p->next) {
            cout << "     " << padR(p->data.sector, 18) << padL(money(p->data.value()), 14) << padL(pctText(true, p->data.value(), total), 12) << "\n";
        }
    }
}

// ------------------------------------------------------------------ 8. ranking
inline void gdpRankingScreen() {
    int inds[5] = {IND_NOM_GDP, IND_REAL_GDP, IND_NOM_GROWTH, IND_REAL_GROWTH, IND_PERCAPITA};
    rankingScreen("GDP MAX / MIN AND RANKING", inds, 5);
}

// ------------------------------------------------------------------ 9. summary
inline void summaryScreen() {
    banner("GDP SUMMARY AND DETAILED ANALYSIS");
    int year = askYear("Year");
    if (year == 0) return;
    showYearGdp(year);
    YearRecord* r = store.find(year);
    if (r == nullptr) return;
    cout << "\nObservations:\n";
    string w;
    double gdp = 0, v = 0;
    bool any = false;
    if (nominalGdp(year, gdp, w) && r->nomMode == 2) {
        int bigComp = -1;
        double bigVal = 0;
        for (int c = 0; c < 3; c++) {
            double a = 0;
            if (nominalComp(year, c, a) && (bigComp < 0 || a > bigVal)) { bigComp = c; bigVal = a; }
        }
        if (bigComp >= 0 && gdp != 0) {
            cout << "  - " << COMP_NAME[bigComp] << " is the largest component at " << money(bigVal / gdp * 100) << " % of GDP.\n";
            any = true;
        }
        double nx = 0;
        if (netExports(year, nx)) {
            cout << "  - Net exports are " << (nx >= 0 ? "positive (trade surplus)." : "negative (trade deficit).") << "\n";
            any = true;
        }
    }
    if (gdpGrowth(year, 1, v, w)) {
        cout << "  - Real GDP " << (v >= 0 ? "grew" : "fell") << " by " << money(v < 0 ? -v : v) << " % compared with " << (year - 1) << ".\n";
        any = true;
    } else if (gdpGrowth(year, 0, v, w)) {
        cout << "  - Nominal GDP " << (v >= 0 ? "grew" : "fell") << " by " << money(v < 0 ? -v : v) << " % (real growth needs real GDP for both years).\n";
        any = true;
    }
    if (deflatorOf(year, v, w)) {
        cout << "  - The GDP deflator is " << money(v) << ", so prices are " << (v >= 100 ? "above" : "below") << " the base-year level.\n";
        any = true;
    }
    if (!any) cout << "  - Not enough data yet. Enter more GDP data for this year.\n";
    if (askYes("\nSave this summary as a report file?")) saveYearSummaryReport(year);
}

// ------------------------------------------------------------------ module menu
inline void gdpMenu() {
    const char* items[] = {"Nominal GDP", "Real GDP", "GDP Deflator", "Search GDP", "GDP Per Capita", "GDP Growth Rate",
                           "GDP Component Contribution", "Max / Min and Ranking", "Summary and Detailed Analysis"};
    while (true) {
        int c = showMenu("PAKISTAN GDP MANAGEMENT", items, 9);
        if (c == 0) return;
        if (c == 1 || c == 2) {
            int year = askYear("Year");
            if (year != 0) gdpEntryFlow(c - 1, year);
        } else if (c == 3) deflatorScreen();
        else if (c == 4) searchGdp();
        else if (c == 5) perCapitaScreen();
        else if (c == 6) growthScreen();
        else if (c == 7) contributionScreen();
        else if (c == 8) gdpRankingScreen();
        else if (c == 9) summaryScreen();
    }
}
