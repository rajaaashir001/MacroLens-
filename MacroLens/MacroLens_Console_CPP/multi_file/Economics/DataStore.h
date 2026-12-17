#pragma once
// DataStore.h
// Owns ALL data of the program. The menus only talk to this class.
//   - BST (key = year)       : ordered years, year ranges, in-order tables
//   - Hash table (key = year): instant lookup of one year
//   - Stack                  : undo of the last changes
//   - Linked lists           : basket items, base-year prices, history
// It also saves and loads the data file and the settings file.


const char* const DATA_FILE = "economic_ledger.dat";
const char* const SETTINGS_FILE = "settings.txt";
const char* const HISTORY_FILE = "history.txt";

// One item of the CUSTOM Laspeyres basket: name, unit, fixed base quantity Q0 (chosen by the user,
// NOT an official PBS quantity) and base-year price P0. Current prices are stored per year.
struct BasketItem {
    int group;        // kept only so old data files stay readable
    string name;
    string unit;
    double qty;       // Q0, 0 = not entered (old data files)
    double basePrice;
    BasketItem() : group(0), qty(0), basePrice(0) {}
};

// A base-year price used to calculate real GDP.
struct BasePrice {
    int baseYear;
    int comp;
    string sector;
    double price;
    BasePrice() : baseYear(0), comp(0), price(0) {}
};

// ---------------------------------------------------------------- undo records
enum { UA_FIELD, UA_ENTRY_ADD, UA_ENTRY_UPD, UA_ENTRY_DEL, UA_MODE, UA_DELYEAR };

struct UndoAction {
    int type;
    int year;
    int mode;        // 0 = nominal GDP, 1 = real GDP
    int comp;
    string sector;
    double a;        // old price / old value
    double b;        // old quantity
    int field;
    bool flag;       // field: did it have a value before?
    int oldMode;
    int oldBase;
    YearRecord* rec; // used when a whole year was deleted
    UndoAction() : type(0), year(0), mode(0), comp(0), a(0), b(0), field(0), flag(false),
                   oldMode(0), oldBase(0), rec(nullptr) {}
};

inline bool recordBefore(YearRecord* const& a, YearRecord* const& b) {
    return a->year < b->year;
}

class DataStore {
public:
    Bst<YearRecord*> tree;
    HashTable<YearRecord*> index;
    Stack<UndoAction> undo;
    LinkedList<BasketItem> basket;
    int basketBase;                       // base year of the custom basket (0 = not chosen yet)
    LinkedList<PbsPrice> pbsBase;         // base-year prices of the PBS commodities
    int pbsBaseYear;                      // base year of the PBS prices (0 = not chosen)
    LinkedList<BasePrice> basePrices;
    string scaleLabel;
    bool dirty;                           // unsaved changes?
    LinkedList<string> history;           // calculation history lines

    DataStore() {
        basketBase = 0;
        pbsBaseYear = 0;
        scaleLabel = "Rs.";
        dirty = false;
    }

    ~DataStore() {
        clearAll();
    }

    // ------------------------------------------------------------ years
    YearRecord* find(int year) {
        YearRecord** p = index.find(year);
        if (p == nullptr) return nullptr;
        return *p;
    }

    YearRecord* getOrCreate(int year) {
        YearRecord* r = find(year);
        if (r != nullptr) return r;
        r = new YearRecord(year);
        tree.insert(year, r);
        index.insert(year, r);
        dirty = true;
        return r;
    }

    void years(DynamicArray<int>& out) { tree.inorder(out); }
    void yearsInRange(int lo, int hi, DynamicArray<int>& out) { tree.rangeQuery(lo, hi, out); }
    int yearCount() { return tree.size(); }

    // Delete a whole year. The record is kept on the undo stack so Undo can bring it back.
    bool deleteYear(int year) {
        YearRecord* r = find(year);
        if (r == nullptr) return false;
        YearRecord* removed = nullptr;
        tree.remove(year, removed);
        index.remove(year);
        UndoAction u;
        u.type = UA_DELYEAR;
        u.year = year;
        u.rec = r;
        undo.push(u);
        dirty = true;
        return true;
    }

    // ------------------------------------------------------------ lists of entries
    LinkedList<Entry>& items(YearRecord* r, int mode, int comp) {
        if (mode == 0) return r->nomItems[comp];
        return r->realItems[comp];
    }

    int modeOf(YearRecord* r, int mode) { return (mode == 0) ? r->nomMode : r->realMode; }

