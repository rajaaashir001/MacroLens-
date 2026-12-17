#pragma once
// InflationMenu.h
// Module 2: Inflation (GDP deflator method and CPI method, CPI by basket)


// Blank input = skip. Otherwise a number greater than 0.
inline bool readOptionalPositive(const string& prompt, double& v) {
    while (true) {
        cout << prompt;
        string s = trim(readLine());
        if (s.empty()) return false;
        double d = 0;
        if (parseDouble(s, d) && d > 0) {
            v = d;
            return true;
        }
        cout << "  Enter a number greater than 0, or press Enter to skip.\n";
    }
}

// ------------------------------------------------------------------ CPI module
// Entry point for each kind of CPI. They share a few small helpers.
const char* const NO_UNIT_TEXT = "not published in the PBS weight table (PBS weights are per commodity)";

inline void pbsSetPrice(LinkedList<PbsPrice>& list, int cov, int idx, double price) {
    for (LinkedList<PbsPrice>::Node* p = list.first(); p != nullptr; p = p->next) {
        if (p->data.cov == cov && p->data.idx == idx) {
            p->data.price = price;
            return;
        }
    }
    PbsPrice e;
    e.cov = cov;
    e.idx = idx;
    e.price = price;
    list.insertBack(e);
}

inline bool yearHasItemPrices(YearRecord* r) {
    return r->basketPrices.size() > 0 || r->pbsPrices.size() > 0;
}

// A manually entered CPI and item prices are never mixed in the same year.
inline bool allowItemPrices(int year) {
    YearRecord* r = store.getOrCreate(year);
    if (!r->f[F_CPI].has) return true;
    cout << "  " << year << " already holds a MANUALLY ENTERED CPI (" << money(r->f[F_CPI].v) << "). Item prices are not mixed with it.\n";
    if (!askYes("  Remove the manual CPI of " + intText(year) + " so item prices can be used?")) return false;
    store.clearField(r, F_CPI);
    return true;
}

inline void showInflationLine(int year, bool prevOk, double now, double prev) {
    if (prevOk && prev != 0) {
        double rate = (now - prev) / prev * 100.0;
        cout << "  Inflation " << (year - 1) << " -> " << year << " = (" << money(now) << " - " << money(prev) << ") / " << money(prev)
             << " x 100 = " << money(rate) << " %\n";
    } else {
        cout << "  Inflation " << (year - 1) << " -> " << year << " = N/A (a CPI of the same kind for " << (year - 1) << " is not available)\n";
    }
}

// ---------------------------------------------- manual (published aggregate) CPI
inline void manualCpiFlow(int year) {
    if (year == 0) year = askYear("Year of the published CPI");
    if (year == 0) return;
    YearRecord* r = store.getOrCreate(year);
    if (yearHasItemPrices(r)) {
        cout << "  " << year << " already has item prices, so its CPI is calculated from them.\n";
        cout << "  A manually entered aggregate CPI is never mixed with an item-calculated CPI.\n";
        return;
    }
    if (r->f[F_CPI].has) cout << "  Current manual CPI of " << year << ": " << money(r->f[F_CPI].v) << " (it will be replaced).\n";
    double v = readPositive("  Published CPI index for " + intText(year) + ": ");
    store.setField(r, F_CPI, v);
    cout << "  Stored as MANUALLY ENTERED historical CPI. It is one aggregate number: it has no item prices or\n";
    cout << "  quantities, so it cannot be used to calculate the CPI of later years.\n";
    store.addHistory("Manual CPI " + intText(year) + " | typed published index | " + money(v));
}

// ---------------------------------------------- PBS-weighted CPI (fixed national group weights)
inline void showPbsGroupItems(int g, LinkedList<PbsPrice>& cur, bool baseMode, DynamicArray<int>& idx) {
    idx.clear();
    cout << "\n" << GROUP_NAME[g] << "  (official national weight " << money(NATIONAL_GROUP_WEIGHT[g]) << ")\n";
    cout << "  " << padR("No.", 5) << padR("Item", 42) << padL("Base price", 12) << padL(baseMode ? "" : "Price", 12) << "\n";
    for (int i = 0; i < N_ITEMS; i++) {
        if (PBS_ITEMS[i].group != g) continue;
        idx.push_back(i);
        double b = 0, c = 0;
        bool hb = pbsFind(store.pbsBase, 0, i, b);
        bool hc = pbsFind(cur, 0, i, c);
        cout << "  " << padR(intText(idx.size()), 5) << padR(PBS_ITEMS[i].name, 42)
             << padL(hb ? money(b) : "N/A", 12) << padL(baseMode ? "" : (hc ? money(c) : "N/A"), 12) << "\n";
    }
}

