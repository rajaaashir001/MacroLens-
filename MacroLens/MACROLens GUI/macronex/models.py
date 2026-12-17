"""
models.py - constants and record types: GDP components, simple inputs, PBS CPI groups and items,
indicators, and the YearRecord that holds everything entered for one year.
Missing values are stored explicitly (Opt.has = False), never as zero.
"""
from .structures import LinkedList

# ------------------------------------------------------------------------------------ GDP components
COMP_C, COMP_I, COMP_G, COMP_X, COMP_M = 0, 1, 2, 3, 4
NCOMP = 5
COMP_NAME = ["Consumption (C)", "Investment (I)", "Government Spending (G)", "Exports (X)", "Imports (M)"]

SECTORS = [
    ["Food", "Clothing", "Housing", "Utilities", "Furnishing and household goods", "Health", "Transport", "Communication",
     "Recreation and culture", "Education", "Restaurants and hotels", "Alcohol and tobacco", "Personal care and other"],   # C (13)
    ["Machinery", "Construction", "Infrastructure", "Housing", "Inventories", "Transport equipment", "Agriculture",
     "Manufacturing", "Energy and power", "Information technology", "Services"],                                          # I (11)
    ["Defence", "Education", "Health", "Infrastructure", "Administration", "Social Services", "Law and order",
     "Economic affairs", "Environment and water", "Housing and community", "Culture and religion"],                       # G (11)
    ["Textiles", "Rice", "Leather", "Sports goods", "IT services", "Surgical instruments", "Cement", "Carpets",
     "Fruits and vegetables", "Pharmaceuticals", "Fish and seafood"],                                                     # X (11)
    ["Petroleum", "Machinery", "Edible oil", "Chemicals", "Electronics", "Iron and steel", "Plastics", "Fertilizer",
     "Vehicles", "Fabrics and yarn", "Medicines"],                                                                        # M (11)
]


def sector_list(comp):
    return SECTORS[comp]


# ------------------------------------------------------------------------------------ records
class Opt:
    """An optional number: has = False means the value is MISSING (never treated as zero)."""
    __slots__ = ("has", "v")

    def __init__(self):
        self.has = False
        self.v = 0.0

    def set(self, x):
        self.has = True
        self.v = float(x)

    def clear(self):
        self.has = False
        self.v = 0.0


class Entry:
    """One sector entry: value = price x quantity (in the real GDP list, price = BASE-YEAR price)."""
    __slots__ = ("sector", "price", "qty")

    def __init__(self, sector="", price=0.0, qty=0.0):
        self.sector = sector
        self.price = price
        self.qty = qty

    def value(self):
        return self.price * self.qty


class PriceEntry:
    """The current-year price of one custom-basket item."""
    __slots__ = ("name", "price")

    def __init__(self, name="", price=0.0):
        self.name = name
        self.price = price


class PbsPrice:
    """The stored price of one PBS item (idx = position in PBS_ITEMS; cov is always 0)."""
    __slots__ = ("cov", "idx", "price")

    def __init__(self, cov=0, idx=0, price=0.0):
        self.cov = cov
        self.idx = idx
        self.price = price


# simple input fields
F_POP, F_UNEMP, F_CPI, F_DEFL, F_TAX, F_TRANS, F_GOVREV, F_GOVEXP, F_INTEREST = range(9)
NFIELDS = 9
FIELD_NAME = ["Population (millions)", "Unemployment rate (%)", "CPI index (manually entered)", "GDP deflator (typed)",
              "Tax revenue", "Transfers", "Government revenue (total)", "Government expenditure (override)",
              "Nominal interest rate (%)"]
FIELD_MIN = [0, 0, 0, 0, 0, 0, 0, 0, -100]
FIELD_MAX = [1e9, 100, 1e9, 1e9, 1e15, 1e15, 1e15, 1e15, 10000]
FIELD_MIN_INCLUSIVE = [False, True, False, False, True, True, True, True, False]


def field_ok(f, v):
    """Is v inside the allowed range of input field f?"""
    low_ok = v >= FIELD_MIN[f] if FIELD_MIN_INCLUSIVE[f] else v > FIELD_MIN[f]
    return low_ok and v <= FIELD_MAX[f]


def field_range_text(f):
    if FIELD_MIN_INCLUSIVE[f]:
        return "from %g to %g" % (FIELD_MIN[f], FIELD_MAX[f])
    return "greater than %g (and at most %g)" % (FIELD_MIN[f], FIELD_MAX[f])


class YearRecord:
    """Everything the user entered for one year."""

    def __init__(self, year):
        self.year = year
        # Nominal GDP.  mode: 0 = nothing entered, 1 = full amount, 2 = by sector entries
        self.nom_mode = 0
        self.nom_full = 0.0
        self.nom_items = [LinkedList() for _ in range(NCOMP)]
        self.nom_zero = [False] * NCOMP          # the user said explicitly "this component is zero"
        # Real GDP (same idea, with a base year)
        self.real_mode = 0
        self.real_full = 0.0
        self.real_base = 0
        self.real_items = [LinkedList() for _ in range(NCOMP)]
        self.real_zero = [False] * NCOMP
        self.f = [Opt() for _ in range(NFIELDS)]   # simple inputs
        self.basket_prices = LinkedList()          # current-year prices of the custom CPI basket
        self.pbs_prices = LinkedList()             # current-year prices of the PBS commodities


