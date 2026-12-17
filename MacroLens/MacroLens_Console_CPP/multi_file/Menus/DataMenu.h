#pragma once
// DataMenu.h
// Module 7: Data Management (browse, completeness, edit simple inputs, delete, undo, CSV, search, save)


// ------------------------------------------------------------------ 1. browse tables
inline void browseTables() {
    const char* items[] = {"Nominal GDP", "Real GDP", "Deflator and growth", "Population and per capita",
                           "CPI and inflation", "National saving", "Government finance", "Unemployment and interest rate",
                           "Sector entries (read-only)", "Custom CPI basket (read-only)"};
    while (true) {
        int c = showMenu("BROWSE TABLES (view only; columns marked 'calc' are calculated)", items, 10);
        if (c == 0) return;
        DynamicArray<int> ys;
        store.years(ys);
        Table t;
        string w;
        double v = 0;
        if (c == 1) {
            const char* h[4] = {"Year", "Entry mode", "Nominal GDP (calc)", "Per capita (calc)"};
            t.title = "NOMINAL GDP (" + store.scaleLabel + ")";
            t.setHeaders(4, h);
            for (int i = 0; i < ys.size(); i++) {
                YearRecord* r = store.find(ys[i]);
                t.addCell(intText(ys[i]));
                t.addCell(r->nomMode == 0 ? "none" : (r->nomMode == 1 ? "full" : "by item"));
                t.addCell(nominalGdp(ys[i], v, w) ? money(v) : "N/A");
                t.addCell(perCapita(ys[i], 0, v, w) ? money(v) : "N/A");
            }
        } else if (c == 2) {
            const char* h[4] = {"Year", "Entry mode", "Base year", "Real GDP (calc)"};
            t.title = "REAL GDP (" + store.scaleLabel + ")";
            t.setHeaders(4, h);
            for (int i = 0; i < ys.size(); i++) {
                YearRecord* r = store.find(ys[i]);
                t.addCell(intText(ys[i]));
                t.addCell(r->realMode == 0 ? "none" : (r->realMode == 1 ? "full" : "by item"));
                t.addCell(r->realBase > 0 ? intText(r->realBase) : "N/A");
                t.addCell(realGdp(ys[i], v, w) ? money(v) : "N/A");
            }
        } else if (c == 3) {
            const char* h[4] = {"Year", "Deflator (calc)", "Nominal growth % (calc)", "Real growth % (calc)"};
            t.title = "DEFLATOR AND GROWTH";
            t.setHeaders(4, h);
            for (int i = 0; i < ys.size(); i++) {
                t.addCell(intText(ys[i]));
                t.addCell(deflatorOf(ys[i], v, w) ? money(v) : "N/A");
                t.addCell(gdpGrowth(ys[i], 0, v, w) ? money(v) : "N/A");
                t.addCell(gdpGrowth(ys[i], 1, v, w) ? money(v) : "N/A");
            }
        } else if (c == 4) {
            const char* h[3] = {"Year", "Population (millions)", "Per capita (calc)"};
            t.title = "POPULATION AND PER CAPITA GDP";
            t.setHeaders(3, h);
            for (int i = 0; i < ys.size(); i++) {
                YearRecord* r = store.find(ys[i]);
                t.addCell(intText(ys[i]));
                t.addCell(r->f[F_POP].has ? money(r->f[F_POP].v) : "N/A");
                t.addCell(perCapita(ys[i], 0, v, w) ? money(v) : "N/A");
            }
        } else if (c == 5) {
            const char* h[4] = {"Year", "CPI", "CPI inflation % (calc)", "Kind"};
            t.title = "CPI AND INFLATION";
            t.setHeaders(4, h);
            for (int i = 0; i < ys.size(); i++) {
                t.addCell(intText(ys[i]));
                t.addCell(cpiOf(ys[i], v, w) ? money(v) : "N/A");
                t.addCell(cpiInflation(ys[i], v, w) ? money(v) : "N/A");
                { int sr = SRC_NONE; t.addCell(cpiOfSrc(ys[i], v, w, sr) ? (sr == SRC_MANUAL ? "manual" : (sr == SRC_CUSTOM ? "custom" : "PBS")) : "-"); }
            }
        } else if (c == 6) {
            const char* h[5] = {"Year", "Private saving (calc)", "Public saving (calc)", "National saving (calc)", "Saving rate % (calc)"};
            t.title = "NATIONAL SAVING (" + store.scaleLabel + ")";
            t.setHeaders(5, h);
            for (int i = 0; i < ys.size(); i++) {
                SavingResult s;
                string missing;
                bool ok = nationalSaving(ys[i], s, missing);
                t.addCell(intText(ys[i]));
                t.addCell(ok ? money(s.privateSaving) : "N/A");
                t.addCell(ok ? money(s.publicSaving) : "N/A");
                t.addCell(ok ? money(s.nationalSaving) : "N/A");
                t.addCell(ok ? money(s.rate) : "N/A");
            }
        } else if (c == 7) {
            const char* h[5] = {"Year", "Tax revenue", "Transfers", "Govt revenue", "Govt expenditure (override)"};
            t.title = "GOVERNMENT FINANCE (" + store.scaleLabel + ")";
            t.setHeaders(5, h);
            for (int i = 0; i < ys.size(); i++) {
                YearRecord* r = store.find(ys[i]);
                t.addCell(intText(ys[i]));
                t.addCell(r->f[F_TAX].has ? money(r->f[F_TAX].v) : "N/A");
                t.addCell(r->f[F_TRANS].has ? money(r->f[F_TRANS].v) : "N/A");
                t.addCell(r->f[F_GOVREV].has ? money(r->f[F_GOVREV].v) : "N/A");
                t.addCell(r->f[F_GOVEXP].has ? money(r->f[F_GOVEXP].v) : "N/A");
            }
        } else if (c == 8) {
            const char* h[3] = {"Year", "Unemployment %", "Nominal interest rate %"};
            t.title = "UNEMPLOYMENT AND INTEREST RATE";
            t.setHeaders(3, h);
            for (int i = 0; i < ys.size(); i++) {
                YearRecord* r = store.find(ys[i]);
                t.addCell(intText(ys[i]));
                t.addCell(r->f[F_UNEMP].has ? money(r->f[F_UNEMP].v) : "N/A");
                t.addCell(r->f[F_INTEREST].has ? money(r->f[F_INTEREST].v) : "N/A");
            }
        } else if (c == 9) {
            const char* h[7] = {"Year", "Type", "Component", "Sector", "Price", "Quantity", "Value"};
            t.title = "SECTOR ENTRIES (edit them in GDP Management)";
            t.setHeaders(7, h);
            for (int i = 0; i < ys.size(); i++) {
                YearRecord* r = store.find(ys[i]);
                for (int mode = 0; mode < 2; mode++) {
                    for (int comp = 0; comp < NCOMP; comp++) {
                        for (LinkedList<Entry>::Node* p = store.items(r, mode, comp).first(); p != nullptr; p = p->next) {
                            t.addCell(intText(ys[i]));
                            t.addCell(mode == 0 ? "nominal" : "real");
                            t.addCell(COMP_NAME[comp]);
                            t.addCell(p->data.sector);
                            t.addCell(money(p->data.price));
                            t.addCell(money(p->data.qty));
                            t.addCell(money(p->data.value()));
                        }
                    }
                }
            }
        } else {
            const char* h[5] = {"Item", "Unit", "Q0 (user-defined)", "Base price", "Base year"};
            t.title = "CUSTOM CPI BASKET (edit it in Inflation > CPI module)";
            t.setHeaders(5, h);
            for (LinkedList<BasketItem>::Node* p = store.basket.first(); p != nullptr; p = p->next) {
                t.addCell(p->data.name);
                t.addCell(p->data.unit.empty() ? "-" : p->data.unit);
                t.addCell(p->data.qty > 0 ? money(p->data.qty) : "N/A");
                t.addCell(money(p->data.basePrice));
                t.addCell(intText(store.basketBase));
            }
        }
        t.showAndOffer("Table");
    }
}

