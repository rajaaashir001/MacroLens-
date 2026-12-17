"""
store.py - the DataStore: owns ALL data of the program.

    * BST (key = year)       : ordered years, year ranges, in-order tables
    * Hash table (key = year): instant lookup of one year
    * Stack                  : undo of the last changes
    * Linked lists           : sector entries, basket items, base-year prices, history
It also saves and loads the data file, the settings file and the history file.
The data file format is the same as the original C++ engine, so old data files still load.
"""
import os

from .structures import Bst, HashTable, Stack, LinkedList, DynamicArray
from .algorithms import merge_sort, SortStats
from .models import (YearRecord, Entry, PriceEntry, PbsPrice, NCOMP, NFIELDS, N_ITEMS, FIELD_NAME,
                     find_entry, YEAR_MIN, YEAR_MAX)
from .util import parse_number, split_csv, now_text, num_raw, clean_name

DATA_FILE = "economic_ledger.dat"
SETTINGS_FILE = "settings.txt"
HISTORY_FILE = "history.txt"
REPORTS_INDEX = "reports_index.txt"


class BasketItem:
    """One item of the CUSTOM Laspeyres basket: name, unit, fixed base quantity Q0 and base-year price P0."""

    def __init__(self, name="", unit="", qty=0.0, base_price=0.0, group=0):
        self.name = name
        self.unit = unit
        self.qty = qty                  # Q0, 0 = not entered (old data files)
        self.base_price = base_price    # P0
        self.group = group              # kept only so old data files stay readable


class BasePrice:
    """A base-year price used to calculate real GDP."""

    def __init__(self, base_year=0, comp=0, sector="", price=0.0):
        self.base_year = base_year
        self.comp = comp
        self.sector = sector
        self.price = price


# undo record types
UA_FIELD, UA_ENTRY_ADD, UA_ENTRY_UPD, UA_ENTRY_DEL, UA_MODE, UA_DELYEAR = range(6)


class UndoAction:
    def __init__(self, kind):
        self.type = kind
        self.year = 0
        self.mode = 0          # 0 = nominal GDP, 1 = real GDP
        self.comp = 0
        self.sector = ""
        self.a = 0.0           # old price / old value
        self.b = 0.0           # old quantity
        self.field = 0
        self.flag = False      # field: did it have a value before?
        self.old_mode = 0
        self.old_base = 0
        self.rec = None        # the whole record when a year was deleted


def _record_before(a, b):
    return a.year < b.year


