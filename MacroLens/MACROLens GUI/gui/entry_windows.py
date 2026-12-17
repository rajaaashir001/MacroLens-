"""entry_windows.py - the data-entry windows: GDP (full amount or by sector), PBS commodity prices,
and the custom CPI basket. They only call the checked operations in macronex.cpi_ops."""
import tkinter as tk
from tkinter import ttk

from macronex import cpi_ops as ops
from macronex.context import Ctx
from macronex.models import (NCOMP, COMP_NAME, SECTORS, NGROUPS, GROUP_NAME, N_ITEMS, PBS_ITEMS, items_of_group,
                             F_CPI, YEAR_MIN, YEAR_MAX)
from macronex.result import Notice, Cancelled
from macronex.util import num, money, parse_number

from .dialogs import Dialog, TkUI, message, yes_no, ask_number_dialog
from .widgets import Btn, ScrollFrame, font, grab


def form_dialog(app, title, text, fields):
    """fields: list of (label, initial, choices or None). Returns the typed strings, or None."""
    d = Dialog(app, title, 480)
    d.title_label(title)
    if text:
        d.text_label(text, muted=True)
    vars_ = []
    for label, initial, choices in fields:
        tk.Label(d.body, text=label, bg=d.th["card"], fg=d.th["text"], font=font(10), anchor="w").pack(fill="x", pady=(6, 0))
        v = tk.StringVar(value=initial)
        if choices:
            w = ttk.Combobox(d.body, textvariable=v, values=choices, font=font(11))
            w.pack(fill="x", ipady=3)
        else:
            w = tk.Entry(d.body, textvariable=v, font=font(11), bg=d.th["bg"], fg=d.th["text"],
                         insertbackground=d.th["text"], relief="flat", highlightthickness=1,
                         highlightbackground=d.th["border"], highlightcolor=d.th["accent"])
            w.pack(fill="x", ipady=5)
        vars_.append(v)
    d.buttons([("Cancel", d.cancel, "soft"), ("Save", lambda: d.close([v.get().strip() for v in vars_]), "primary")])
    d.win.bind("<Return>", lambda e: d.close([v.get().strip() for v in vars_]))
    return d.show()