// group -> item -> price. In base mode the prices entered are the BASE-year prices.
inline void pbsPriceFlow(int year, bool baseMode) {
    YearRecord* r = store.getOrCreate(year);
    LinkedList<PbsPrice>& target = baseMode ? store.pbsBase : r->pbsPrices;
    string what = baseMode ? "base-year (" + intText(year) + ")" : intText(year);
    while (true) {
        cout << "\nPBS CPI groups - entering " << what << " prices\n";
        cout << "  " << padR("No.", 5) << padR("Group", 50) << padL("Weight", 8) << padL("Prices", 9) << "\n";
        for (int g = 0; g < NGROUPS; g++) {
            int total = 0, have = 0;
            for (int i = 0; i < N_ITEMS; i++) {
                if (PBS_ITEMS[i].group != g) continue;
                total++;
                double tmp = 0;
                if (pbsFind(target, 0, i, tmp)) have++;
            }
            cout << "  " << padR(intText(g + 1), 5) << padR(GROUP_NAME[g], 50) << padL(money(NATIONAL_GROUP_WEIGHT[g]), 8)
                 << padL(intText(have) + "/" + intText(total), 9) << "\n";
        }
        int g = readInt("Choose a group (0 = finish): ", 0, NGROUPS);
        if (g == 0) return;
        g--;
        while (true) {
            DynamicArray<int> idx;
            showPbsGroupItems(g, target, baseMode, idx);
            int n = idx.size();
            int c = readInt("Item number (0 = back, " + intText(n + 1) + " = enter every item of this group): ", 0, n + 1);
            if (c == 0) break;
            int from = (c == n + 1) ? 0 : c - 1;
            int to = (c == n + 1) ? n - 1 : c - 1;
            for (int k = from; k <= to; k++) {
                int i = idx[k];
                double b = 0, cur = 0;
                bool hb = pbsFind(store.pbsBase, 0, i, b);
                bool hc = pbsFind(target, 0, i, cur);
                if (c != n + 1) {
                    cout << "\n  Item             : " << PBS_ITEMS[i].name << "\n";
                    cout << "  Group            : " << GROUP_NAME[g] << "\n";
                    cout << "  Official weight  : " << money(NATIONAL_GROUP_WEIGHT[g]) << " (group weight, fixed by PBS 2015-16)\n";
                    cout << "  Stored base price: " << (hb ? money(b) : "N/A") << "\n";
                    if (!baseMode) cout << "  Stored " << year << " price: " << (hc ? money(cur) : "N/A") << "\n";
                }
                string prompt = "  " + string(PBS_ITEMS[i].name) + " - " + what + " price (Rs., Enter = skip): ";
                double price = 0;
                if (!readOptionalPositive(prompt, price)) continue;
                pbsSetPrice(target, 0, i, price);
                store.dirty = true;
            }
        }
    }
}

inline void showPbsResult(int year) {
    YearRecord* r = store.find(year);
    if (r == nullptr) { cout << "  No data for " << year << ".\n"; return; }
    PbsResult res;
    string why;
    if (!cpiPbs(r, res, why)) {
        cout << "\n  CPI: N/A - " << why << ".\n";
        return;
    }
    cout << "\nPBS-WEIGHTED CPI RESULT\n";
    cout << "  Weights          : official PBS 2015-16 national group weights (fixed)\n";
    cout << "  Base year        : " << store.pbsBaseYear << " (CPI = 100)\n";
    cout << "  Selected year    : " << year << "\n";
    cout << "  Method           : PBS-weighted CPI\n";
    if (year == store.pbsBaseYear) {
        cout << "  The CPI of the base year is 100 by definition.\n";
    } else {
        cout << "  Items available  : " << res.used << " of " << N_ITEMS << "\n";
        cout << "  Missing prices   : " << res.missing << " (left out, never treated as zero)\n";
        cout << "  Weight coverage  : " << money(res.weightUsed / groupWeightTotal() * 100.0) << " % (" << res.groupsUsed << " of "
             << NGROUPS << " groups have prices)\n\n";
        cout << "  " << padR("Group", 50) << padL("Weight", 8) << padL("Items", 7) << padL("Index", 9) << padL("Contrib.", 10) << "\n";
        for (int g = 0; g < NGROUPS; g++) {
            double index = 0;
            int used = 0, missing = 0;
            bool ok = pbsGroupIndex(r, g, index, used, missing);
            cout << "  " << padR(GROUP_NAME[g], 50) << padL(money(NATIONAL_GROUP_WEIGHT[g]), 8) << padL(intText(used) + "/" + intText(used + missing), 7)
                 << padL(ok ? money(index) : "N/A", 9) << padL(ok ? money(NATIONAL_GROUP_WEIGHT[g] * index / res.weightUsed) : "N/A", 10) << "\n";
        }
        cout << "\n  Group index = average of its item price relatives (Pit / Pi0 x 100)\n";
        cout << "  CPI = sum(Wg x group index) / sum(Wg) over the groups with prices\n";
    }
    cout << "  PBS-weighted CPI " << year << " = " << money(res.cpi) << "\n";
    PbsResult prev;
    string w2;
    YearRecord* rp = store.find(year - 1);
    bool ok = rp != nullptr && cpiPbs(rp, prev, w2);
    showInflationLine(year, ok, res.cpi, prev.cpi);
    store.addHistory("PBS-weighted CPI " + intText(year) + " | sum(Wg x group index)/sum(Wg) | " + money(res.cpi));
}

