"""
context.py - the bridge between the calculations and the screen.

    UI        : the questions a calculation may ask the user. The GUI implements them with dialogs,
                the tests implement them with ready-made answers (ScriptedUI).
    Ctx       : store + calc + ui together, passed to every analysis function.
    ensure_*  : "if a number is missing, ask for it right now, save it, and carry on".
"""
from .calc import Calc
from .models import (FIELD_NAME, FIELD_MIN, FIELD_MAX, FIELD_MIN_INCLUSIVE, field_range_text, YEAR_MIN, YEAR_MAX,
                     F_DEFL, SRC_NONE)
from .result import Notice, Cancelled
from .util import num


class UI:
    """Base class: every question is answered 'cancel' until a real UI replaces it."""

    def ask_number(self, prompt, lo, hi, lo_inclusive=True, title="Enter a value", default=None):
        raise Cancelled()

    def ask_yes(self, prompt, title="Please confirm"):
        raise Cancelled()

    def ask_choice(self, prompt, options, title="Choose"):
        raise Cancelled()

    def info(self, text, title="Information"):
        pass

    def gdp_entry(self, mode, year):
        """Open the GDP entry window for a year (mode 0 nominal, 1 real). Returns when it is closed."""
        raise Cancelled()

    def cpi_entry(self, year, kind):
        """kind: 'pbs' or 'custom'. Opens the price-entry window for the year. Returns when it is closed."""
        raise Cancelled()


class ScriptedUI(UI):
    """Answers questions from queues - used by the tests. Each queue is a list consumed from the front."""

    def __init__(self, numbers=None, yes=None, choices=None, on_gdp_entry=None, on_cpi_entry=None):
        self.numbers = list(numbers or [])
        self.yes = list(yes or [])
        self.choices = list(choices or [])
        self.on_gdp_entry = on_gdp_entry
        self.on_cpi_entry = on_cpi_entry
        self.log = []

    def ask_number(self, prompt, lo, hi, lo_inclusive=True, title="Enter a value", default=None):
        self.log.append(("number", prompt))
        if not self.numbers:
            raise Cancelled()
        return self.numbers.pop(0)

    def ask_yes(self, prompt, title="Please confirm"):
        self.log.append(("yes", prompt))
        if not self.yes:
            return False
        return self.yes.pop(0)

    def ask_choice(self, prompt, options, title="Choose"):
        self.log.append(("choice", prompt))
        if not self.choices:
            raise Cancelled()
        return self.choices.pop(0)

    def info(self, text, title="Information"):
        self.log.append(("info", text))

    def gdp_entry(self, mode, year):
        self.log.append(("gdp_entry", mode, year))
        if self.on_gdp_entry:
            self.on_gdp_entry(mode, year)

    def cpi_entry(self, year, kind):
        self.log.append(("cpi_entry", year, kind))
        if self.on_cpi_entry:
            self.on_cpi_entry(year, kind)


