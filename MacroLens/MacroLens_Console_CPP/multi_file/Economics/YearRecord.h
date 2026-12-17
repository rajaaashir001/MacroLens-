#pragma once
// YearRecord.h
// One record per year: everything the user has entered for that year.
// Missing values are stored explicitly (Opt.has = false), never as zero.


// ---------------------------------------------------------------- GDP components
enum { COMP_C = 0, COMP_I = 1, COMP_G = 2, COMP_X = 3, COMP_M = 4 };
const int NCOMP = 5;

static const char* const COMP_NAME[NCOMP] = {
    "Consumption (C)", "Investment (I)", "Government Spending (G)", "Exports (X)", "Imports (M)"
};

// Sector menus (one entry per sector per year; a sector covers all items inside it).
static const char* const SECTORS_C[] = {"Food", "Transport", "Housing", "Health", "Education", "Clothing", "Utilities"};
static const char* const SECTORS_I[] = {"Machinery", "Construction", "Infrastructure", "Housing", "Inventories"};
static const char* const SECTORS_G[] = {"Defence", "Education", "Health", "Infrastructure", "Administration", "Social Services"};
static const char* const SECTORS_X[] = {"Textiles", "Rice", "Leather", "Sports goods", "IT services"};
static const char* const SECTORS_M[] = {"Petroleum", "Machinery", "Edible oil", "Chemicals", "Electronics"};

inline const char* const* sectorList(int comp) {
    if (comp == COMP_C) return SECTORS_C;
    if (comp == COMP_I) return SECTORS_I;
    if (comp == COMP_G) return SECTORS_G;
    if (comp == COMP_X) return SECTORS_X;
    return SECTORS_M;
}

inline int sectorCount(int comp) {
    if (comp == COMP_C) return 7;
    if (comp == COMP_I) return 5;
    if (comp == COMP_G) return 6;
    return 5;
}

// One sector entry: value = price x quantity.
// (In the real GDP list, price means the BASE-YEAR price.)
struct Entry {
    string sector;
    double price;
    double qty;
    Entry() : price(0), qty(0) {}
    double value() const { return price * qty; }
};

// A current-year price of one basket item (for the CPI).
struct PriceEntry {
    string name;
    double price;
    PriceEntry() : price(0) {}
};

// A stored price of one PBS item (cov is always 0 now; idx = position in PBS_ITEMS).
struct PbsPrice {
    int cov;
    int idx;
    double price;
    PbsPrice() : cov(0), idx(0), price(0) {}
};

// ---------------------------------------------------------------- simple input fields
enum {
    F_POP = 0, F_UNEMP, F_CPI, F_DEFL, F_TAX, F_TRANS, F_GOVREV, F_GOVEXP, F_INTEREST
};
const int NFIELDS = 9;

static const char* const FIELD_NAME[NFIELDS] = {
    "Population (millions)", "Unemployment rate (%)", "CPI index (manually entered)", "GDP deflator (typed)",
    "Tax revenue", "Transfers", "Government revenue (total)", "Government expenditure (override)",
    "Nominal interest rate (%)"
};
static const double FIELD_MIN[NFIELDS] = {0, 0, 0, 0, 0, 0, 0, 0, -100};
static const double FIELD_MAX[NFIELDS] = {1e9, 100, 1e9, 1e9, 1e15, 1e15, 1e15, 1e15, 10000};
static const bool FIELD_MIN_INCLUSIVE[NFIELDS] = {false, true, false, false, true, true, true, true, false};

// ---------------------------------------------------------------- the record
class YearRecord {
public:
    int year;

    // Nominal GDP. mode: 0 = nothing entered, 1 = full amount, 2 = by sector entries
    int nomMode;
    double nomFull;
    LinkedList<Entry> nomItems[NCOMP];
    bool nomZero[NCOMP];      // the user explicitly said "this component is zero"

    // Real GDP (same idea, with a base year)
    int realMode;
    double realFull;
    int realBase;
    LinkedList<Entry> realItems[NCOMP];
    bool realZero[NCOMP];

    Opt f[NFIELDS];                       // simple inputs
    LinkedList<PriceEntry> basketPrices;  // current-year prices for the custom CPI basket
    LinkedList<PbsPrice> pbsPrices;       // current-year prices of the PBS commodities

    YearRecord(int y) {
        year = y;
        nomMode = 0;
        nomFull = 0;
        realMode = 0;
        realFull = 0;
        realBase = 0;
        for (int i = 0; i < NCOMP; i++) {
            nomZero[i] = false;
            realZero[i] = false;
        }
    }

    YearRecord(const YearRecord&) = delete;
    YearRecord& operator=(const YearRecord&) = delete;
};

// Find a sector entry by name. Returns its position or -1.
inline int findEntry(LinkedList<Entry>& list, const string& sector) {
    int i = 0;
    for (LinkedList<Entry>::Node* p = list.first(); p != nullptr; p = p->next) {
        if (p->data.sector == sector) return i;
        i++;
    }
    return -1;
}