inline void pbsFlow(int year) {
    if (year == 0) year = askYear("Selected year");
    if (year == 0) return;
    cout << "\nFixed official PBS 2015-16 national group weights are used. You only enter prices.\n";
    if (store.pbsBaseYear == 0) {
        cout << "\nNo base year or base prices exist for the PBS basket yet.\n";
        const char* items[] = {"Enter a full published CPI value with its year", "Enter the base-year prices item by item"};
        int m = showMenu("MISSING BASE-YEAR DATA", items, 2, "Cancel");
        if (m == 0) return;
        if (m == 1) { manualCpiFlow(year); return; }
        int by = askYear("Base year (its prices become CPI = 100)");
        if (by == 0) return;
        store.pbsBaseYear = by;
        store.getOrCreate(by);
        store.dirty = true;
        pbsPriceFlow(by, true);
    }
    const char* items[] = {"Enter or edit prices for the selected year", "Show the CPI result",
                           "Enter or edit base-year prices"};
    while (true) {
        cout << "\nBase year " << store.pbsBaseYear << " | selected year " << year << "\n";
        int m = showMenu("PBS-WEIGHTED CPI", items, 3, "Return");
        if (m == 0) return;
        if (m == 1) {
            if (year == store.pbsBaseYear) { cout << "  " << year << " is the base year: its CPI is 100.\n"; continue; }
            if (!allowItemPrices(year)) continue;
            pbsPriceFlow(year, false);
            showPbsResult(year);
        } else if (m == 2) {
            showPbsResult(year);
        } else {
            pbsPriceFlow(store.pbsBaseYear, true);
        }
    }
}

// ---------------------------------------------- custom Laspeyres CPI
inline void showCustomBasket() {
    cout << "\nCUSTOM BASKET (base year " << (store.basketBase > 0 ? intText(store.basketBase) : "not chosen") << ")\n";
    if (store.basket.size() == 0) {
        cout << "  The basket is empty.\n";
        return;
    }
    cout << "  " << padR("No.", 4) << padR("Item", 22) << padR("Unit", 10) << padL("Q0 (user)", 12) << padL("P0 base", 12) << "\n";
    int i = 1;
    for (LinkedList<BasketItem>::Node* p = store.basket.first(); p != nullptr; p = p->next) {
        cout << "  " << padR(intText(i), 4) << padR(p->data.name, 22) << padR(p->data.unit.empty() ? "-" : p->data.unit, 10)
             << padL(p->data.qty > 0 ? money(p->data.qty) : "N/A", 12) << padL(money(p->data.basePrice), 12) << "\n";
        i++;
    }
    cout << "  Q0 = fixed base quantity defined by the user (NOT an official PBS quantity).\n";
}

inline bool customPricesExist() {
    DynamicArray<int> ys;
    store.years(ys);
    for (int i = 0; i < ys.size(); i++) {
        if (store.find(ys[i])->basketPrices.size() > 0) return true;
    }
    return false;
}

inline void addCustomItem() {
    cout << "  Item name (Enter = stop): ";
    string name = trim(readLine());
    if (name.empty()) return;
    if (name.find(',') != string::npos) { cout << "  Please do not use commas in the name.\n"; return; }
    if (store.findBasketItem(name) >= 0) { cout << "  '" << name << "' is already in the basket.\n"; return; }
    cout << "  Unit (for example kg, litre, dozen): ";
    string unit = trim(readLine());
    if (unit.find(',') != string::npos) { cout << "  Please do not use commas in the unit.\n"; return; }
    BasketItem b;
    b.group = 0;
    b.name = name;
    b.unit = unit;
    b.qty = readPositive("  Fixed base quantity Q0 (your own figure): ");
    b.basePrice = readPositive("  Base-year (" + intText(store.basketBase) + ") price P0: ");
    store.basket.insertBack(b);
    store.dirty = true;
    cout << "  Added.\n";
}