class _EntryBase:
    """A big window that stays open until Done. Subclasses build into self.content."""

    def __init__(self, app, title, subtitle, width=900, height=680):
        self.app, self.th = app, app.th
        self.ui = TkUI(app)
        self.ctx = Ctx(app.store, self.ui)
        th = self.th
        self.win = tk.Toplevel(app.root)
        self.win.title(title)
        self.win.configure(bg=th["bg"])
        self.win.transient(app.root)
        self.win.minsize(700, 480)
        self.win.protocol("WM_DELETE_WINDOW", self.close)
        self.win.bind("<Escape>", lambda e: self.close())
        root = app.root
        x = root.winfo_rootx() + max(0, (root.winfo_width() - width) // 2)
        y = root.winfo_rooty() + max(0, (root.winfo_height() - height) // 5)
        self.win.geometry("%dx%d+%d+%d" % (width, height, max(0, x), max(0, y)))
        head = tk.Frame(self.win, bg=th["top"], padx=24, pady=14)
        head.pack(fill="x")
        tk.Label(head, text=title, bg=th["top"], fg=th["side_text"], font=font(17, bold=True), anchor="w").pack(fill="x")
        tk.Label(head, text=subtitle, bg=th["top"], fg=th["side_mute"], font=font(10), anchor="w").pack(fill="x")
        foot = tk.Frame(self.win, bg=th["bg"], padx=20, pady=12)
        foot.pack(side="bottom", fill="x")
        self.status = tk.Label(foot, text="", bg=th["bg"], fg=th["muted"], font=font(10), anchor="w")
        self.status.pack(side="left", fill="x", expand=True)
        Btn(foot, "Done", self.close, th, "primary", width=10).pack(side="right")
        self.scroll = ScrollFrame(self.win, th["bg"])
        self.scroll.pack(fill="both", expand=True)
        self.content = tk.Frame(self.scroll.body, bg=th["bg"], padx=20, pady=12)
        self.content.pack(fill="both", expand=True)
        self.closed_early = False

    def show(self):
        if self.closed_early:
            return
        grab(self.win)
        self.win.focus_set()
        self.win.wait_window(self.win)

    def close(self):
        try:
            self.win.grab_release()
        except tk.TclError:
            pass
        self.win.destroy()

    def say(self, text, bad=False):
        self.status.configure(text=text, fg=self.th["bad"] if bad else self.th["good"])

    def guard(self, fn, *a):
        """Runs an operation; a Notice becomes a message, Cancelled is ignored. Returns True when it worked."""
        try:
            fn(*a)
            return True
        except Notice as n:
            message(self.app, n.title, n.message, "warn")
        except Cancelled:
            pass
        return False

    def clear(self):
        for w in self.content.winfo_children():
            w.destroy()

    def card(self, title=None):
        th = self.th
        c = tk.Frame(self.content, bg=th["card"], highlightthickness=1, highlightbackground=th["border"], padx=14, pady=10)
        c.pack(fill="x", pady=7)
        if title:
            tk.Label(c, text=title, bg=th["card"], fg=th["head"], font=font(12, bold=True), anchor="w").pack(fill="x", pady=(0, 6))
        return c

    def entry(self, parent, value="", width=18):
        th = self.th
        v = tk.StringVar(value=value)
        e = tk.Entry(parent, textvariable=v, font=font(11), width=width, bg=th["bg"], fg=th["text"],
                     insertbackground=th["text"], relief="flat", highlightthickness=1, highlightbackground=th["border"],
                     highlightcolor=th["accent"])
        return v, e

    def tree(self, parent, headers, widths, height):
        tr = ttk.Treeview(parent, columns=["c%d" % i for i in range(len(headers))], show="headings", height=height)
        for i, (h, w) in enumerate(zip(headers, widths)):
            tr.heading("c%d" % i, text=h)
            tr.column("c%d" % i, width=w, anchor="w" if i == 0 else "e", stretch=True)
        tr.tag_configure("alt", background=self.th["row_alt"])
        return tr

    def selected(self, tr):
        s = tr.selection()
        return tr.index(s[0]) if s else None


# ======================================================================================= GDP entry
class GdpEntryWindow(_EntryBase):
    def __init__(self, app, mode, year):
        kind = "Nominal" if mode == 0 else "Real"
        _EntryBase.__init__(self, app, "%s GDP - %d" % (kind, year),
                            "Enter the GDP as one full amount, or by sector (C, I, G, X, M). Everything is saved as you go.")
        self.mode, self.year = mode, year
        r = app.store.find(year)
        self.base = r.real_base if (r and mode == 1 and r.real_base) else 0
        self.base_var = tk.StringVar(value=str(self.base) if self.base else "")
        cur = app.store.mode_of(r, mode) if r else 0
        self.view = 2 if cur == 2 else 1
        self.render()

    # ---- helpers
    def record(self):
        return self.app.store.find(self.year)

    def base_year(self):
        if self.mode == 0:
            return 0
        x = parse_number(self.base_var.get())
        if x is None or x != int(x) or not (YEAR_MIN <= x <= YEAR_MAX):
            raise Notice("Type the base year of the real GDP first (%d - %d)." % (YEAR_MIN, YEAR_MAX), "Base year needed")
        return int(x)

    def total_text(self):
        v, why = self.ctx.calc.gdp(self.year, self.mode)
        return ("Current GDP: Rs. " + money(v) + " " + self.app.store.scale_label) if v is not None else "Current GDP: not complete (%s)" % why

    # ---- drawing
    def render(self):
        th = self.th
        self.clear()
        top = self.card()
        row = tk.Frame(top, bg=th["card"])
        row.pack(fill="x")
        tk.Label(row, text="Year %d" % self.year, bg=th["card"], fg=th["head"], font=font(14, bold=True)).pack(side="left")
        tk.Label(row, text=self.total_text(), bg=th["card"], fg=th["text"], font=font(11)).pack(side="right")
        if self.mode == 1:
            r2 = tk.Frame(top, bg=th["card"])
            r2.pack(fill="x", pady=(8, 0))
            tk.Label(r2, text="Base year of the real GDP:", bg=th["card"], fg=th["text"], font=font(10)).pack(side="left")
            _v, e = self.entry(r2, "", 8)
            e.configure(textvariable=self.base_var)
            e.pack(side="left", padx=8)
            tk.Label(r2, text="(prices of this year are used for every sector)", bg=th["card"], fg=th["muted"],
                     font=font(9)).pack(side="left")
        sw = tk.Frame(top, bg=th["card"])
        sw.pack(fill="x", pady=(10, 0))
        Btn(sw, "Full amount", lambda: self.switch(1), th, "primary" if self.view == 1 else "soft").pack(side="left")
        Btn(sw, "By sector (C, I, G, X, M)", lambda: self.switch(2), th, "primary" if self.view == 2 else "soft").pack(
            side="left", padx=8)
        if self.view == 1:
            self.draw_full()
        else:
            self.draw_sectors()

    def switch(self, view):
        if view == 2:
            try:
                ops.gdp_begin_items(self.ctx, self.year, self.mode, self.base_year())
            except Notice as n:
                message(self.app, n.title, n.message, "warn")
                return
        self.view = view
        self.render()

    def draw_full(self):
        th = self.th
        c = self.card("Full amount (%s)" % self.app.store.scale_label)
        r = self.record()
        cur = ""
        if r and self.app.store.mode_of(r, self.mode) == 1:
            cur = "%g" % (r.nom_full if self.mode == 0 else r.real_full)
        v, e = self.entry(c, cur, 24)
        e.pack(side="left", ipady=4)

        def save():
            amount = parse_number(v.get())
            if self.guard(lambda: ops.gdp_set_full(self.ctx, self.year, self.mode, amount, self.base_year() if self.mode else 0)):
                self.say("Saved.")
                self.render()
        Btn(c, "Save amount", save, th, "primary").pack(side="left", padx=10)

    def draw_sectors(self):
        th = self.th
        r = self.record()
        for comp in range(NCOMP):
            lst = self.app.store.items(r, self.mode, comp)
            zero = r.nom_zero[comp] if self.mode == 0 else r.real_zero[comp]
            c = self.card(COMP_NAME[comp] + ("   - entered as zero" if zero and lst.size() == 0 else ""))
            tr = self.tree(c, ["Sector", "Price", "Quantity", "Value"], [220, 120, 120, 140], max(2, min(lst.size(), 6)))
            n = 0
            for e in lst:
                tr.insert("", "end", values=(e.sector, num(e.price), num(e.qty), num(e.value())), tags=("alt",) if n % 2 else ())
                n += 1
            tr.pack(fill="x")
            row = tk.Frame(c, bg=th["card"])
            row.pack(fill="x", pady=(8, 0))
            Btn(row, "Add sector", lambda comp=comp: self.add(comp), th, "primary").pack(side="left")
            Btn(row, "Edit selected", lambda comp=comp, tr=tr: self.edit(comp, tr), th, "soft").pack(side="left", padx=6)
            Btn(row, "Delete selected", lambda comp=comp, tr=tr: self.delete(comp, tr), th, "soft").pack(side="left")
            Btn(row, "This component is zero", lambda comp=comp: self.zero(comp), th, "soft").pack(side="left", padx=6)
            if self.mode == 1:
                Btn(row, "Copy from nominal", lambda comp=comp: self.copy_nominal(comp), th, "soft").pack(side="left")

    # ---- operations
    def add(self, comp):
        fields = [("Sector (choose or type)", "", SECTORS[comp])]
        if self.mode == 0:
            fields.append(("Price (per unit)", "1", None))
        fields.append(("Quantity", "", None))
        out = form_dialog(self.app, "Add to " + COMP_NAME[comp], "Value = price x quantity." + (
            "\nFor real GDP the base-year price is used (asked once if it is not stored)." if self.mode else ""), fields)
        if out is None:
            return
        sector = out[0]
        price = parse_number(out[1]) if self.mode == 0 else None
        qty = parse_number(out[-1])
        if self.guard(lambda: ops.gdp_add_sector(self.ctx, self.record(), self.mode, comp, sector, price, qty)):
            self.say("Sector added.")
            self.render()

    def edit(self, comp, tr):
        pos = self.selected(tr)
        if pos is None:
            message(self.app, "Choose a row", "Click a row in the table first, then press Edit.", "warn")
            return
        e = self.app.store.items(self.record(), self.mode, comp).get(pos)
        out = form_dialog(self.app, "Edit " + e.sector, "", [("Price", "%g" % e.price, None), ("Quantity", "%g" % e.qty, None)])
        if out is None:
            return
        if self.guard(lambda: ops.gdp_update_sector(self.ctx, self.record(), self.mode, comp, pos, parse_number(out[0]),
                                                    parse_number(out[1]))):
            self.say("Updated.")
            self.render()

    def delete(self, comp, tr):
        pos = self.selected(tr)
        if pos is None:
            message(self.app, "Choose a row", "Click a row in the table first, then press Delete.", "warn")
            return
        if yes_no(self.app, "Delete sector", "Delete the selected sector? (Data > Undo can bring it back.)"):
            ops.gdp_delete_sector(self.ctx, self.record(), self.mode, comp, pos)
            self.say("Deleted.")
            self.render()

    def zero(self, comp):
        if self.guard(lambda: ops.gdp_mark_zero(self.ctx, self.record(), self.mode, comp)):
            self.say("Saved as zero.")
            self.render()

    def copy_nominal(self, comp):
        added = [0]

        def run():
            added[0] = ops.gdp_fill_from_nominal(self.ctx, self.record(), comp)
        if self.guard(run):
            self.say("%d sector(s) copied from the nominal data." % added[0])
            self.render()


# ======================================================================================= PBS CPI prices
class PbsWindow(_EntryBase):
    def __init__(self, app, year):
        _EntryBase.__init__(self, app, "PBS-Weighted CPI - prices for %d" % year,
                            "Enter commodity prices. The 12 group weights are the official PBS weights and are fixed.")
        self.year = year
        if not ops.allow_item_prices(self.ctx, year):
            self.closed_early = True
            self.win.destroy()
            return
        self.group = 0
        self.base_var = tk.StringVar(value=str(app.store.pbs_base_year) if app.store.pbs_base_year else "")
        self.render()

    def render(self):
        th = self.th
        self.clear()
        c = self.card("Base year")
        row = tk.Frame(c, bg=th["card"])
        row.pack(fill="x")
        tk.Label(row, text="Base year of the PBS prices:", bg=th["card"], fg=th["text"], font=font(10)).pack(side="left")
        _v, e = self.entry(row, "", 8)
        e.configure(textvariable=self.base_var)
        e.pack(side="left", padx=8)
        Btn(row, "Set base year", self.set_base, th, "soft").pack(side="left")
        have = sum(1 for i in range(N_ITEMS) if ops.pbs_price(self.ctx, self.year, i) is not None)
        tk.Label(c, text="Prices entered for %d: %d of %d items. Base-year prices are stored once and reused." % (
            self.year, have, N_ITEMS), bg=th["card"], fg=th["muted"], font=font(9), anchor="w").pack(fill="x", pady=(6, 0))
        g = self.card("Expenditure group")
        names = ["%d. %s" % (i + 1, GROUP_NAME[i]) for i in range(NGROUPS)]
        self.gvar = tk.StringVar(value=names[self.group])
        cb = ttk.Combobox(g, textvariable=self.gvar, values=names, state="readonly", font=font(11), width=60)
        cb.pack(anchor="w")
        cb.bind("<<ComboboxSelected>>", lambda e: self.pick(names))
        yes, total = ops.pbs_group_counts(self.ctx, self.year, self.group)
        tk.Label(g, text="This group: %d of %d items have a price for %d." % (yes, total, self.year), bg=th["card"],
                 fg=th["muted"], font=font(9), anchor="w").pack(fill="x", pady=(4, 6))
        ids = items_of_group(self.group)
        self.ids = ids
        self.tr = self.tree(g, ["Item", "Base price", "Price %d" % self.year], [380, 130, 130], min(len(ids), 12))
        for n, i in enumerate(ids):
            b, p = ops.pbs_price(self.ctx, self.year, i, True), ops.pbs_price(self.ctx, self.year, i)
            self.tr.insert("", "end", values=(PBS_ITEMS[i][1], "-" if b is None else num(b), "-" if p is None else num(p)),
                           tags=("alt",) if n % 2 else ())
        self.tr.pack(fill="x")
        self.tr.bind("<Double-1>", lambda e: self.edit())
        row2 = tk.Frame(g, bg=th["card"])
        row2.pack(fill="x", pady=(8, 0))
        Btn(row2, "Enter / edit prices of the selected item", self.edit, th, "primary").pack(side="left")
        Btn(row2, "Remove selected prices", self.remove, th, "soft").pack(side="left", padx=8)

    def pick(self, names):
        self.group = names.index(self.gvar.get())
        self.render()

    def set_base(self):
        x = parse_number(self.base_var.get())
        if self.guard(lambda: ops.pbs_set_base_year(self.ctx, int(x) if x is not None and x == int(x) else None)):
            self.say("Base year saved.")

    def edit(self):
        pos = self.selected(self.tr)
        if pos is None:
            message(self.app, "Choose a row", "Click an item first.", "warn")
            return
        if not self.app.store.pbs_base_year:
            message(self.app, "Base year needed", "Set the base year first (top of this window).", "warn")
            return
        i = self.ids[pos]
        b, p = ops.pbs_price(self.ctx, self.year, i, True), ops.pbs_price(self.ctx, self.year, i)
        out = form_dialog(self.app, PBS_ITEMS[i][1], "Leave a box empty to keep it unchanged.",
                          [("Base-year price (%d)" % self.app.store.pbs_base_year, "" if b is None else "%g" % b, None),
                           ("Price in %d" % self.year, "" if p is None else "%g" % p, None)])
        if out is None:
            return
        ok = True
        if out[0]:
            ok = self.guard(lambda: ops.pbs_set_price(self.ctx, self.year, i, parse_number(out[0]), True)) and ok
        if out[1]:
            ok = self.guard(lambda: ops.pbs_set_price(self.ctx, self.year, i, parse_number(out[1]), False)) and ok
        if ok:
            self.say("Saved.")
        self.render()

    def remove(self):
        pos = self.selected(self.tr)
        if pos is None:
            message(self.app, "Choose a row", "Click an item first.", "warn")
            return
        i = self.ids[pos]
        ops.pbs_clear_price(self.ctx, self.year, i, False)
        ops.pbs_clear_price(self.ctx, self.year, i, True)
        self.say("Prices of the item removed.")
        self.render()


# ======================================================================================= custom basket
class CustomBasketWindow(_EntryBase):
    def __init__(self, app, year):
        _EntryBase.__init__(self, app, "My Own CPI Basket - prices for %d" % year,
                            "A Laspeyres index: fixed base quantities Q0 and base prices P0, compared with this year's prices.")
        self.year = year
        if not ops.allow_item_prices(self.ctx, year):
            self.closed_early = True
            self.win.destroy()
            return
        self.base_var = tk.StringVar(value=str(app.store.basket_base) if app.store.basket_base else "")
        self.render()

    def render(self):
        th = self.th
        self.clear()
        c = self.card("Base year")
        row = tk.Frame(c, bg=th["card"])
        row.pack(fill="x")
        tk.Label(row, text="Base year of the basket:", bg=th["card"], fg=th["text"], font=font(10)).pack(side="left")
        _v, e = self.entry(row, "", 8)
        e.configure(textvariable=self.base_var)
        e.pack(side="left", padx=8)
        Btn(row, "Set base year", self.set_base, th, "soft").pack(side="left")
        b = self.card("Basket items")
        items = list(self.app.store.basket)
        self.tr = self.tree(b, ["Item", "Unit", "Q0", "P0", "Price %d" % self.year], [220, 90, 100, 100, 120], max(3, min(len(items), 10)))
        for n, it in enumerate(items):
            p = ops.custom_get_price(self.ctx, self.year, it.name)
            self.tr.insert("", "end", values=(it.name, it.unit or "-", num(it.qty), num(it.base_price), "-" if p is None else num(p)),
                           tags=("alt",) if n % 2 else ())
        self.tr.pack(fill="x")
        if not items:
            tk.Label(b, text="The basket is empty. Add the items a typical household buys.", bg=th["card"], fg=th["muted"],
                     font=font(9)).pack(anchor="w", pady=4)
        row2 = tk.Frame(b, bg=th["card"])
        row2.pack(fill="x", pady=(8, 0))
        Btn(row2, "Add item", self.add, th, "primary").pack(side="left")
        Btn(row2, "Set price for %d" % self.year, self.price, th, "primary").pack(side="left", padx=6)
        Btn(row2, "Edit Q0 / P0", self.edit, th, "soft").pack(side="left")
        Btn(row2, "Delete item", self.delete, th, "soft").pack(side="left", padx=6)

    def set_base(self):
        x = parse_number(self.base_var.get())
        if self.guard(lambda: ops.custom_set_base_year(self.ctx, int(x) if x is not None and x == int(x) else None)):
            self.say("Base year saved.")

    def add(self):
        out = form_dialog(self.app, "Add basket item", "Q0 = quantity a household buys in the base year, P0 = its base-year price.",
                          [("Item name", "", None), ("Unit (kg, litre, ...)", "", None), ("Base quantity Q0", "", None),
                           ("Base price P0", "", None)])
        if out is None:
            return
        if self.guard(lambda: ops.custom_add_item(self.ctx, out[0], out[1], parse_number(out[2]), parse_number(out[3]))):
            self.say("Item added.")
            self.render()

    def _pos(self):
        pos = self.selected(self.tr)
        if pos is None:
            message(self.app, "Choose a row", "Click an item in the table first.", "warn")
        return pos

    def edit(self):
        pos = self._pos()
        if pos is None:
            return
        it = self.app.store.basket.get(pos)
        out = form_dialog(self.app, "Edit " + it.name, "", [("Base quantity Q0", "%g" % it.qty, None),
                                                              ("Base price P0", "%g" % it.base_price, None)])
        if out is not None and self.guard(lambda: ops.custom_set_item(self.ctx, pos, parse_number(out[0]), parse_number(out[1]))):
            self.say("Updated.")
            self.render()

    def delete(self):
        pos = self._pos()
        if pos is not None and yes_no(self.app, "Delete item", "Delete the selected item from the basket?"):
            ops.custom_delete_item(self.ctx, pos)
            self.say("Item deleted.")
            self.render()

    def price(self):
        pos = self._pos()
        if pos is None:
            return
        it = self.app.store.basket.get(pos)
        cur = ops.custom_get_price(self.ctx, self.year, it.name)
        out = form_dialog(self.app, "Price of %s in %d" % (it.name, self.year), "", [("Price per %s" % (it.unit or "unit"),
                                                                                       "" if cur is None else "%g" % cur, None)])
        if out is not None and self.guard(lambda: ops.custom_set_price(self.ctx, self.year, it.name, parse_number(out[0]))):
            self.say("Price saved.")
            self.render()