// ------------------------------------------------------------------ 2. completeness check
inline void completenessCheck() {
    DynamicArray<int> ys;
    store.years(ys);
    if (ys.size() == 0) {
        cout << "\nNo data entered yet.\n";
        return;
    }
    const char* h[8] = {"Year", "Nominal GDP", "Real GDP", "Population", "CPI", "Unemployment", "Tax+Transfers", "Govt revenue"};
    Table t;
    t.title = "COMPLETENESS CHECK (ok = available, MISSING = to be entered)";
    t.setHeaders(8, h);
    for (int i = 0; i < ys.size(); i++) {
        YearRecord* r = store.find(ys[i]);
        double v = 0;
        string w;
        t.addCell(intText(ys[i]));
        t.addCell(nominalGdp(ys[i], v, w) ? "ok" : "MISSING");
        t.addCell(realGdp(ys[i], v, w) ? "ok" : "MISSING");
        t.addCell(r->f[F_POP].has ? "ok" : "MISSING");
        t.addCell(cpiOf(ys[i], v, w) ? "ok" : "MISSING");
        t.addCell(r->f[F_UNEMP].has ? "ok" : "MISSING");
        t.addCell((r->f[F_TAX].has && r->f[F_TRANS].has) ? "ok" : "MISSING");
        t.addCell(r->f[F_GOVREV].has ? "ok" : "MISSING");
    }
    t.print();
}