// ---------------------------------------------------------------- PBS CPI groups and weights
// The 12 official expenditure groups of the PBS CPI (base 2015-16, Laspeyres).
const int NGROUPS = 12;

static const char* const GROUP_NAME[NGROUPS] = {
    "Food and Non-Alcoholic Beverages", "Alcoholic Beverages and Tobacco", "Clothing and Footwear",
    "Housing, Water, Electricity, Gas and Other Fuels", "Furnishing and Household Equipment Maintenance",
    "Health", "Transport", "Communication", "Recreation and Culture", "Education",
    "Restaurants and Hotels", "Miscellaneous Goods and Services"
};

// Official PBS national weights of the 12 expenditure groups (CPI base 2015-16, PBS Monthly Review,
// Table 1). They are FIXED: the user never types a weight. They add up to 100 (rounding: 100.01).
static const double NATIONAL_GROUP_WEIGHT[NGROUPS] = {
    34.58, 1.02, 8.60, 23.63, 4.10, 2.79, 5.91, 2.21, 1.59, 3.79, 6.92, 4.87
};

// Items offered inside each group (commodity names of the PBS CPI basket). PBS publishes the
// weights per GROUP for the national index, so inside a group every item counts equally.
struct PbsItem {
    int group;           // 0 .. 11, position in GROUP_NAME
    const char* name;
};

static const PbsItem PBS_ITEMS[94] = {
    {0, "Wheat"},
    {0, "Wheat flour"},
    {0, "Wheat products"},
    {0, "Besan"},
    {0, "Rice"},
    {0, "Bakery and confectionary"},
    {0, "Nimco"},
    {0, "Meat"},
    {0, "Chicken"},
    {0, "Fish"},
    {0, "Milk fresh"},
    {0, "Milk products"},
    {0, "Milk powder"},
    {0, "Eggs"},
    {0, "Butter"},
    {0, "Mustard oil"},
    {0, "Cooking oil"},
    {0, "Vegetable ghee"},
    {0, "Dry fruits"},
    {0, "Fresh fruits"},
    {0, "Pulse masoor"},
    {0, "Pulse moong"},
    {0, "Pulse mash"},
    {0, "Pulse gram"},
    {0, "Gram whole"},
    {0, "Beans"},
    {0, "Potatoes"},
    {0, "Onions"},
    {0, "Tomatoes"},
    {0, "Fresh vegetables"},
    {0, "Sugar"},
    {0, "Gur"},
    {0, "Honey"},
    {0, "Sweetmeat"},
    {0, "Ice cream"},
    {0, "Condiments and Spices"},
    {0, "Dessert preparation"},
    {0, "Tea"},
    {0, "Beverages"},
    {1, "Cigarettes"},
    {1, "Pan prepared"},
    {2, "Cotton cloth"},
    {2, "Woolen cloth"},
    {2, "Readymade garments"},
    {2, "Woolen readymade garments"},
    {2, "Tailoring"},
    {2, "Hosiry"},
    {2, "Dopatta"},
    {2, "Cleaning and laundring"},
    {2, "Footware"},
    {3, "House rent"},
    {3, "Construcion input items"},
    {3, "Construction wage rates"},
    {3, "Water supply"},
    {3, "Garbage collection"},
    {3, "Electricity charges"},
    {3, "Gas charges"},
    {3, "Liquified Hydrocarbons"},
    {3, "Solid Fuel"},
    {4, "Furniture and furnishing"},
    {4, "Carpets"},
    {4, "Household textiles"},
    {4, "Household equipments"},
    {4, "Plastic products"},
    {4, "Major tools & equipments"},
    {4, "Washing soap/detergents/match box"},
    {4, "Household servant"},
    {5, "Drugs and medicines"},
    {5, "Therapeutic Appliances and Equipments"},
    {5, "Doctor (MBBS) clinic fee"},
    {5, "Dental services"},
    {5, "Medical tests"},
    {5, "Hospitals services"},
    {6, "Motor vehicles"},
    {6, "Motor vehicle accessories"},
    {6, "Motor fuel"},
    {6, "Mechanical services"},
    {6, "Motor vehicle tax"},
    {6, "Transport services"},
    {7, "Postal services"},
    {7, "Communication apparatus"},
    {7, "Communication Services"},
    {8, "Recreation and culture"},
    {8, "Text books"},
    {8, "Newspapers"},
    {8, "stationery"},
    {9, "Education"},
    {10, "Readymade food"},
    {10, "Marriage Hall Charges"},
    {10, "Accommodation Services"},
    {11, "Personal Grooming Services"},
    {11, "Electrical Appliances for Personal Care"},
    {11, "Appliances/Articles/Products for Personal Care"},
    {11, "Personal Effects n.e.c."},
};

const int N_ITEMS = 94;

inline double groupWeightTotal() {
    double sum = 0;
    for (int g = 0; g < NGROUPS; g++) sum += NATIONAL_GROUP_WEIGHT[g];
    return sum;
}