inline void showCustomResult(int year) {
    YearRecord* r = store.find(year);
    if (r == nullptr) { cout << "  No data for " << year << ".\n"; return; }
    cout << "\nCUSTOM LASPEYRES CPI - " << year << " (base year " << store.basketBase << ")\n";
    cout << "  " << padR("Item", 18) << padR("Unit", 7) << padL("Q0", 9) << padL("P0", 9) << padL("Pt", 9) << padL("P0 x Q0", 11) << padL("Pt x Q0", 11) << "\n";
    double sumBase = 0, sumNow = 0;
    int missing = 0;
    for (LinkedList<BasketItem>::Node* p = store.basket.first(); p != nullptr; p = p->next) {
        double pt = 0;
        bool has = (year == store.basketBase) ? (pt = p->data.basePrice, true) : basketPriceOf(r, p->data.name, pt);
        bool full = has && p->data.qty > 0;
        cout << "  " << padR(p->data.name, 18) << padR(p->data.unit.empty() ? "-" : p->data.unit, 7)
             << padL(p->data.qty > 0 ? money(p->data.qty) : "N/A", 9) << padL(money(p->data.basePrice), 9)
             << padL(has ? money(pt) : "N/A", 9)
             << padL(p->data.qty > 0 ? money(p->data.basePrice * p->data.qty) : "N/A", 11)
             << padL(full ? money(pt * p->data.qty) : "N/A", 11) << "\n";
        if (full) { sumBase += p->data.basePrice * p->data.qty; sumNow += pt * p->data.qty; }
        else missing++;
    }
    double cpi = 0;
    string why;
    if (!cpiCustom(r, cpi, why)) {
        cout << "\n  CPI: N/A - " << why << ". No CPI is calculated from incomplete data.\n";
        return;
    }
    cout << "\n  Method          : Custom Laspeyres CPI (quantities are user-defined)\n";
    cout << "  Items available : " << store.basket.size() - missing << " of " << store.basket.size() << "\n";
    cout << "  Sum(P0 x Q0) = " << money(sumBase) << "     Sum(Pt x Q0) = " << money(sumNow) << "\n";
    cout << "  CPI = Sum(Pt x Q0) / Sum(P0 x Q0) x 100 = " << money(sumNow) << " / " << money(sumBase) << " x 100 = " << money(cpi) << "\n";
    YearRecord* rp = store.find(year - 1);
    double prev = 0;
    string w2;
    bool ok = rp != nullptr && cpiCustom(rp, prev, w2);
    showInflationLine(year, ok, cpi, prev);
    store.addHistory("Custom Laspeyres CPI " + intText(year) + " | sum(Pt x Q0)/sum(P0 x Q0) x 100 | " + money(cpi));
}

inline void customFlow(int year) {
    if (year == 0) year = askYear("Selected year");
    if (year == 0) return;
    if (store.basket.size() == 0 || store.basketBase == 0) {
        cout << "\nNo reference basket (base-year items, quantities and prices) exists yet.\n";
        const char* items[] = {"Enter a full published CPI value with its year", "Enter the base basket item by item"};
        int m = showMenu("MISSING BASE-YEAR DATA", items, 2, "Cancel");
        if (m == 0) return;
        if (m == 1) { manualCpiFlow(year); return; }
        if (store.basketBase == 0) {
            int by = askYear("Base year of the basket (its prices become CPI = 100)");
            if (by == 0) return;
            store.basketBase = by;
            store.getOrCreate(by);
            store.dirty = true;
        }
        cout << "  Add the base items (press Enter on the name to stop).\n";
        while (true) {
            int before = store.basket.size();
            addCustomItem();
            if (store.basket.size() == before) break;
        }
    }
    const char* items[] = {"Add a basket item", "Correct an item's base price", "Delete a basket item",
                           "Enter current-year prices", "Show the CPI calculation"};
    while (true) {
        showCustomBasket();
        int c = showMenu("CUSTOM LASPEYRES CPI - year " + intText(year), items, 5, "Return");
        if (c == 0) return;
        if ((c == 1 || c == 2 || c == 3) && customPricesExist()) {
            cout << "  The basket is fixed once prices exist for any year (so old results stay valid).\n";
            continue;
        }
        if (c == 1) {
            addCustomItem();
        } else if (c == 2) {
            if (store.basket.size() == 0) { cout << "  The basket is empty.\n"; continue; }
            int pos = readInt("  Number of the item (0 = cancel): ", 0, store.basket.size());
            if (pos == 0) continue;
            store.basket.get(pos - 1).basePrice = readPositive("  New base price: ");
            store.dirty = true;
        } else if (c == 3) {
            if (store.basket.size() == 0) { cout << "  The basket is empty.\n"; continue; }
            int pos = readInt("  Number of the item to delete (0 = cancel): ", 0, store.basket.size());
            if (pos == 0) continue;
            if (askYes("  Delete '" + store.basket.get(pos - 1).name + "'?")) {
                store.basket.removeAt(pos - 1);
                store.dirty = true;
            }
        } else if (c == 4) {
            if (store.basket.size() == 0) { cout << "  Add basket items first.\n"; continue; }
            if (year == store.basketBase) { cout << "  " << year << " is the base year: its CPI is 100.\n"; continue; }
            if (!allowItemPrices(year)) continue;
            YearRecord* r = store.getOrCreate(year);
            cout << "  Enter the " << year << " price of each item (press Enter to leave it missing).\n";
            for (LinkedList<BasketItem>::Node* p = store.basket.first(); p != nullptr; p = p->next) {
                double old = 0;
                bool has = basketPriceOf(r, p->data.name, old);
                string prompt = "  " + p->data.name + " (base " + money(p->data.basePrice) + ")" + (has ? " [now " + money(old) + "]" : "") + ": ";
                double price = 0;
                if (!readOptionalPositive(prompt, price)) continue;
                bool updated = false;
                for (LinkedList<PriceEntry>::Node* q = r->basketPrices.first(); q != nullptr; q = q->next) {
                    if (q->data.name == p->data.name) { q->data.price = price; updated = true; }
                }
                if (!updated) {
                    PriceEntry e;
                    e.name = p->data.name;
                    e.price = price;
                    r->basketPrices.insertBack(e);
                }
                store.dirty = true;
            }
            showCustomResult(year);
        } else {
            showCustomResult(year);
        }
    }
}

