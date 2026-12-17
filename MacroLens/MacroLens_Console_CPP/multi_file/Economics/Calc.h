#pragma once
// Calc.h
// All the economic calculations. These functions NEVER print or ask the user anything.
// They return true when the answer could be calculated, and false (with a reason in 'why')
// when something is missing. Missing is never treated as zero.


// ================================================================= GDP
inline double listTotal(LinkedList<Entry>& list) {
    double total = 0;
    for (LinkedList<Entry>::Node* p = list.first(); p != nullptr; p = p->next) total += p->data.value();
    return total;
}

// mode 0 = nominal, 1 = real. Total of one component (needs entries or an explicit "zero").
inline bool compTotal(YearRecord* r, int mode, int comp, double& out) {
    if (store.modeOf(r, mode) != 2) return false;
    LinkedList<Entry>& list = store.items(r, mode, comp);
    if (list.size() > 0) {
        out = listTotal(list);
        return true;
    }
    bool zero = (mode == 0) ? r->nomZero[comp] : r->realZero[comp];
    if (zero) {
        out = 0;
        return true;
    }
    return false;
}

// GDP of a year. Full amount, or C + I + G + (X - M) from sector entries.
inline bool gdpOf(YearRecord* r, int mode, double& out, string& why) {
    if (r == nullptr) {
        why = "no data for this year";
        return false;
    }
    int m = store.modeOf(r, mode);
    if (m == 0) {
        why = string(mode == 0 ? "nominal" : "real") + " GDP not entered";
        return false;
    }
    if (m == 1) {
        out = (mode == 0) ? r->nomFull : r->realFull;
        return true;
    }
    double t[NCOMP];
    for (int c = 0; c < NCOMP; c++) {
        if (!compTotal(r, mode, c, t[c])) {
            why = string(COMP_NAME[c]) + " not entered";
            return false;
        }
    }
    out = t[COMP_C] + t[COMP_I] + t[COMP_G] + (t[COMP_X] - t[COMP_M]);
    return true;
}

inline bool nominalGdp(int year, double& out, string& why) {
    return gdpOf(store.find(year), 0, out, why);
}

inline bool realGdp(int year, double& out, string& why) {
    return gdpOf(store.find(year), 1, out, why);
}

// Nominal component value (only when GDP was entered by sector).
inline bool nominalComp(int year, int comp, double& out) {
    YearRecord* r = store.find(year);
    if (r == nullptr) return false;
    return compTotal(r, 0, comp, out);
}

// Net exports = X - M
inline bool netExports(int year, double& out) {
    double x, m;
    if (!nominalComp(year, COMP_X, x) || !nominalComp(year, COMP_M, m)) return false;
    out = x - m;
    return true;
}

// GDP deflator = nominal / real x 100 (or the typed deflator).
inline bool deflatorOf(int year, double& out, string& why) {
    YearRecord* r = store.find(year);
    if (r != nullptr && r->f[F_DEFL].has) {
        out = r->f[F_DEFL].v;
        return true;
    }
    double n, re;
    string w1, w2;
    if (!nominalGdp(year, n, w1)) { why = w1; return false; }
    if (!realGdp(year, re, w2)) { why = w2; return false; }
    if (re <= 0) { why = "real GDP is zero"; return false; }
    out = n / re * 100.0;
    return true;
}

// Growth % between year-1 and year. mode 0 = nominal, 1 = real.
inline bool gdpGrowth(int year, int mode, double& out, string& why) {
    double now, before;
    string w;
    if (!gdpOf(store.find(year), mode, now, w)) { why = intText(year) + ": " + w; return false; }
    if (!gdpOf(store.find(year - 1), mode, before, w)) { why = intText(year - 1) + ": " + w; return false; }
    if (before == 0) { why = "previous year GDP is zero"; return false; }
    out = (now - before) / before * 100.0;
    return true;
}

inline bool perCapita(int year, int mode, double& out, string& why) {
    double g;
    if (!gdpOf(store.find(year), mode, g, why)) return false;
    YearRecord* r = store.find(year);
    if (!r->f[F_POP].has || r->f[F_POP].v <= 0) {
        why = "population missing";
        return false;
    }
    out = g / (r->f[F_POP].v * 1e6);   // GDP in Rs. / people = Rs. per person
    return true;
}