    // Change the entry mode (0 none, 1 full, 2 items) with undo.
    void setMode(YearRecord* r, int mode, int newMode, double newFull, int newBase) {
        UndoAction u;
        u.type = UA_MODE;
        u.year = r->year;
        u.mode = mode;
        if (mode == 0) {
            u.oldMode = r->nomMode;
            u.a = r->nomFull;
        } else {
            u.oldMode = r->realMode;
            u.a = r->realFull;
            u.oldBase = r->realBase;
        }
        undo.push(u);
        if (mode == 0) {
            r->nomMode = newMode;
            r->nomFull = newFull;
        } else {
            r->realMode = newMode;
            r->realFull = newFull;
            r->realBase = newBase;
        }
        dirty = true;
    }

    void addEntry(YearRecord* r, int mode, int comp, const string& sector, double price, double qty) {
        Entry e;
        e.sector = sector;
        e.price = price;
        e.qty = qty;
        items(r, mode, comp).insertBack(e);
        UndoAction u;
        u.type = UA_ENTRY_ADD;
        u.year = r->year;
        u.mode = mode;
        u.comp = comp;
        u.sector = sector;
        undo.push(u);
        if (mode == 0) r->nomZero[comp] = false; else r->realZero[comp] = false;
        dirty = true;
    }

    void updateEntry(YearRecord* r, int mode, int comp, int position, double price, double qty) {
        Entry& e = items(r, mode, comp).get(position);
        UndoAction u;
        u.type = UA_ENTRY_UPD;
        u.year = r->year;
        u.mode = mode;
        u.comp = comp;
        u.sector = e.sector;
        u.a = e.price;
        u.b = e.qty;
        undo.push(u);
        e.price = price;
        e.qty = qty;
        dirty = true;
    }

    void deleteEntry(YearRecord* r, int mode, int comp, int position) {
        Entry& e = items(r, mode, comp).get(position);
        UndoAction u;
        u.type = UA_ENTRY_DEL;
        u.year = r->year;
        u.mode = mode;
        u.comp = comp;
        u.sector = e.sector;
        u.a = e.price;
        u.b = e.qty;
        undo.push(u);
        items(r, mode, comp).removeAt(position);
        dirty = true;
    }

    // ------------------------------------------------------------ simple fields
    void setField(YearRecord* r, int field, double value) {
        UndoAction u;
        u.type = UA_FIELD;
        u.year = r->year;
        u.field = field;
        u.flag = r->f[field].has;
        u.a = r->f[field].v;
        undo.push(u);
        r->f[field].set(value);
        dirty = true;
    }

    void clearField(YearRecord* r, int field) {
        UndoAction u;
        u.type = UA_FIELD;
        u.year = r->year;
        u.field = field;
        u.flag = r->f[field].has;
        u.a = r->f[field].v;
        undo.push(u);
        r->f[field].clear();
        dirty = true;
    }

    // ------------------------------------------------------------ undo
    bool undoLast(string& message) {
        UndoAction u;
        if (!undo.pop(u)) {
            message = "Nothing to undo.";
            return false;
        }
        if (u.type == UA_DELYEAR) {
            tree.insert(u.year, u.rec);
            index.insert(u.year, u.rec);
            message = "Undone: year " + intText(u.year) + " was brought back.";
            dirty = true;
            return true;
        }
        YearRecord* r = find(u.year);
        if (r == nullptr) {
            message = "That change belonged to a year that no longer exists.";
            return false;
        }
        if (u.type == UA_FIELD) {
            if (u.flag) r->f[u.field].set(u.a); else r->f[u.field].clear();
            message = "Undone: " + string(FIELD_NAME[u.field]) + " for " + intText(u.year) + " restored.";
        } else if (u.type == UA_MODE) {
            if (u.mode == 0) {
                r->nomMode = u.oldMode;
                r->nomFull = u.a;
            } else {
                r->realMode = u.oldMode;
                r->realFull = u.a;
                r->realBase = u.oldBase;
            }
            message = "Undone: GDP entry mode for " + intText(u.year) + " restored.";
        } else {
            LinkedList<Entry>& list = items(r, u.mode, u.comp);
            int pos = findEntry(list, u.sector);
            if (u.type == UA_ENTRY_ADD) {
                if (pos >= 0) list.removeAt(pos);
                message = "Undone: entry '" + u.sector + "' was removed.";
            } else if (u.type == UA_ENTRY_UPD) {
                if (pos >= 0) {
                    list.get(pos).price = u.a;
                    list.get(pos).qty = u.b;
                }
                message = "Undone: entry '" + u.sector + "' restored to its old values.";
            } else if (u.type == UA_ENTRY_DEL) {
                Entry e;
                e.sector = u.sector;
                e.price = u.a;
                e.qty = u.b;
                list.insertBack(e);
                message = "Undone: entry '" + u.sector + "' was brought back.";
            }
        }
        dirty = true;
        return true;
    }