// ---------------------------------------------- stored CPI values and inflation between two years
inline void cpiOverview() {
    DynamicArray<int> ys;
    store.years(ys);
    const char* heads[4] = {"Year", "CPI", "Kind of CPI", "Inflation %"};
    Table t;
    t.title = "STORED CPI VALUES";
    t.setHeaders(4, heads);
    for (int i = 0; i < ys.size(); i++) {
        double v = 0, f = 0;
        string w;
        int src = SRC_NONE;
        bool ok = cpiOfSrc(ys[i], v, w, src);
        t.addCell(intText(ys[i]));
        t.addCell(ok ? money(v) : "N/A");
        t.addCell(ok ? srcName(src) : "-");
        t.addCell(cpiInflation(ys[i], f, w) ? money(f) : "N/A");
    }
    t.print();
    if (ys.size() < 2) return;
    if (!askYes("Compare the CPI of two years?")) return;
    int a = askYear("Earlier (previous) year");
    if (a == 0) return;
    int b = askYear("Later (current) year");
    if (b == 0) return;
    double ca = 0, cb = 0;
    string w;
    int sa = SRC_NONE, sb = SRC_NONE;
    if (!cpiOfSrc(a, ca, w, sa)) { cout << "  CPI " << a << ": N/A (" << w << ")\n"; return; }
    if (!cpiOfSrc(b, cb, w, sb)) { cout << "  CPI " << b << ": N/A (" << w << ")\n"; return; }
    if (sa != sb) {
        cout << "  CPI " << a << " is a " << srcName(sa) << " and CPI " << b << " is a " << srcName(sb) << ".\n";
        cout << "  Different kinds of CPI are not compared.\n";
        return;
    }
    cout << "  Inflation = (CPI " << b << " - CPI " << a << ") / CPI " << a << " x 100 = (" << money(cb) << " - " << money(ca) << ") / "
         << money(ca) << " x 100 = " << money((cb - ca) / ca * 100.0) << " %   [" << srcName(sa) << "]\n";
}

inline void cpiMenu() {
    const char* items[] = {"PBS-weighted CPI (fixed official PBS weights)", "Custom Laspeyres basket",
                           "Enter a published CPI value (manual aggregate)", "Stored CPI values and inflation between years"};
    while (true) {
        int c = showMenu("CONSUMER PRICE INDEX (CPI)", items, 4);
        if (c == 0) return;
        if (c == 1) pbsFlow(0);
        else if (c == 2) customFlow(0);
        else if (c == 3) manualCpiFlow(0);
        else cpiOverview();
    }
}

// ------------------------------------------------------------------ make sure a CPI / deflator exists
inline bool ensureCpi(int year, double& out) {
    string why;
    if (cpiOf(year, out, why)) return true;
    cout << "  CPI for " << year << " is not available (" << why << ").\n";
    const char* items[] = {"Enter a published CPI value (manual)", "PBS-weighted CPI (fixed official weights)", "Custom Laspeyres basket"};
    int c = showMenu("CPI FOR " + intText(year), items, 3, "Cancel");
    if (c == 0) return false;
    if (c == 1) manualCpiFlow(year);
    else if (c == 2) pbsFlow(year);
    else customFlow(year);
    return cpiOf(year, out, why);
}