// ================================================================= CPI
// Three kinds of CPI exist. They are NEVER added together or mixed in one calculation:
//   1. PBS-weighted CPI   : fixed official PBS 2015-16 national group weights with price relatives
//   2. Custom Laspeyres   : the user's own basket with fixed user-defined base quantities
//   3. Manually entered   : a published CPI index typed by the user (an aggregate value only)
enum { SRC_NONE = 0, SRC_MANUAL, SRC_CUSTOM, SRC_PBS };

inline string srcName(int s) {
    if (s == SRC_MANUAL) return "Manually entered historical CPI";
    if (s == SRC_CUSTOM) return "Custom Laspeyres CPI";
    if (s == SRC_PBS) return "PBS-weighted CPI";
    return "none";
}

// Find the current-year price of a custom basket item in a year record.
inline bool basketPriceOf(YearRecord* r, const string& name, double& price) {
    for (LinkedList<PriceEntry>::Node* p = r->basketPrices.first(); p != nullptr; p = p->next) {
        if (p->data.name == name) {
            price = p->data.price;
            return true;
        }
    }
    return false;
}

// Find the stored price of one PBS commodity (in the base-year list or in a year's list).
inline bool pbsFind(LinkedList<PbsPrice>& list, int cov, int idx, double& price) {
    for (LinkedList<PbsPrice>::Node* p = list.first(); p != nullptr; p = p->next) {
        if (p->data.cov == cov && p->data.idx == idx) {
            price = p->data.price;
            return true;
        }
    }
    return false;
}

struct PbsResult {
    int used;           // items with both a base price and a price for the year
    int missing;        // items without one of the two prices
    int groupsUsed;     // groups that have at least one usable item
    double weightUsed;  // sum of the official weights of those groups
    double cpi;
    PbsResult() : used(0), missing(0), groupsUsed(0), weightUsed(0), cpi(0) {}
};

// Group index = average of the price relatives (Pit / Pi0 x 100) of the items entered in the group.
// PBS-weighted CPI = sum(Wg x group index) / sum(Wg) over the groups that have items, where Wg is
// the FIXED official national weight of the group. Missing prices are left out (never zero).
inline bool pbsGroupIndex(YearRecord* r, int g, double& index, int& used, int& missing) {
    double sum = 0;
    used = 0;
    missing = 0;
    for (int i = 0; i < N_ITEMS; i++) {
        if (PBS_ITEMS[i].group != g) continue;
        double p0 = 0, pt = 0;
        if (pbsFind(store.pbsBase, 0, i, p0) && pbsFind(r->pbsPrices, 0, i, pt) && p0 > 0) {
            sum += pt / p0 * 100.0;
            used++;
        } else {
            missing++;
        }
    }
    if (used == 0) return false;
    index = sum / used;
    return true;
}

inline bool cpiPbs(YearRecord* r, PbsResult& res, string& why) {
    res = PbsResult();
    if (store.pbsBaseYear == 0) {
        why = "no PBS base year / base prices entered";
        return false;
    }
    if (r->year == store.pbsBaseYear) {   // the base year is 100 by definition
        res.used = N_ITEMS;
        res.groupsUsed = NGROUPS;
        res.weightUsed = groupWeightTotal();
        res.cpi = 100;
        return true;
    }
    double top = 0;
    for (int g = 0; g < NGROUPS; g++) {
        double index = 0;
        int used = 0, missing = 0;
        bool ok = pbsGroupIndex(r, g, index, used, missing);
        res.used += used;
        res.missing += missing;
        if (!ok) continue;
        top += NATIONAL_GROUP_WEIGHT[g] * index;
        res.weightUsed += NATIONAL_GROUP_WEIGHT[g];
        res.groupsUsed++;
    }
    if (res.groupsUsed == 0) {
        why = "no item has both a base price and a " + intText(r->year) + " price";
        return false;
    }
    res.cpi = top / res.weightUsed;
    return true;
}

// Custom Laspeyres CPI = sum(Pt x Q0) / sum(P0 x Q0) x 100. Every item needs Q0, P0 and Pt.
inline bool cpiCustom(YearRecord* r, double& out, string& why) {
    if (store.basket.size() == 0) {
        why = "no custom basket created";
        return false;
    }
    if (store.basketBase == 0) {
        why = "no base year chosen for the custom basket";
        return false;
    }
    double sumBase = 0, sumNow = 0;
    for (LinkedList<BasketItem>::Node* p = store.basket.first(); p != nullptr; p = p->next) {
        if (p->data.qty <= 0 || p->data.basePrice <= 0) {
            why = "base quantity or base price of '" + p->data.name + "' is missing";
            return false;
        }
        double price = 0;
        if (r->year == store.basketBase) {
            price = p->data.basePrice;
        } else if (!basketPriceOf(r, p->data.name, price)) {
            why = "price of '" + p->data.name + "' missing for " + intText(r->year);
            return false;
        }
        sumBase += p->data.basePrice * p->data.qty;
        sumNow += price * p->data.qty;
    }
    out = sumNow / sumBase * 100.0;
    return true;
}