    // ------------------------------------------------------------ base prices and basket
    bool findStoredBasePrice(int baseYear, int comp, const string& sector, double& price) {
        for (LinkedList<BasePrice>::Node* p = basePrices.first(); p != nullptr; p = p->next) {
            if (p->data.baseYear == baseYear && p->data.comp == comp && p->data.sector == sector) {
                price = p->data.price;
                return true;
            }
        }
        return false;
    }

    void saveBasePrice(int baseYear, int comp, const string& sector, double price) {
        for (LinkedList<BasePrice>::Node* p = basePrices.first(); p != nullptr; p = p->next) {
            if (p->data.baseYear == baseYear && p->data.comp == comp && p->data.sector == sector) {
                p->data.price = price;
                dirty = true;
                return;
            }
        }
        BasePrice b;
        b.baseYear = baseYear;
        b.comp = comp;
        b.sector = sector;
        b.price = price;
        basePrices.insertBack(b);
        dirty = true;
    }

    int findBasketItem(const string& name) {
        int i = 0;
        for (LinkedList<BasketItem>::Node* p = basket.first(); p != nullptr; p = p->next) {
            if (p->data.name == name) return i;
            i++;
        }
        return -1;
    }

    // ------------------------------------------------------------ history
    void addHistory(const string& text) {
        string lineText = nowText() + " | " + text;
        history.insertBack(lineText);
        std::ofstream out(HISTORY_FILE, std::ios::app);
        if (out) out << lineText << "\n";
    }

    void loadHistory() {
        std::ifstream in(HISTORY_FILE);
        if (!in) return;
        string lineText;
        while (std::getline(in, lineText)) {
            lineText = trim(lineText);
            if (!lineText.empty()) history.insertBack(lineText);
        }
    }

    // ------------------------------------------------------------ settings file
    void saveSettings() {
        std::ofstream out(SETTINGS_FILE);
        if (!out) {
            cout << "  Could not write " << SETTINGS_FILE << ".\n";
            return;
        }
        out << "SCALE," << scaleLabel << "\n";
    }

    void loadSettings() {
        std::ifstream in(SETTINGS_FILE);
        if (!in) return;
        string lineText;
        while (std::getline(in, lineText)) {
            DynamicArray<string> p;
            splitCsv(trim(lineText), p);
            if (p[0] == "SCALE" && p.size() >= 2 && !p[1].empty()) {
                scaleLabel = p[1];
            }   // old WEIGHT lines are ignored: the weights are now the official PBS weights
        }
    }

    // ------------------------------------------------------------ data file: save
    bool save() {
        std::ofstream out(DATA_FILE);
        if (!out) return false;
        out << "LEDGER_DATA,1\n";
        out << "BASKET_BASE," << basketBase << "\n";
        for (LinkedList<BasketItem>::Node* p = basket.first(); p != nullptr; p = p->next) {
            out << "BASKETITEM," << p->data.group << "," << p->data.name << "," << numRaw(p->data.basePrice)
                << "," << numRaw(p->data.qty) << "," << p->data.unit << "\n";
        }
        out << "PBS_BASE_YEAR," << pbsBaseYear << "\n";
        for (LinkedList<PbsPrice>::Node* p = pbsBase.first(); p != nullptr; p = p->next) {
            out << "PBSBASE," << p->data.cov << "," << p->data.idx << "," << numRaw(p->data.price) << "\n";
        }
        for (LinkedList<BasePrice>::Node* p = basePrices.first(); p != nullptr; p = p->next) {
            out << "BASEPRICE," << p->data.baseYear << "," << p->data.comp << "," << p->data.sector
                << "," << numRaw(p->data.price) << "\n";
        }
        DynamicArray<int> ys;
        years(ys);
        for (int i = 0; i < ys.size(); i++) {
            YearRecord* r = find(ys[i]);
            out << "YEAR," << r->year << "\n";
            out << "NOM," << r->nomMode << "," << numRaw(r->nomFull) << "\n";
            out << "REAL," << r->realMode << "," << numRaw(r->realFull) << "," << r->realBase << "\n";
            for (int c = 0; c < NCOMP; c++) {
                if (r->nomZero[c]) out << "NOMZERO," << c << "\n";
                if (r->realZero[c]) out << "REALZERO," << c << "\n";
                for (LinkedList<Entry>::Node* p = r->nomItems[c].first(); p != nullptr; p = p->next) {
                    out << "NOMENTRY," << c << "," << p->data.sector << "," << numRaw(p->data.price)
                        << "," << numRaw(p->data.qty) << "\n";
                }
                for (LinkedList<Entry>::Node* p = r->realItems[c].first(); p != nullptr; p = p->next) {
                    out << "REALENTRY," << c << "," << p->data.sector << "," << numRaw(p->data.price)
                        << "," << numRaw(p->data.qty) << "\n";
                }
            }
            for (int k = 0; k < NFIELDS; k++) {
                if (r->f[k].has) out << "FIELD," << k << "," << numRaw(r->f[k].v) << "\n";
            }
            for (LinkedList<PriceEntry>::Node* p = r->basketPrices.first(); p != nullptr; p = p->next) {
                out << "BPRICE," << p->data.name << "," << numRaw(p->data.price) << "\n";
            }
            for (LinkedList<PbsPrice>::Node* p = r->pbsPrices.first(); p != nullptr; p = p->next) {
                out << "PBSPRICE," << p->data.cov << "," << p->data.idx << "," << numRaw(p->data.price) << "\n";
            }
            out << "END_YEAR\n";
        }
        out.flush();
        if (!out) return false;
        dirty = false;
        return true;
    }