// Two CPI values may only be compared when they are of the same kind (never mixed).
inline bool sameCpiKind(int y1, int y2) {
    double v = 0;
    string w;
    int s1 = SRC_NONE, s2 = SRC_NONE;
    if (!cpiOfSrc(y1, v, w, s1) || !cpiOfSrc(y2, v, w, s2)) return false;
    if (s1 == s2) return true;
    cout << "  CPI " << y1 << " is a " << srcName(s1) << " but CPI " << y2 << " is a " << srcName(s2) << ".\n";
    cout << "  Different kinds of CPI are never mixed, so this cannot be calculated.\n";
    return false;
}

inline bool ensureDeflator(int year, double& out) {
    string why;
    if (deflatorOf(year, out, why)) return true;
    cout << "  Deflator for " << year << " is not available (" << why << ").\n";
    const char* items[] = {"Type the deflator directly", "Enter nominal and real GDP (whole or by item)"};
    int c = showMenu("DEFLATOR FOR " + intText(year), items, 2, "Cancel");
    if (c == 0) return false;
    if (c == 1) {
        double v = readPositive("  GDP deflator for " + intText(year) + ": ");
        store.setField(store.getOrCreate(year), F_DEFL, v);
    } else {
        double tmp = 0;
        if (!ensureGdp(year, 0, tmp)) return false;
        if (!ensureGdp(year, 1, tmp)) return false;
    }
    return deflatorOf(year, out, why);
}

inline string inflationMeaning(double rate) {
    if (rate > 0) return "Prices rose by " + money(rate) + " % compared with the previous year.";
    if (rate < 0) return "Prices fell by " + money(-rate) + " % (deflation).";
    return "Prices did not change.";
}

// ------------------------------------------------------------------ 1. calculate inflation
inline void calculateInflation() {
    banner("CALCULATE INFLATION FOR A YEAR");
    int year = askYear("Year");
    if (year == 0) return;
    cout << "1. By GDP deflator   2. By Consumer Price Index (CPI)\n";
    int method = readInt("Choose: ", 1, 2);
    double now = 0, before = 0;
    if (method == 1) {
        if (!ensureDeflator(year, now)) return;
        if (!ensureDeflator(year - 1, before)) return;
    } else {
        if (!ensureCpi(year, now)) return;
        if (!ensureCpi(year - 1, before)) return;
        if (!sameCpiKind(year, year - 1)) return;
    }
    if (before == 0) { cout << "  The previous value is zero, so inflation cannot be calculated.\n"; return; }
    double rate = (now - before) / before * 100.0;
    string name = (method == 1) ? "Deflator" : "CPI";
    cout << "\nInflation = ((" << name << " " << year << " - " << name << " " << (year - 1) << ") / " << name << " " << (year - 1) << ") x 100\n";
    cout << "          = ((" << money(now) << " - " << money(before) << ") / " << money(before) << ") x 100 = " << money(rate) << " %\n";
    cout << inflationMeaning(rate) << "\n";
    store.addHistory(string(name) + " inflation " + intText(year) + " | (Pt - Pt-1) / Pt-1 x 100 | " + money(rate) + " %");
}

// ------------------------------------------------------------------ 2. annual history
inline void annualHistory() {
    DynamicArray<int> ys;
    store.years(ys);
    const char* heads[5] = {"Year", "CPI", "CPI inflation %", "Deflator", "Deflator inflation %"};
    Table t;
    t.title = "ANNUAL INFLATION HISTORY";
    t.setHeaders(5, heads);
    for (int i = 0; i < ys.size(); i++) {
        double v = 0;
        string w;
        t.addCell(intText(ys[i]));
        t.addCell(cpiOf(ys[i], v, w) ? money(v) : "N/A");
        t.addCell(cpiInflation(ys[i], v, w) ? money(v) : "N/A");
        t.addCell(deflatorOf(ys[i], v, w) ? money(v) : "N/A");
        t.addCell(deflatorInflation(ys[i], v, w) ? money(v) : "N/A");
    }
    t.showAndOffer("InflationHistory");
}