// CPI of a year with its kind: a typed index if there is one, otherwise a calculated one.
inline bool cpiOfSrc(int year, double& out, string& why, int& src) {
    src = SRC_NONE;
    YearRecord* r = store.find(year);
    if (r == nullptr) {
        why = "no data for " + intText(year);
        return false;
    }
    if (r->f[F_CPI].has) {
        out = r->f[F_CPI].v;
        src = SRC_MANUAL;
        return true;
    }
    string whyCustom, whyPbs;
    if (cpiCustom(r, out, whyCustom)) { src = SRC_CUSTOM; return true; }
    PbsResult res;
    if (cpiPbs(r, res, whyPbs)) { out = res.cpi; src = SRC_PBS; return true; }
    if (store.basket.size() > 0) why = whyCustom;
    else if (store.pbsBaseYear != 0) why = whyPbs;
    else why = "no CPI entered or calculated";
    return false;
}

inline bool cpiOf(int year, double& out, string& why) {
    int src = SRC_NONE;
    return cpiOfSrc(year, out, why, src);
}

// Inflation = (CPI now - CPI before) / CPI before x 100. Both CPIs must be of the same kind.
inline bool cpiInflation(int year, double& out, string& why) {
    double now = 0, before = 0;
    int s1 = SRC_NONE, s2 = SRC_NONE;
    string w;
    if (!cpiOfSrc(year, now, w, s1)) { why = "CPI " + intText(year) + ": " + w; return false; }
    if (!cpiOfSrc(year - 1, before, w, s2)) { why = "CPI " + intText(year - 1) + ": " + w; return false; }
    if (s1 != s2) {
        why = "CPI " + intText(year) + " is a " + srcName(s1) + " but CPI " + intText(year - 1) + " is a " + srcName(s2)
              + " (different kinds are not mixed)";
        return false;
    }
    if (before == 0) { why = "previous CPI is zero"; return false; }
    out = (now - before) / before * 100.0;
    return true;
}

inline bool deflatorInflation(int year, double& out, string& why) {
    double now, before;
    string w;
    if (!deflatorOf(year, now, w)) { why = "deflator " + intText(year) + ": " + w; return false; }
    if (!deflatorOf(year - 1, before, w)) { why = "deflator " + intText(year - 1) + ": " + w; return false; }
    if (before == 0) { why = "previous deflator is zero"; return false; }
    out = (now - before) / before * 100.0;
    return true;
}

// ================================================================= other analysis
// National saving: needs GDP (as income Y), C, G, tax revenue and transfers.
struct SavingResult {
    double Y, C, G, T, tax, transfers;
    double privateSaving, publicSaving, nationalSaving, rate;
};

inline bool nationalSaving(int year, SavingResult& s, string& missing) {
    YearRecord* r = store.find(year);
    missing = "";
    if (r == nullptr) {
        missing = "no data for this year";
        return false;
    }
    string w;
    bool ok = true;
    if (!nominalGdp(year, s.Y, w)) { missing += "nominal GDP, "; ok = false; }
    if (!nominalComp(year, COMP_C, s.C)) { missing += "consumption (by sector), "; ok = false; }
    if (!nominalComp(year, COMP_G, s.G)) { missing += "government spending (by sector), "; ok = false; }
    if (!r->f[F_TAX].has) { missing += "tax revenue, "; ok = false; }
    if (!r->f[F_TRANS].has) { missing += "transfers, "; ok = false; }
    if (!ok) return false;
    s.tax = r->f[F_TAX].v;
    s.transfers = r->f[F_TRANS].v;
    s.T = s.tax - s.transfers;
    s.privateSaving = s.Y - s.T - s.C;
    s.publicSaving = s.T - s.G;
    s.nationalSaving = s.Y - s.C - s.G;
    s.rate = (s.Y != 0) ? s.nationalSaving / s.Y * 100.0 : 0;
    return true;
}

// ================================================================= statistics
inline double meanOf(double* a, int n) {
    double s = 0;
    for (int i = 0; i < n; i++) s += a[i];
    return n > 0 ? s / n : 0;
}

// Pearson correlation r, and the regression line y = a + b x.
struct Fit {
    double a, b, r, r2;
    int n;
};