    // ------------------------------------------------------------ data file: load
    // Years are inserted "median first" so the BST stays balanced even though the file is sorted.
    void insertMedianFirst(DynamicArray<YearRecord*>& recs, int lo, int hi) {
        if (lo > hi) return;
        int mid = (lo + hi) / 2;
        YearRecord* r = recs[mid];
        if (tree.insert(r->year, r)) {
            index.insert(r->year, r);
        } else {
            delete r;   // duplicate year in the file
        }
        insertMedianFirst(recs, lo, mid - 1);
        insertMedianFirst(recs, mid + 1, hi);
    }

    // Rebuild the tree so its height is small again. Sorted input (for example a CSV file with
    // years in order) turns a BST into a chain, which makes searching O(n). Inserting the median
    // first, then the medians of each half, gives a balanced tree. The records are not copied.
    void rebalance() {
        DynamicArray<int> ys;
        years(ys);
        DynamicArray<YearRecord*> recs;
        for (int i = 0; i < ys.size(); i++) recs.push_back(find(ys[i]));
        for (int i = 0; i < ys.size(); i++) {
            YearRecord* removed = nullptr;
            tree.remove(ys[i], removed);   // only the tree node is removed, the record stays alive
        }
        insertMedianFirst(recs, 0, recs.size() - 1);
    }