class DataStore:
    def __init__(self, data_dir=None):
        self.data_dir = data_dir or os.path.join(os.getcwd(), "data")
        self.tree = Bst()
        self.index = HashTable()
        self.undo = Stack()
        self.basket = LinkedList()          # custom basket items
        self.basket_base = 0                # base year of the custom basket (0 = not chosen)
        self.pbs_base = LinkedList()        # base-year prices of the PBS commodities
        self.pbs_base_year = 0              # base year of the PBS prices (0 = not chosen)
        self.base_prices = LinkedList()     # base-year prices for real GDP
        self.scale_label = "Rs."
        self.ask_save = True                # ask "save this result?" after every calculation
        self.dirty = False                  # unsaved changes?
        self.history = LinkedList()
        self.load_warnings = []

    # ------------------------------------------------------------ files
    def path(self, name):
        return os.path.join(self.data_dir, name)

    def reports_dir(self):
        d = os.path.join(self.data_dir, "reports")
        os.makedirs(d, exist_ok=True)
        return d

    # ------------------------------------------------------------ years
    def find(self, year):
        return self.index.find(year)

    def get_or_create(self, year):
        r = self.find(year)
        if r is not None:
            return r
        r = YearRecord(year)
        self.tree.insert(year, r)
        self.index.insert(year, r)
        self.dirty = True
        return r

    def years(self):
        """All years in ascending order (plain list)."""
        return self.tree.inorder().to_list()

    def years_in_range(self, lo, hi):
        return self.tree.range_query(lo, hi).to_list()

    def year_count(self):
        return self.tree.size()

    def delete_year(self, year):
        """Delete a whole year. The record stays on the undo stack so Undo can bring it back."""
        r = self.find(year)
        if r is None:
            return False
        self.tree.remove(year)
        self.index.remove(year)
        u = UndoAction(UA_DELYEAR)
        u.year = year
        u.rec = r
        self.undo.push(u)
        self.dirty = True
        return True

    # ------------------------------------------------------------ lists of entries
    @staticmethod
    def items(r, mode, comp):
        return r.nom_items[comp] if mode == 0 else r.real_items[comp]

    @staticmethod
    def mode_of(r, mode):
        return r.nom_mode if mode == 0 else r.real_mode

    def set_mode(self, r, mode, new_mode, new_full, new_base):
        """Change the entry mode (0 none, 1 full, 2 by item), with undo."""
        u = UndoAction(UA_MODE)
        u.year = r.year
        u.mode = mode
        if mode == 0:
            u.old_mode = r.nom_mode
            u.a = r.nom_full
        else:
            u.old_mode = r.real_mode
            u.a = r.real_full
            u.old_base = r.real_base
        self.undo.push(u)
        if mode == 0:
            r.nom_mode = new_mode
            r.nom_full = new_full
        else:
            r.real_mode = new_mode
            r.real_full = new_full
            r.real_base = new_base
        self.dirty = True

    def add_entry(self, r, mode, comp, sector, price, qty):
        self.items(r, mode, comp).insert_back(Entry(sector, price, qty))
        u = UndoAction(UA_ENTRY_ADD)
        u.year, u.mode, u.comp, u.sector = r.year, mode, comp, sector
        self.undo.push(u)
        if mode == 0:
            r.nom_zero[comp] = False
        else:
            r.real_zero[comp] = False
        self.dirty = True

    def update_entry(self, r, mode, comp, position, price, qty):
        e = self.items(r, mode, comp).get(position)
        u = UndoAction(UA_ENTRY_UPD)
        u.year, u.mode, u.comp, u.sector, u.a, u.b = r.year, mode, comp, e.sector, e.price, e.qty
        self.undo.push(u)
        e.price = price
        e.qty = qty
        self.dirty = True

    def delete_entry(self, r, mode, comp, position):
        lst = self.items(r, mode, comp)
        e = lst.get(position)
        u = UndoAction(UA_ENTRY_DEL)
        u.year, u.mode, u.comp, u.sector, u.a, u.b = r.year, mode, comp, e.sector, e.price, e.qty
        self.undo.push(u)
        lst.remove_at(position)
        self.dirty = True

    def mark_zero(self, r, mode, comp):
        if mode == 0:
            r.nom_zero[comp] = True
        else:
            r.real_zero[comp] = True
        self.dirty = True

    # ------------------------------------------------------------ simple fields
    def set_field(self, r, field, value):
        u = UndoAction(UA_FIELD)
        u.year, u.field, u.flag, u.a = r.year, field, r.f[field].has, r.f[field].v
        self.undo.push(u)
        r.f[field].set(value)
        self.dirty = True

    def clear_field(self, r, field):
        u = UndoAction(UA_FIELD)
        u.year, u.field, u.flag, u.a = r.year, field, r.f[field].has, r.f[field].v
        self.undo.push(u)
        r.f[field].clear()
        self.dirty = True

    # ------------------------------------------------------------ undo
    def undo_last(self):
        """Undo the last change. Returns (done, message)."""
        u = self.undo.pop()
        if u is None:
            return False, "Nothing to undo."
        if u.type == UA_DELYEAR:
            self.tree.insert(u.year, u.rec)
            self.index.insert(u.year, u.rec)
            self.dirty = True
            return True, "Undone: year %d was brought back." % u.year
        r = self.find(u.year)
        if r is None:
            return False, "That change belonged to a year that no longer exists."
        if u.type == UA_FIELD:
            if u.flag:
                r.f[u.field].set(u.a)
            else:
                r.f[u.field].clear()
            msg = "Undone: %s for %d restored." % (FIELD_NAME[u.field], u.year)
        elif u.type == UA_MODE:
            if u.mode == 0:
                r.nom_mode = u.old_mode
                r.nom_full = u.a
            else:
                r.real_mode = u.old_mode
                r.real_full = u.a
                r.real_base = u.old_base
            msg = "Undone: GDP entry mode for %d restored." % u.year
        else:
            lst = self.items(r, u.mode, u.comp)
            pos = find_entry(lst, u.sector)
            if u.type == UA_ENTRY_ADD:
                if pos >= 0:
                    lst.remove_at(pos)
                msg = "Undone: entry '%s' was removed." % u.sector
            elif u.type == UA_ENTRY_UPD:
                if pos >= 0:
                    e = lst.get(pos)
                    e.price = u.a
                    e.qty = u.b
                msg = "Undone: entry '%s' restored to its old values." % u.sector
            else:
                lst.insert_back(Entry(u.sector, u.a, u.b))
                msg = "Undone: entry '%s' was brought back." % u.sector
        self.dirty = True
        return True, msg

    # ------------------------------------------------------------ base prices and basket
    def find_stored_base_price(self, base_year, comp, sector):
        for b in self.base_prices:
            if b.base_year == base_year and b.comp == comp and b.sector == sector:
                return b.price
        return None

    def save_base_price(self, base_year, comp, sector, price):
        for b in self.base_prices:
            if b.base_year == base_year and b.comp == comp and b.sector == sector:
                b.price = price
                self.dirty = True
                return
        self.base_prices.insert_back(BasePrice(base_year, comp, sector, price))
        self.dirty = True

    def find_basket_item(self, name):
        i = 0
        for b in self.basket:
            if b.name == name:
                return i
            i += 1
        return -1

    # ------------------------------------------------------------ history
    def add_history(self, text):
        line = now_text() + " | " + text
        self.history.insert_back(line)
        try:
            os.makedirs(self.data_dir, exist_ok=True)
            with open(self.path(HISTORY_FILE), "a", encoding="utf-8") as f:
                f.write(line + "\n")
        except OSError:
            pass

    def load_history(self):
        self.history.clear()
        try:
            with open(self.path(HISTORY_FILE), encoding="utf-8") as f:
                for line in f:
                    line = line.strip()
                    if line:
                        self.history.insert_back(line)
        except OSError:
            pass

    def clear_history(self):
        self.history.clear()
        try:
            open(self.path(HISTORY_FILE), "w", encoding="utf-8").close()
        except OSError:
            pass

    # ------------------------------------------------------------ settings file
    def save_settings(self):
        try:
            os.makedirs(self.data_dir, exist_ok=True)
            with open(self.path(SETTINGS_FILE), "w", encoding="utf-8") as f:
                f.write("SCALE,%s\n" % clean_name(self.scale_label))
                f.write("ASKSAVE,%d\n" % (1 if self.ask_save else 0))
            return True
        except OSError:
            return False

    def load_settings(self):
        try:
            with open(self.path(SETTINGS_FILE), encoding="utf-8") as f:
                for line in f:
                    p = split_csv(line.strip())
                    if p[0] == "SCALE" and len(p) >= 2 and p[1]:
                        self.scale_label = p[1]
                    elif p[0] == "ASKSAVE" and len(p) >= 2:
                        self.ask_save = (p[1] != "0")
        except OSError:
            pass

    # ------------------------------------------------------------ data file: save
    def save(self):
        """Write the data file (to a temporary file first, so a failed save never damages the old one)."""
        lines = ["LEDGER_DATA,1", "BASKET_BASE,%d" % self.basket_base]
        for b in self.basket:
            lines.append("BASKETITEM,%d,%s,%s,%s,%s" % (b.group, clean_name(b.name), num_raw(b.base_price),
                                                       num_raw(b.qty), clean_name(b.unit)))
        lines.append("PBS_BASE_YEAR,%d" % self.pbs_base_year)
        for p in self.pbs_base:
            lines.append("PBSBASE,%d,%d,%s" % (p.cov, p.idx, num_raw(p.price)))
        for b in self.base_prices:
            lines.append("BASEPRICE,%d,%d,%s,%s" % (b.base_year, b.comp, clean_name(b.sector), num_raw(b.price)))
        for y in self.years():
            r = self.find(y)
            lines.append("YEAR,%d" % r.year)
            lines.append("NOM,%d,%s" % (r.nom_mode, num_raw(r.nom_full)))
            lines.append("REAL,%d,%s,%d" % (r.real_mode, num_raw(r.real_full), r.real_base))
            for c in range(NCOMP):
                if r.nom_zero[c]:
                    lines.append("NOMZERO,%d" % c)
                if r.real_zero[c]:
                    lines.append("REALZERO,%d" % c)
                for e in r.nom_items[c]:
                    lines.append("NOMENTRY,%d,%s,%s,%s" % (c, clean_name(e.sector), num_raw(e.price), num_raw(e.qty)))
                for e in r.real_items[c]:
                    lines.append("REALENTRY,%d,%s,%s,%s" % (c, clean_name(e.sector), num_raw(e.price), num_raw(e.qty)))
            for k in range(NFIELDS):
                if r.f[k].has:
                    lines.append("FIELD,%d,%s" % (k, num_raw(r.f[k].v)))
            for p in r.basket_prices:
                lines.append("BPRICE,%s,%s" % (clean_name(p.name), num_raw(p.price)))
            for p in r.pbs_prices:
                lines.append("PBSPRICE,%d,%d,%s" % (p.cov, p.idx, num_raw(p.price)))
            lines.append("END_YEAR")
        try:
            os.makedirs(self.data_dir, exist_ok=True)
            tmp = self.path(DATA_FILE + ".tmp")
            with open(tmp, "w", encoding="utf-8") as f:
                f.write("\n".join(lines) + "\n")
            os.replace(tmp, self.path(DATA_FILE))
        except OSError:
            return False
        self.dirty = False
        return True

    # ------------------------------------------------------------ data file: load
    def _insert_median_first(self, recs, lo, hi):
        """Years are inserted 'median first' so the BST stays balanced even though the file is sorted."""
        if lo > hi:
            return
        mid = (lo + hi) // 2
        r = recs[mid]
        if self.tree.insert(r.year, r):
            self.index.insert(r.year, r)
        self._insert_median_first(recs, lo, mid - 1)
        self._insert_median_first(recs, mid + 1, hi)

    def rebalance(self):
        """Rebuild the tree so its height is small again (sorted input makes a BST a chain: O(n) search)."""
        ys = self.years()
        recs = DynamicArray()
        for y in ys:
            recs.push_back(self.find(y))
        for y in ys:
            self.tree.remove(y)
        self._insert_median_first(recs, 0, recs.size() - 1)

    def load(self):
        """Load the data file. Returns False if the file does not exist."""
        self.load_warnings = []
        try:
            f = open(self.path(DATA_FILE), encoding="utf-8")
        except OSError:
            return False
        self.clear_all()
        recs = DynamicArray()
        holder = [None]                  # holder[0] = the year record being read
        with f:
            for line_no, raw in enumerate(f, 1):
                line = raw.strip()
                if not line:
                    continue
                if not self._load_line(line, recs, holder):
                    self.load_warnings.append("Skipped damaged line %d of %s." % (line_no, DATA_FILE))
        merge_sort(recs, _record_before, SortStats())
        self._insert_median_first(recs, 0, recs.size() - 1)
        self.dirty = False
        return True

    def _load_line(self, line, recs, holder):
        """Interpret one line of the data file. Returns False for a damaged line."""
        p = split_csv(line)
        tag = p[0]
        n = len(p)
        cur = holder[0]

        def nums(*idx):
            out = []
            for i in idx:
                v = parse_number(p[i])
                if v is None:
                    return None
                out.append(v)
            return out

        if tag == "LEDGER_DATA":
            return True
        if tag == "BASKET_BASE" and n >= 2:
            v = nums(1)
            if v is None:
                return False
            self.basket_base = int(v[0])
            return True
        if tag == "BASKETITEM" and n >= 4:
            v = nums(1, 3)
            if v is None:
                return False
            b = BasketItem(name=p[2], base_price=v[1], group=int(v[0]))
            if n >= 5:
                q = parse_number(p[4])
                if q is not None and q > 0:
                    b.qty = q
            if n >= 6:
                b.unit = p[5]
            self.basket.insert_back(b)
            return True
        if tag == "PBS_BASE_YEAR" and n >= 2:
            v = nums(1)
            if v is None:
                return False
            self.pbs_base_year = int(v[0])
            return True
        if tag == "PBSBASE" and n >= 4:
            v = nums(1, 2, 3)
            if v is None or v[0] != 0 or not (0 <= v[1] < N_ITEMS):
                return False
            self.pbs_base.insert_back(PbsPrice(int(v[0]), int(v[1]), v[2]))
            return True
        if tag == "BASEPRICE" and n >= 5:
            v = nums(1, 2, 4)
            if v is None:
                return False
            self.base_prices.insert_back(BasePrice(int(v[0]), int(v[1]), p[3], v[2]))
            return True
        if tag == "YEAR" and n >= 2:
            v = nums(1)
            if v is None:
                return False
            holder[0] = YearRecord(int(v[0]))
            recs.push_back(holder[0])
            return True
        if cur is None:
            return False
        if tag == "END_YEAR":
            holder[0] = None
            return True
        if tag == "NOM" and n >= 3:
            v = nums(1, 2)
            if v is None:
                return False
            cur.nom_mode, cur.nom_full = int(v[0]), v[1]
            return True
        if tag == "REAL" and n >= 4:
            v = nums(1, 2, 3)
            if v is None:
                return False
            cur.real_mode, cur.real_full, cur.real_base = int(v[0]), v[1], int(v[2])
            return True
        if tag in ("NOMZERO", "REALZERO") and n >= 2:
            v = nums(1)
            if v is None or not (0 <= v[0] < NCOMP):
                return False
            if tag == "NOMZERO":
                cur.nom_zero[int(v[0])] = True
            else:
                cur.real_zero[int(v[0])] = True
            return True
        if tag in ("NOMENTRY", "REALENTRY") and n >= 5:
            v = nums(1, 3, 4)
            if v is None or not (0 <= v[0] < NCOMP):
                return False
            e = Entry(p[2], v[1], v[2])
            if tag == "NOMENTRY":
                cur.nom_items[int(v[0])].insert_back(e)
            else:
                cur.real_items[int(v[0])].insert_back(e)
            return True
        if tag == "FIELD" and n >= 3:
            v = nums(1, 2)
            if v is None or not (0 <= v[0] < NFIELDS):
                return False
            cur.f[int(v[0])].set(v[1])
            return True
        if tag == "PBSPRICE" and n >= 4:
            v = nums(1, 2, 3)
            if v is None or v[0] != 0 or not (0 <= v[1] < N_ITEMS):
                return False
            cur.pbs_prices.insert_back(PbsPrice(int(v[0]), int(v[1]), v[2]))
            return True
        if tag == "BPRICE" and n >= 3:
            v = nums(2)
            if v is None:
                return False
            cur.basket_prices.insert_back(PriceEntry(p[1], v[0]))
            return True
        return False

    # ------------------------------------------------------------ clear
    def clear_all(self):
        """Remove every year, price list and the undo stack."""
        self.tree = Bst()
        self.index = HashTable()
        self.undo.clear()
        self.basket.clear()
        self.base_prices.clear()
        self.pbs_base.clear()
        self.pbs_base_year = 0
        self.basket_base = 0
        self.dirty = True

    def reports_index_add(self, filename):
        try:
            with open(self.path(REPORTS_INDEX), "a", encoding="utf-8") as f:
                f.write(filename + "\n")
        except OSError:
            pass

    def reports_index_list(self):
        out = []
        try:
            with open(self.path(REPORTS_INDEX), encoding="utf-8") as f:
                for line in f:
                    if line.strip():
                        out.append(line.strip())
        except OSError:
            pass
        return out