// ------------------------------------------------------------------ 3. edit simple inputs
inline void editSimpleInputs() {
    while (true) {
        banner("EDIT SIMPLE INPUTS");
        for (int i = 0; i < NFIELDS; i++) cout << "  " << (i + 1) << ". " << FIELD_NAME[i] << "\n";
        cout << "  0. Back\n";
        int f = readInt("Choose the input: ", 0, NFIELDS) - 1;
        if (f < 0) return;
        int year = askYear("Year");
        if (year == 0) continue;
        YearRecord* r = store.find(year);
        if (r != nullptr && r->f[f].has) cout << "Current value: " << money(r->f[f].v) << "\n";
        else cout << "Current value: not entered\n";
        cout << "1. Add / update   2. Delete this value   0. Cancel\n";
        int a = readInt("Choose: ", 0, 2);
        if (a == 1) {
            if (f == F_CPI && r != nullptr && yearHasItemPrices(r)) {
                cout << "That year already has item prices; a manual CPI is never mixed with a calculated one.\n";
                continue;
            }
            double v = readNumber(string("New value of ") + FIELD_NAME[f] + ": ", FIELD_MIN[f], FIELD_MAX[f], FIELD_MIN_INCLUSIVE[f]);
            store.setField(store.getOrCreate(year), f, v);
            cout << "Saved.\n";
        } else if (a == 2) {
            if (r == nullptr || !r->f[f].has) cout << "Nothing to delete.\n";
            else if (askYes("Delete it?")) {
                store.clearField(r, f);
                cout << "Deleted.\n";
            }
        }
    }
}

// ------------------------------------------------------------------ 6. CSV loading (queue)
struct CsvRow {
    int lineNo;
    string text;
    CsvRow() : lineNo(0) {}
};