class Ctx:
    def __init__(self, store, ui=None):
        self.store = store
        self.calc = Calc(store)
        self.ui = ui if ui is not None else UI()

    def history(self, title, formula, result):
        self.store.add_history("%s | %s | %s" % (title, formula, result))

    # ------------------------------------------------------------------ years
    def need_year(self, year):
        if year is None or not (YEAR_MIN <= int(year) <= YEAR_MAX):
            raise Notice("Please choose a year from %d to %d." % (YEAR_MIN, YEAR_MAX), "Year needed")
        return int(year)

    def need_record(self, year):
        r = self.store.find(year)
        if r is None:
            raise Notice("No data has been entered for %d yet." % year, "No data")
        return r

    def need_any_data(self):
        ys = self.store.years()
        if not ys:
            raise Notice("No data has been entered yet.\n\nEnter GDP in the GDP module, or use "
                         "Data Management > Load demo data to try the program.", "No data")
        return ys

    # ------------------------------------------------------------------ ensure_*
    def ensure_gdp(self, year, mode):
        """GDP of a year; if it is missing, offer to enter it now. Returns the value or raises Notice."""
        name = "Nominal" if mode == 0 else "Real"
        v, why = self.calc.gdp(year, mode)
        if v is not None:
            return v
        if not self.ui.ask_yes("%s GDP for %d is not available (%s).\n\nEnter it now?" % (name, year, why),
                               "%s GDP needed" % name):
            raise Notice("%s GDP for %d is needed for this calculation." % (name, year), "Data missing")
        self.ui.gdp_entry(mode, year)
        v, why = self.calc.gdp(year, mode)
        if v is None:
            raise Notice("%s GDP for %d is still not complete (%s)." % (name, year, why), "Data missing")
        return v

    def ensure_field(self, year, field):
        """A simple input (population, tax, ...). Asks for it when missing and saves it."""
        r = self.store.find(year)
        if r is not None and r.f[field].has:
            return r.f[field].v
        if not self.ui.ask_yes("%s for %d is missing.\n\nEnter it now? (it will be saved)" % (FIELD_NAME[field], year),
                               "Data missing"):
            raise Notice("%s for %d is needed for this calculation." % (FIELD_NAME[field], year), "Data missing")
        v = self.ui.ask_number("%s for %d\n(allowed: %s)" % (FIELD_NAME[field], year, field_range_text(field)),
                               FIELD_MIN[field], FIELD_MAX[field], FIELD_MIN_INCLUSIVE[field],
                               title=FIELD_NAME[field])
        self.store.set_field(self.store.get_or_create(year), field, v)
        return v

    def ensure_components(self, year):
        """Nominal GDP entered BY SECTOR (all five components). Offers to enter / complete it now."""
        r = self.store.find(year)
        if r is not None and r.nom_mode == 2 and self.calc.nominal_gdp(year)[0] is not None:
            return r
        if not self.ui.ask_yes("This analysis needs nominal GDP entered BY SECTOR for %d (all five components: C, I, G, X, M)."
                               "\n\nEnter or complete it now?" % year, "GDP by sector needed"):
            raise Notice("Nominal GDP by sector (C, I, G, X, M) for %d is needed for this analysis." % year, "Data missing")
        self.ui.gdp_entry(0, year)
        r = self.store.find(year)
        if r is None or r.nom_mode != 2 or self.calc.nominal_gdp(year)[0] is None:
            raise Notice("Nominal GDP for %d is still not complete by sector." % year, "Data missing")
        return r

    def ensure_cpi(self, year):
        """CPI of a year; if missing, offer the three ways to get it. Returns (value, source)."""
        v, why, src = self.calc.cpi_of_src(year)
        if v is not None:
            return v, src
        k = self.ui.ask_choice("The CPI for %d is not available (%s).\n\nHow do you want to provide it?" % (year, why),
                               ["Type a published CPI index value",
                                "Calculate it with the PBS-weighted CPI (enter commodity prices)",
                                "Calculate it with my own custom basket (enter item prices)"], "CPI needed")
        if k == 0:
            x = self.ui.ask_number("CPI index for %d (the base year is usually 100)" % year, 0, 1e9, False,
                                   title="CPI index")
            self.store.set_field(self.store.get_or_create(year), 2, x)
        elif k == 1:
            self.ui.cpi_entry(year, "pbs")
        else:
            self.ui.cpi_entry(year, "custom")
        v, why, src = self.calc.cpi_of_src(year)
        if v is None:
            raise Notice("The CPI for %d is still not available (%s)." % (year, why), "CPI missing")
        return v, src

    def ensure_deflator(self, year):
        r = self.store.find(year)
        if r is not None and r.f[F_DEFL].has:
            return r.f[F_DEFL].v
        n = self.ensure_gdp(year, 0)
        re = self.ensure_gdp(year, 1)
        if re <= 0:
            raise Notice("Real GDP of %d is zero, so the deflator cannot be calculated." % year)
        return n / re * 100.0

    def get_base_price(self, base_year, comp, sector):
        """Base-year price for real GDP: (1) the base year's own sector data, (2) stored base prices,
        (3) ask the user (and store the answer)."""
        b = self.store.find(base_year)
        if b is not None and b.nom_mode == 2:
            for e in b.nom_items[comp]:
                if e.sector == sector:
                    return e.price
        p = self.store.find_stored_base_price(base_year, comp, sector)
        if p is not None:
            return p
        p = self.ui.ask_number("The %d price of '%s' is not stored.\nEnter the base-year price:" % (base_year, sector),
                               0, 1e15, False, title="Base-year price")
        self.store.save_base_price(base_year, comp, sector, p)
        return p