def find_entry(lst, sector):
    """Position of a sector entry in a LinkedList, or -1."""
    i = 0
    for e in lst:
        if e.sector == sector:
            return i
        i += 1
    return -1


# ------------------------------------------------------------------------------------ PBS CPI
NGROUPS = 12
GROUP_NAME = [
    "Food and Non-Alcoholic Beverages", "Alcoholic Beverages and Tobacco", "Clothing and Footwear",
    "Housing, Water, Electricity, Gas and Other Fuels", "Furnishing and Household Equipment Maintenance",
    "Health", "Transport", "Communication", "Recreation and Culture", "Education",
    "Restaurants and Hotels", "Miscellaneous Goods and Services"]

# Official PBS national weights of the 12 expenditure groups (CPI base 2015-16). Fixed: the user never
# types a weight. They add up to 100 (rounding: 100.01).
NATIONAL_GROUP_WEIGHT = [34.58, 1.02, 8.60, 23.63, 4.10, 2.79, 5.91, 2.21, 1.59, 3.79, 6.92, 4.87]

_PBS = [
    (0, ["Wheat", "Wheat flour", "Wheat products", "Besan", "Rice", "Bakery and confectionary", "Nimco", "Meat", "Chicken",
         "Fish", "Milk fresh", "Milk products", "Milk powder", "Eggs", "Butter", "Mustard oil", "Cooking oil",
         "Vegetable ghee", "Dry fruits", "Fresh fruits", "Pulse masoor", "Pulse moong", "Pulse mash", "Pulse gram",
         "Gram whole", "Beans", "Potatoes", "Onions", "Tomatoes", "Fresh vegetables", "Sugar", "Gur", "Honey",
         "Sweetmeat", "Ice cream", "Condiments and Spices", "Dessert preparation", "Tea", "Beverages"]),
    (1, ["Cigarettes", "Pan prepared"]),
    (2, ["Cotton cloth", "Woolen cloth", "Readymade garments", "Woolen readymade garments", "Tailoring", "Hosiery",
         "Dopatta", "Cleaning and laundering", "Footwear"]),
    (3, ["House rent", "Construction input items", "Construction wage rates", "Water supply", "Garbage collection",
         "Electricity charges", "Gas charges", "Liquified Hydrocarbons", "Solid Fuel"]),
    (4, ["Furniture and furnishing", "Carpets", "Household textiles", "Household equipments", "Plastic products",
         "Major tools & equipments", "Washing soap/detergents/match box", "Household servant"]),
    (5, ["Drugs and medicines", "Therapeutic Appliances and Equipments", "Doctor (MBBS) clinic fee", "Dental services",
         "Medical tests", "Hospitals services"]),
    (6, ["Motor vehicles", "Motor vehicle accessories", "Motor fuel", "Mechanical services", "Motor vehicle tax",
         "Transport services"]),
    (7, ["Postal services", "Communication apparatus", "Communication Services"]),
    (8, ["Recreation and culture", "Text books", "Newspapers", "Stationery"]),
    (9, ["Education"]),
    (10, ["Readymade food", "Marriage Hall Charges", "Accommodation Services"]),
    (11, ["Personal Grooming Services", "Electrical Appliances for Personal Care",
          "Appliances/Articles/Products for Personal Care", "Personal Effects n.e.c."]),
]

PBS_ITEMS = []                       # list of (group index, item name); the position is the item's id
for _g, _names in _PBS:
    for _n in _names:
        PBS_ITEMS.append((_g, _n))
N_ITEMS = len(PBS_ITEMS)             # 94 (the data file stores the position, so the order must never change)


def group_weight_total():
    s = 0.0
    for w in NATIONAL_GROUP_WEIGHT:
        s += w
    return s


def items_of_group(g):
    """Positions (ids) of the PBS items that belong to group g."""
    return [i for i in range(N_ITEMS) if PBS_ITEMS[i][0] == g]


# ------------------------------------------------------------------------------------ indicators
(IND_REAL_GROWTH, IND_NOM_GROWTH, IND_CPI_INFL, IND_DEFL_INFL, IND_NOM_GDP, IND_REAL_GDP,
 IND_POP, IND_UNEMP, IND_INV_SHARE, IND_EXP_SHARE, IND_CONS_SHARE, IND_PERCAPITA) = range(12)
NIND = 12
IND_NAME = ["Real GDP growth (%)", "Nominal GDP growth (%)", "CPI inflation (%)", "Deflator inflation (%)",
            "Nominal GDP", "Real GDP", "Population (millions)", "Unemployment (%)",
            "Investment (% of GDP)", "Exports (% of GDP)", "Consumption (% of GDP)", "GDP per capita (nominal)"]

# kinds of CPI (they are NEVER mixed in one calculation)
SRC_NONE, SRC_MANUAL, SRC_CUSTOM, SRC_PBS = 0, 1, 2, 3


def src_name(s):
    if s == SRC_MANUAL:
        return "Manually entered historical CPI"
    if s == SRC_CUSTOM:
        return "Custom Laspeyres CPI"
    if s == SRC_PBS:
        return "PBS-weighted CPI"
    return "none"


YEAR_MIN, YEAR_MAX = 1960, 2100