// ------------------------------------------------------------------ 3. compare years
inline void compareInflation() {
    banner("COMPARE INFLATION BETWEEN YEARS");
    cout << "1. CPI inflation   2. Deflator inflation\n";
    int method = readInt("Choose: ", 1, 2);
    int n = readInt("How many years to compare (2 to 10)? ", 2, 10);
    const char* heads[3] = {"Year", "Inflation %", "Change from previous row"};
    Table t;
    t.title = string("INFLATION COMPARISON (") + (method == 1 ? "CPI" : "GDP deflator") + ")";
    t.setHeaders(3, heads);
    bool havePrev = false;
    double prev = 0;
    for (int i = 0; i < n; i++) {
        int y = askYear("Year " + intText(i + 1));
        if (y == 0) return;
        double v = 0;
        string w;
        bool ok = (method == 1) ? cpiInflation(y, v, w) : deflatorInflation(y, v, w);
        t.addCell(intText(y));
        t.addCell(ok ? money(v) : "N/A");
        if (ok && havePrev) t.addCell(money(v - prev) + " points");
        else t.addCell("-");
        if (ok) { prev = v; havePrev = true; }
    }
    t.showAndOffer("InflationCompare");
}

// ------------------------------------------------------------------ 4. ranking
inline void inflationRanking() {
    int inds[2] = {IND_CPI_INFL, IND_DEFL_INFL};
    rankingScreen("INFLATION MAX / MIN AND RANKING", inds, 2);
}

// ------------------------------------------------------------------ 5. purchasing power
inline void purchasingPower() {
    banner("PURCHASING POWER CALCULATOR");
    double amount = readPositive("Amount (Rs.): ");
    int a = askYear("Year of the amount");
    if (a == 0) return;
    int b = askYear("Compare with year");
    if (b == 0) return;
    double cpiA = 0, cpiB = 0;
    if (!ensureCpi(a, cpiA)) return;
    if (!ensureCpi(b, cpiB)) return;
    if (!sameCpiKind(a, b)) return;
    double valueInB = amount * cpiB / cpiA;
    cout << "\nValue in year B = Amount x (CPI B / CPI A)\n";
    cout << "                = " << money(amount) << " x (" << money(cpiB) << " / " << money(cpiA) << ") = " << money(valueInB) << "\n";
    cout << "Rs. " << money(amount) << " in " << a << " has the same buying power as Rs. " << money(valueInB) << " in " << b << ".\n";
    double change = (cpiA / cpiB - 1.0) * 100.0;
    if (change < 0) cout << "Rs. " << money(amount) << " from " << a << " buys " << money(-change) << " % LESS in " << b << ".\n";
    else if (change > 0) cout << "Rs. " << money(amount) << " from " << a << " buys " << money(change) << " % MORE in " << b << ".\n";
    else cout << "The buying power is the same.\n";
    store.addHistory("Purchasing power " + intText(a) + " to " + intText(b) + " | amount x CPIb / CPIa | " + money(valueInB));
}

// ------------------------------------------------------------------ 6. summary
inline void inflationSummary() {
    banner("INFLATION SUMMARY AND ANALYSIS");
    cout << "1. CPI inflation   2. Deflator inflation\n";
    int method = readInt("Choose: ", 1, 2);
    DynamicArray<int> ys;
    store.years(ys);
    int count = 0, minYear = 0, maxYear = 0, lastYear = 0, prevYear = 0;
    double sum = 0, minV = 0, maxV = 0, last = 0, prev = 0;
    for (int i = 0; i < ys.size(); i++) {
        double v = 0;
        string w;
        bool ok = (method == 1) ? cpiInflation(ys[i], v, w) : deflatorInflation(ys[i], v, w);
        if (!ok) continue;
        count++;
        sum += v;
        if (count == 1 || v < minV) { minV = v; minYear = ys[i]; }
        if (count == 1 || v > maxV) { maxV = v; maxYear = ys[i]; }
        prev = last; prevYear = lastYear;
        last = v; lastYear = ys[i];
    }
    if (count == 0) {
        cout << "  No inflation values can be calculated yet. Enter CPI or GDP data for consecutive years.\n";
        return;
    }
    cout << "\nYears with an inflation value: " << count << "\n";
    cout << "Average inflation : " << money(sum / count) << " %\n";
    cout << "Lowest            : " << money(minV) << " % in " << minYear << "\n";
    cout << "Highest           : " << money(maxV) << " % in " << maxYear << "\n";
    cout << "Latest            : " << money(last) << " % in " << lastYear << "\n";
    if (count >= 2) {
        cout << "Trend             : inflation " << (last > prev ? "rose" : (last < prev ? "fell" : "stayed the same"))
             << " from " << money(prev) << " % (" << prevYear << ") to " << money(last) << " % (" << lastYear << ").\n";
    }
}