inline void loadCsv() {
    banner("LOAD A CSV FILE (year,value)");
    cout << "Which data is in the file?\n";
    for (int i = 0; i < NFIELDS; i++) cout << "  " << (i + 1) << ". " << FIELD_NAME[i] << "\n";
    cout << "  " << (NFIELDS + 1) << ". Nominal GDP (full amount)\n";
    cout << "  " << (NFIELDS + 2) << ". Real GDP (full amount)\n";
    cout << "  0. Cancel\n";
    int d = readInt("Choose: ", 0, NFIELDS + 2);
    if (d == 0) return;
    int realBase = 0;
    if (d == NFIELDS + 2) {
        realBase = askYear("Base year of the real GDP values");
        if (realBase == 0) return;
    }
    cout << "File name (for example inflation.csv): ";
    string name = trim(readLine());
    std::ifstream in(name.c_str());
    if (!in) {
        cout << "  Could not open '" << name << "'. Check the name and that the file is in the program folder.\n";
        return;
    }

    // Step 1: every line goes into the QUEUE.
    Queue<CsvRow> waiting;
    string lineText;
    int lineNo = 0;
    while (std::getline(in, lineText)) {
        lineNo++;
        if (trim(lineText).empty()) continue;
        CsvRow row;
        row.lineNo = lineNo;
        row.text = lineText;
        waiting.enqueue(row);
    }
    cout << "  " << waiting.size() << " line(s) read into the queue.\n";

    // Step 2: take them out one by one (first in, first out), check them, and load them.
    int loaded = 0, rejected = 0;
    CsvRow row;
    while (waiting.dequeue(row)) {
        DynamicArray<string> parts;
        splitCsv(row.text, parts);
        double y = 0, v = 0;
        if (parts.size() < 2 || !parseDouble(parts[0], y) || !parseDouble(parts[1], v)) {
            if (row.lineNo == 1) { cout << "  Line 1 skipped (header).\n"; continue; }
            cout << "  Line " << row.lineNo << " rejected: not in the form year,value.\n";
            rejected++;
            continue;
        }
        if (y != (int)y || y < 1960 || y > 2100) {
            cout << "  Line " << row.lineNo << " rejected: year " << num(y, 0) << " is not from 1960 to 2100.\n";
            rejected++;
            continue;
        }
        int year = (int)y;
        bool valid;
        if (d <= NFIELDS) {
            int f = d - 1;
            bool lowOk = FIELD_MIN_INCLUSIVE[f] ? (v >= FIELD_MIN[f]) : (v > FIELD_MIN[f]);
            valid = lowOk && v <= FIELD_MAX[f];
        } else {
            valid = v > 0;
        }
        if (!valid) {
            cout << "  Line " << row.lineNo << " rejected: value " << money(v) << " is outside the allowed range.\n";
            rejected++;
            continue;
        }
        YearRecord* r = store.getOrCreate(year);
        if (d <= NFIELDS) store.setField(r, d - 1, v);
        else if (d == NFIELDS + 1) store.setMode(r, 0, 1, v, 0);
        else store.setMode(r, 1, 1, v, realBase);
        loaded++;
    }
    cout << "\nLoaded " << loaded << " row(s). Rejected " << rejected << " row(s).\n";
    if (loaded > 0) {
        int heightBefore = store.tree.height();
        store.rebalance();
        cout << "BST rebalanced (median first): height " << heightBefore << " -> " << store.tree.height() << ".\n";
    }
    store.addHistory("CSV loaded from " + name + " | " + intText(loaded) + " loaded, " + intText(rejected) + " rejected");
}

// ------------------------------------------------------------------ 7. search / list years
inline void searchYears() {
    const char* items[] = {"Find one year (hash table)", "List all years in order (BST)"};
    while (true) {
        int c = showMenu("SEARCH OR LIST YEARS", items, 2);
        if (c == 0) return;
        if (c == 1) {
            int year = readInt("Year to find (1960-2100): ", 1960, 2100);
            YearRecord* r = store.find(year);
            if (r == nullptr) cout << "  No data entered for " << year << ".\n";
            else showYearGdp(year);
        } else {
            DynamicArray<int> ys;
            store.years(ys);
            cout << "\n" << ys.size() << " year(s): ";
            for (int i = 0; i < ys.size(); i++) cout << ys[i] << " ";
            cout << "\n";
        }
    }
}

// ------------------------------------------------------------------ 9. settings
inline void settingsMenu() {
    cout << "\nCurrent value label: " << store.scaleLabel << "\n";
    cout << "Type a new label (for example Rs.) or press Enter to keep it: ";
    string s = cleanName(readLine());
    if (!s.empty()) {
        store.scaleLabel = s;
        store.saveSettings();
        cout << "Saved.\n";
    }
}

// ------------------------------------------------------------------ module menu
inline void dataMenu() {
    const char* items[] = {"Browse Tables", "Completeness Check", "Edit Simple Inputs", "Delete a Year", "Undo Last Change",
                           "Load CSV File", "Search or List Years", "Save Data File Now", "Settings (value label)"};
    while (true) {
        int c = showMenu("DATA MANAGEMENT", items, 9);
        if (c == 0) return;
        if (c == 1) browseTables();
        else if (c == 2) completenessCheck();
        else if (c == 3) editSimpleInputs();
        else if (c == 4) {
            int year = askYear("Year to delete");
            if (year == 0) continue;
            if (store.find(year) == nullptr) cout << "  No data for " << year << ".\n";
            else if (askYes("  Delete EVERYTHING stored for " + intText(year) + "?")) {
                store.deleteYear(year);
                cout << "  Deleted (you can still use Undo).\n";
            }
        } else if (c == 5) {
            string message;
            store.undoLast(message);
            cout << "  " << message << "\n";
        } else if (c == 6) loadCsv();
        else if (c == 7) searchYears();
        else if (c == 8) {
            if (store.save()) cout << "  Data saved to " << DATA_FILE << ".\n";
            else cout << "  Could not write " << DATA_FILE << ". Nothing was saved.\n";
        } else if (c == 9) settingsMenu();
    }
}
