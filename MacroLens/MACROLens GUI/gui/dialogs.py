"""dialogs.py - every question window: message, Yes/No, choice, number, the parameter form of an action,
and TkUI, the object that lets the backend ask these questions."""
import tkinter as tk
from tkinter import ttk, filedialog

from macronex import actions as A
from macronex.context import UI, Ctx
from macronex.result import Cancelled
from macronex.util import parse_number
from macronex.models import YEAR_MIN, YEAR_MAX

from .widgets import Btn, font, grab


class Dialog:
    """A modal window: it blocks until it is closed and then returns self.result."""

    def __init__(self, app, title, width=None):
        self.app, self.th = app, app.th
        self.result = None
        self.win = tk.Toplevel(app.root)
        self.win.title(title)
        self.win.configure(bg=self.th["card"])
        self.win.transient(app.root)
        self.win.resizable(False, False)
        self.win.protocol("WM_DELETE_WINDOW", self.cancel)
        self.win.bind("<Escape>", lambda e: self.cancel())
        self.body = tk.Frame(self.win, bg=self.th["card"], padx=24, pady=20)
        self.body.pack(fill="both", expand=True)
        self.width = width

    def title_label(self, text, size=14):
        tk.Label(self.body, text=text, bg=self.th["card"], fg=self.th["head"], font=font(size, "bold", head=True),
                 anchor="w", justify="left", wraplength=(self.width or 460) - 50).pack(fill="x", pady=(0, 8))

    def text_label(self, text, muted=False):
        tk.Label(self.body, text=text, bg=self.th["card"], fg=self.th["muted"] if muted else self.th["text"],
                 font=font(10), anchor="w", justify="left", wraplength=(self.width or 460) - 50).pack(fill="x", pady=(0, 6))

    def buttons(self, items):
        """items: list of (text, command, kind). Placed on the right."""
        row = tk.Frame(self.body, bg=self.th["card"])
        row.pack(fill="x", pady=(14, 0))
        for text, cmd, kind in reversed(items):
            Btn(row, text, cmd, self.th, kind).pack(side="right", padx=(8, 0))
        return row

    def show(self):
        self.win.update_idletasks()
        root = self.app.root
        w, h = self.win.winfo_reqwidth(), self.win.winfo_reqheight()
        if self.width:
            w = max(w, self.width)
        x = root.winfo_rootx() + max(0, (root.winfo_width() - w) // 2)
        y = root.winfo_rooty() + max(0, (root.winfo_height() - h) // 3)
        self.win.geometry("%dx%d+%d+%d" % (w, h, x, y))
        grab(self.win)
        self.win.focus_set()
        self.win.wait_window(self.win)
        return self.result

    def close(self, result=None):
        self.result = result
        try:
            self.win.grab_release()
        except tk.TclError:
            pass
        self.win.destroy()

    def cancel(self):
        self.close(None)


# ------------------------------------------------------------------------------------------- simple dialogs
def message(app, title, text, kind="info"):
    d = Dialog(app, title, 480)
    colour = {"info": d.th["head"], "error": d.th["bad"], "warn": d.th["warn"]}[kind]
    tk.Label(d.body, text=title, bg=d.th["card"], fg=colour, font=font(14, bold=True), anchor="w").pack(fill="x", pady=(0, 8))
    d.text_label(text)
    d.buttons([("OK", d.close, "primary")])
    d.win.bind("<Return>", lambda e: d.close())
    d.show()


def yes_no(app, title, text, yes="Yes", no="No"):
    d = Dialog(app, title, 480)
    d.title_label(title)
    d.text_label(text)
    d.buttons([(no, lambda: d.close(False), "soft"), (yes, lambda: d.close(True), "primary")])
    d.win.bind("<Return>", lambda e: d.close(True))
    return bool(d.show())


def choose(app, title, text, options):
    """Returns the index chosen, or None."""
    d = Dialog(app, title, 520)
    d.title_label(title)
    d.text_label(text)
    for i, o in enumerate(options):
        Btn(d.body, o, (lambda i=i: d.close(i)), d.th, "soft").pack(fill="x", pady=3)
    d.buttons([("Cancel", d.cancel, "ghost")])
    return d.show()


def ask_number_dialog(app, title, prompt, lo, hi, lo_inclusive=True, default=None):
    d = Dialog(app, title, 460)
    d.title_label(title)
    d.text_label(prompt)
    var = tk.StringVar(value="" if default is None else str(default))
    ent = tk.Entry(d.body, textvariable=var, font=font(12), bg=d.th["bg"], fg=d.th["text"],
                   insertbackground=d.th["text"], relief="flat", highlightthickness=1,
                   highlightbackground=d.th["border"], highlightcolor=d.th["accent"])
    ent.pack(fill="x", ipady=6)
    err = tk.Label(d.body, text="", bg=d.th["card"], fg=d.th["bad"], font=font(9), anchor="w", wraplength=420,
                   justify="left")
    err.pack(fill="x", pady=(6, 0))

    def ok():
        v = parse_number(var.get())
        if v is None:
            err.configure(text="Please type a number.")
            return
        low_ok = v >= lo if lo_inclusive else v > lo
        if not low_ok or v > hi:
            err.configure(text="The value must be %s %s and at most %s." % ("at least" if lo_inclusive else "greater than",
                                                                         lo, hi))
            return
        d.close(v)
    d.buttons([("Cancel", d.cancel, "soft"), ("OK", ok, "primary")])
    d.win.bind("<Return>", lambda e: ok())
    ent.focus_set()
    return d.show()


# ------------------------------------------------------------------------------------------- the parameter form
class ParamDialog(Dialog):
    def __init__(self, app, action):
        Dialog.__init__(self, app, action.title, 560)
        self.action = action
        self.ctx = Ctx(app.store)
        self.values = A.default_values(action, app.store)
        self.vars, self.rows, self.widgets = {}, {}, {}
        th = self.th
        self.title_label(action.title, 16)
        if action.desc:
            self.text_label(action.desc, muted=True)
        if action.help:
            box = tk.Frame(self.body, bg=th["tile"], padx=12, pady=10)
            box.pack(fill="x", pady=(2, 10))
            tk.Label(box, text="How to use this", bg=th["tile"], fg=th["head"], font=font(10, bold=True),
                     anchor="w").pack(fill="x")
            tk.Label(box, text=action.help, bg=th["tile"], fg=th["text"], font=font(9), anchor="w", justify="left",
                     wraplength=500).pack(fill="x", pady=(3, 0))
        self.form = tk.Frame(self.body, bg=th["card"])
        self.form.pack(fill="x")
        self.form.columnconfigure(1, weight=1)
        for i, p in enumerate(action.params):
            self._make_row(i, p)
        self.err = tk.Label(self.body, text="", bg=th["card"], fg=th["bad"], font=font(9), anchor="w", justify="left",
                            wraplength=500)
        self.err.pack(fill="x", pady=(8, 0))
        self.buttons([("Cancel", self.cancel, "soft"), ("Run", self.submit, "primary")])
        self.win.bind("<Return>", lambda e: self.submit())
        self.refresh()

    # ---- building
    def _make_row(self, i, p):
        th = self.th
        lab = tk.Label(self.form, text=p.label, bg=th["card"], fg=th["text"], font=font(10), anchor="w")
        lab.grid(row=i, column=0, sticky="w", padx=(0, 14), pady=5)
        d = self.values.get(p.key)
        var = tk.StringVar()
        if p.kind == "choice":
            opts = A.choice_options(p, self.ctx)
            w = ttk.Combobox(self.form, textvariable=var, values=opts, state="readonly", font=font(10), width=34)
            var.set(opts[d] if opts and d is not None and d < len(opts) else "")
            w.bind("<<ComboboxSelected>>", lambda e: self.refresh())
        elif p.kind == "bool":
            w = ttk.Combobox(self.form, textvariable=var, values=["No", "Yes"], state="readonly", font=font(10), width=34)
            var.set("Yes" if d else "No")
            w.bind("<<ComboboxSelected>>", lambda e: self.refresh())
        elif p.kind == "year":
            ys = [str(y) for y in self.app.store.years()]
            opts = (["All years"] if p.all_label else []) + ys
            w = ttk.Combobox(self.form, textvariable=var, values=opts, font=font(10), width=34)
            var.set(p.all_label if (d == 0 and p.all_label) else ("" if d is None else str(d)))
            w.bind("<<ComboboxSelected>>", lambda e: self.refresh())
            w.bind("<KeyRelease>", lambda e: self.refresh())
        else:
            w = tk.Entry(self.form, textvariable=var, font=font(11), bg=th["bg"], fg=th["text"], insertbackground=th["text"],
                         relief="flat", highlightthickness=1, highlightbackground=th["border"],
                         highlightcolor=th["accent"], width=36)
            var.set("" if d is None else (("%g" % d) if p.kind in ("number", "int") else str(d)))
            w.bind("<KeyRelease>", lambda e: self.refresh())
        w.grid(row=i, column=1, sticky="ew", pady=5, ipady=3)
        extra = None
        if p.kind == "file":
            extra = Btn(self.form, "Browse...", lambda p=p: self._browse(p), th, "soft")
            extra.grid(row=i, column=2, padx=(8, 0))
        hint = None
        if p.hint:
            hint = tk.Label(self.form, text=p.hint, bg=th["card"], fg=th["muted"], font=font(8), anchor="w")
            hint.grid(row=i + 100, column=1, sticky="w")
        self.vars[p.key] = var
        self.widgets[p.key] = [x for x in (lab, w, extra, hint) if x is not None]

    def _browse(self, p):
        path = filedialog.askopenfilename(parent=self.win, title="Choose a CSV file",
                                          filetypes=[("CSV files", "*.csv"), ("All files", "*.*")])
        if path:
            self.vars[p.key].set(path)

    # ---- reading
    def collect(self):
        """(values, error). Numbers that cannot be read become None (and give an error on submit)."""
        v = A.Values()
        for p in self.action.params:
            raw = self.vars[p.key].get().strip()
            if p.kind == "choice":
                opts = A.choice_options(p, self.ctx)
                v[p.key] = opts.index(raw) if raw in opts else None
            elif p.kind == "bool":
                v[p.key] = raw == "Yes"
            elif p.kind == "year":
                v[p.key] = 0 if (p.all_label and raw == p.all_label) else _int(raw)
            elif p.kind == "int":
                v[p.key] = _int(raw)
            elif p.kind == "number":
                v[p.key] = parse_number(raw)
            else:
                v[p.key] = raw
        return v

    def _shown(self, p, v):
        try:
            return A.visible(p, v)
        except TypeError:
            return True

    def refresh(self):
        v = self.collect()
        for i, p in enumerate(self.action.params):
            show = self._shown(p, v)
            for w in self.widgets[p.key]:
                if show:
                    w.grid()
                else:
                    w.grid_remove()
        self.err.configure(text="")

    def submit(self):
        v = self.collect()
        shown = A.Values({k: x for k, x in v.items()})
        hidden = [p.key for p in self.action.params if not self._shown(p, v)]
        for k in hidden:
            shown[k] = self.values.get(k)
        err = A.validate(self.action, shown)
        if err:
            self.err.configure(text=err)
            return
        self.close(shown)


def _int(raw):
    x = parse_number(raw)
    return int(x) if x is not None and x == int(x) else None


def ask_params(app, action):
    return ParamDialog(app, action).show()


# ------------------------------------------------------------------------------------------- the backend's UI
class TkUI(UI):
    """Lets the backend ask questions (missing data, choices) and open the entry windows."""

    def __init__(self, app):
        self.app = app

    def ask_number(self, prompt, lo, hi, lo_inclusive=True, title="Enter a value", default=None):
        v = ask_number_dialog(self.app, title, prompt, lo, hi, lo_inclusive, default)
        if v is None:
            raise Cancelled()
        return v

    def ask_yes(self, prompt, title="Please confirm"):
        return yes_no(self.app, title, prompt)

    def ask_choice(self, prompt, options, title="Choose"):
        i = choose(self.app, title, prompt, options)
        if i is None:
            raise Cancelled()
        return i

    def info(self, text, title="Information"):
        message(self.app, title, text)

    def gdp_entry(self, mode, year):
        from .entry_windows import GdpEntryWindow
        GdpEntryWindow(self.app, mode, year).show()

    def cpi_entry(self, year, kind):
        from .entry_windows import PbsWindow, CustomBasketWindow
        (PbsWindow if kind == "pbs" else CustomBasketWindow)(self.app, year).show()