    // Returns false if the file does not exist.
    bool load() {
        std::ifstream in(DATA_FILE);
        if (!in) return false;

        DynamicArray<YearRecord*> recs;
        YearRecord* cur = nullptr;
        int lineNo = 0;
        string lineText;
        while (std::getline(in, lineText)) {
            lineNo++;
            lineText = trim(lineText);
            if (lineText.empty()) continue;
            DynamicArray<string> p;
            splitCsv(lineText, p);
            const string tag = p[0];
            bool ok = true;
            double d1 = 0, d2 = 0, d3 = 0;

            if (tag == "LEDGER_DATA") {
                // header line
            } else if (tag == "BASKET_BASE" && p.size() >= 2) {
                ok = parseDouble(p[1], d1);
                if (ok) basketBase = (int)d1;
            } else if (tag == "BASKETITEM" && p.size() >= 4) {
                ok = parseDouble(p[1], d1) && parseDouble(p[3], d2);
                if (ok) {
                    BasketItem b;
                    b.group = (int)d1;
                    b.name = p[2];
                    b.basePrice = d2;
                    double q = 0;
                    if (p.size() >= 5 && parseDouble(p[4], q) && q > 0) b.qty = q;   // old files have no quantity
                    if (p.size() >= 6) b.unit = p[5];
                    basket.insertBack(b);
                }
            } else if (tag == "PBS_BASE_YEAR" && p.size() >= 2) {
                ok = parseDouble(p[1], d1);
                if (ok) pbsBaseYear = (int)d1;
            } else if (tag == "PBSBASE" && p.size() >= 4) {
                ok = parseDouble(p[1], d1) && parseDouble(p[2], d2) && parseDouble(p[3], d3)
                     && d1 == 0 && d2 >= 0 && d2 < N_ITEMS;
                if (ok) {
                    PbsPrice e;
                    e.cov = (int)d1;
                    e.idx = (int)d2;
                    e.price = d3;
                    pbsBase.insertBack(e);
                }
            } else if (tag == "BASEPRICE" && p.size() >= 5) {
                ok = parseDouble(p[1], d1) && parseDouble(p[2], d2) && parseDouble(p[4], d3);
                if (ok) {
                    BasePrice b;
                    b.baseYear = (int)d1;
                    b.comp = (int)d2;
                    b.sector = p[3];
                    b.price = d3;
                    basePrices.insertBack(b);
                }
            } else if (tag == "YEAR" && p.size() >= 2) {
                ok = parseDouble(p[1], d1);
                if (ok) {
                    cur = new YearRecord((int)d1);
                    recs.push_back(cur);
                }
            } else if (cur == nullptr) {
                ok = false;
            } else if (tag == "END_YEAR") {
                cur = nullptr;
            } else if (tag == "NOM" && p.size() >= 3) {
                ok = parseDouble(p[1], d1) && parseDouble(p[2], d2);
                if (ok) { cur->nomMode = (int)d1; cur->nomFull = d2; }
            } else if (tag == "REAL" && p.size() >= 4) {
                ok = parseDouble(p[1], d1) && parseDouble(p[2], d2) && parseDouble(p[3], d3);
                if (ok) { cur->realMode = (int)d1; cur->realFull = d2; cur->realBase = (int)d3; }
            } else if ((tag == "NOMZERO" || tag == "REALZERO") && p.size() >= 2) {
                ok = parseDouble(p[1], d1) && d1 >= 0 && d1 < NCOMP;
                if (ok) {
                    if (tag == "NOMZERO") cur->nomZero[(int)d1] = true;
                    else cur->realZero[(int)d1] = true;
                }
            } else if ((tag == "NOMENTRY" || tag == "REALENTRY") && p.size() >= 5) {
                ok = parseDouble(p[1], d1) && parseDouble(p[3], d2) && parseDouble(p[4], d3) && d1 >= 0 && d1 < NCOMP;
                if (ok) {
                    Entry e;
                    e.sector = p[2];
                    e.price = d2;
                    e.qty = d3;
                    if (tag == "NOMENTRY") cur->nomItems[(int)d1].insertBack(e);
                    else cur->realItems[(int)d1].insertBack(e);
                }
            } else if (tag == "FIELD" && p.size() >= 3) {
                ok = parseDouble(p[1], d1) && parseDouble(p[2], d2) && d1 >= 0 && d1 < NFIELDS;
                if (ok) cur->f[(int)d1].set(d2);
            } else if (tag == "PBSPRICE" && p.size() >= 4) {
                ok = parseDouble(p[1], d1) && parseDouble(p[2], d2) && parseDouble(p[3], d3)
                     && d1 == 0 && d2 >= 0 && d2 < N_ITEMS;
                if (ok) {
                    PbsPrice e;
                    e.cov = (int)d1;
                    e.idx = (int)d2;
                    e.price = d3;
                    cur->pbsPrices.insertBack(e);
                }
            } else if (tag == "BPRICE" && p.size() >= 3) {
                ok = parseDouble(p[2], d1);
                if (ok) {
                    PriceEntry e;
                    e.name = p[1];
                    e.price = d1;
                    cur->basketPrices.insertBack(e);
                }
            } else {
                ok = false;
            }
            if (!ok) cout << "  Skipped damaged line " << lineNo << " of " << DATA_FILE << ".\n";
        }

        SortStats stats;
        mergeSort(recs, recordBefore, stats);
        insertMedianFirst(recs, 0, recs.size() - 1);
        dirty = false;
        return true;
    }

    // Remove everything (used before reloading and when the program closes).
    void clearAll() {
        DynamicArray<int> ys;
        tree.inorder(ys);
        for (int i = 0; i < ys.size(); i++) {
            YearRecord* r = find(ys[i]);
            YearRecord* removed = nullptr;
            tree.remove(ys[i], removed);
            index.remove(ys[i]);
            delete r;
        }
        UndoAction u;
        while (undo.pop(u)) {
            if (u.type == UA_DELYEAR) delete u.rec;
        }
        basket.clear();
        basePrices.clear();
        pbsBase.clear();
        pbsBaseYear = 0;
        basketBase = 0;
    }
};

// The one and only data store used by the whole program.
static DataStore store;