// ------------------------------------------------------------------ 7. interest rates
// Fisher relation (percent converted to decimal and back):
//   Nominal = (1 + Real) x (1 + Inflation) - 1        Real = (1 + Nominal) / (1 + Inflation) - 1
inline void interestRates() {
    const char* items[] = {"Real interest rate (from nominal rate and inflation)", "Nominal interest rate (from real rate and inflation)"};
    while (true) {
        int c = showMenu("INTEREST RATES", items, 2);
        if (c == 0) return;
        double infl = 0;
        int year = 0;
        cout << "Inflation: 1. use CPI inflation of a year   2. type it\n";
        if (readInt("Choose: ", 1, 2) == 1) {
            year = askYear("Year");
            if (year == 0) continue;
            string w;
            if (!cpiInflation(year, infl, w)) {
                double tmp = 0;
                int src = SRC_NONE;
                if (!cpiOfSrc(year - 1, tmp, w, src)) {
                    cout << "  Annual inflation requires CPI data for both the selected year and the previous year. "
                         << "The previous year's CPI is not available.\n";
                } else {
                    cout << "  CPI inflation for " << year << " is not available (" << w << ").\n";
                }
                cout << "  You can add the missing CPI now: type the full published value, or enter the basket and calculate it.\n";
                if (askYes("  Add the missing CPI now?") && ensureCpi(year, tmp) && ensureCpi(year - 1, tmp)
                    && sameCpiKind(year, year - 1)) {
                    cpiInflation(year, infl, w);
                } else {
                    year = 0;
                    infl = readNumber("  Type the inflation rate (%): ", -99.99, 10000, true);
                }
            }
            if (year != 0) cout << "  CPI inflation " << year << " = " << money(infl) << " %  (use it to estimate the interest rate)\n";
        } else {
            infl = readNumber("  Inflation rate (%): ", -99.99, 10000, true);
        }
        double inflDec = infl / 100.0;
        if (c == 1) {
            double nominal = readNumber("  Nominal interest rate (%): ", -99.99, 10000, true);
            double nomDec = nominal / 100.0;
            double realDec = (1 + nomDec) / (1 + inflDec) - 1;
            cout << "\nInputs : nominal = " << money(nominal) << " %, inflation = " << money(infl) << " %\n";
            cout << "Formula: Real = (1 + Nominal) / (1 + Inflation) - 1\n";
            cout << "       = (1 + " << money(nomDec, 4) << ") / (1 + " << money(inflDec, 4) << ") - 1 = " << money(realDec, 4) << "\n";
            cout << "Real interest rate = " << money(realDec * 100.0) << " %\n";
            if (realDec < 0) cout << "The real rate is negative: inflation is eroding the return.\n";
            if (year != 0 && askYes("Save the nominal rate for " + intText(year) + "?")) {
                store.setField(store.getOrCreate(year), F_INTEREST, nominal);
            }
            store.addHistory("Real interest rate | (1+Nominal)/(1+Inflation)-1 | " + money(realDec * 100.0) + " %");
        } else {
            double real = readNumber("  Real interest rate (%): ", -99.99, 10000, true);
            double realDec = real / 100.0;
            double nomDec = (1 + realDec) * (1 + inflDec) - 1;
            cout << "\nInputs : real = " << money(real) << " %, inflation = " << money(infl) << " %\n";
            cout << "Formula: Nominal = (1 + Real) x (1 + Inflation) - 1\n";
            cout << "       = (1 + " << money(realDec, 4) << ") x (1 + " << money(inflDec, 4) << ") - 1 = " << money(nomDec, 4) << "\n";
            cout << "Nominal interest rate = " << money(nomDec * 100.0) << " %\n";
            if (year != 0 && askYes("Save this nominal rate for " + intText(year) + "?")) {
                store.setField(store.getOrCreate(year), F_INTEREST, nomDec * 100.0);
            }
            store.addHistory("Nominal interest rate | (1+Real)(1+Inflation)-1 | " + money(nomDec * 100.0) + " %");
        }
    }
}

// ------------------------------------------------------------------ module menu
inline void inflationMenu() {
    const char* items[] = {"Calculate Inflation for a Year", "Annual Inflation History", "Compare Inflation Between Years",
                           "Max / Min and Ranking", "Purchasing Power Calculator", "Inflation Summary and Analysis",
                           "Interest Rates (real and nominal)", "Consumer Price Index (CPI) Module"};
    while (true) {
        int c = showMenu("PAKISTAN INFLATION", items, 8);
        if (c == 0) return;
        if (c == 1) calculateInflation();
        else if (c == 2) annualHistory();
        else if (c == 3) compareInflation();
        else if (c == 4) inflationRanking();
        else if (c == 5) purchasingPower();
        else if (c == 6) inflationSummary();
        else if (c == 7) interestRates();
        else if (c == 8) cpiMenu();
    }
}