inline bool linearFit(double* x, double* y, int n, Fit& f) {
    f.n = n;
    if (n < 2) return false;
    double sx = 0, sy = 0, sxy = 0, sxx = 0, syy = 0;
    for (int i = 0; i < n; i++) {
        sx += x[i];
        sy += y[i];
        sxy += x[i] * y[i];
        sxx += x[i] * x[i];
        syy += y[i] * y[i];
    }
    double denX = n * sxx - sx * sx;
    double denY = n * syy - sy * sy;
    if (denX == 0) return false;
    f.b = (n * sxy - sx * sy) / denX;
    f.a = sy / n - f.b * (sx / n);
    if (denY == 0) {
        f.r = 0;      // y never changes: no correlation can be measured
        f.r2 = 0;
        return true;
    }
    f.r = (n * sxy - sx * sy) / std::sqrt(denX * denY);
    f.r2 = f.r * f.r;
    return true;
}

// ================================================================= indicators (for ranking and relationships)
enum {
    IND_REAL_GROWTH = 0, IND_NOM_GROWTH, IND_CPI_INFL, IND_DEFL_INFL, IND_NOM_GDP, IND_REAL_GDP,
    IND_POP, IND_UNEMP, IND_INV_SHARE, IND_EXP_SHARE, IND_CONS_SHARE, IND_PERCAPITA
};
const int NIND = 12;
static const char* const IND_NAME[NIND] = {
    "Real GDP growth (%)", "Nominal GDP growth (%)", "CPI inflation (%)", "Deflator inflation (%)",
    "Nominal GDP", "Real GDP", "Population (millions)", "Unemployment (%)",
    "Investment (% of GDP)", "Exports (% of GDP)", "Consumption (% of GDP)", "GDP per capita (nominal)"
};

inline bool shareOfGdp(int year, int comp, double& out) {
    double c, g;
    string w;
    if (!nominalComp(year, comp, c)) return false;
    if (!nominalGdp(year, g, w) || g == 0) return false;
    out = c / g * 100.0;
    return true;
}

inline bool indicatorValue(int ind, int year, double& out) {
    string w;
    YearRecord* r = store.find(year);
    if (r == nullptr) return false;
    switch (ind) {
        case IND_REAL_GROWTH: return gdpGrowth(year, 1, out, w);
        case IND_NOM_GROWTH: return gdpGrowth(year, 0, out, w);
        case IND_CPI_INFL: return cpiInflation(year, out, w);
        case IND_DEFL_INFL: return deflatorInflation(year, out, w);
        case IND_NOM_GDP: return nominalGdp(year, out, w);
        case IND_REAL_GDP: return realGdp(year, out, w);
        case IND_POP:
            if (!r->f[F_POP].has) return false;
            out = r->f[F_POP].v;
            return true;
        case IND_UNEMP:
            if (!r->f[F_UNEMP].has) return false;
            out = r->f[F_UNEMP].v;
            return true;
        case IND_INV_SHARE: return shareOfGdp(year, COMP_I, out);
        case IND_EXP_SHARE: return shareOfGdp(year, COMP_X, out);
        case IND_CONS_SHARE: return shareOfGdp(year, COMP_C, out);
        case IND_PERCAPITA: return perCapita(year, 0, out, w);
    }
    return false;
}

// ================================================================= ranking
struct YearValue {
    int year;
    double value;
    YearValue() : year(0), value(0) {}
};

inline bool lowToHigh(const YearValue& a, const YearValue& b) { return a.value < b.value; }
inline bool highToLow(const YearValue& a, const YearValue& b) { return a.value > b.value; }

// Top-K using a heap of size K. highest = true gives the K biggest values (best first).
inline void topK(DynamicArray<YearValue>& all, int k, bool highest, DynamicArray<YearValue>& result, long& comparisons) {
    // For the K biggest we keep a min-heap (the smallest kept value sits on top and is thrown out).
    // For the K smallest we keep a max-heap (the biggest kept value sits on top and is thrown out).
    MinHeap<YearValue> heap(highest ? lowToHigh : highToLow);
    for (int i = 0; i < all.size(); i++) {
        heap.insert(all[i]);
        if (heap.size() > k) {
            YearValue thrown;
            heap.extractMin(thrown);
        }
    }
    comparisons = heap.comparisons;
    DynamicArray<YearValue> reversed;
    YearValue v;
    while (heap.extractMin(v)) reversed.push_back(v);
    for (int i = reversed.size() - 1; i >= 0; i--) result.push_back(reversed[i]);   // best first
}
