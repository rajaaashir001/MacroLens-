"""app.py - the main window, in the original MacroLens design: split login, sidebar, top bar, dashboard cards,
numbered option cards and a Results panel. Every card calls App.run(action), which uses the Python backend directly:
    question form -> backend -> 'Save to file?' Yes/No -> result screen with an OK button."""
import os
import time
import traceback
import tkinter as tk

from macronex import actions as A
from macronex import guides, reports
from macronex.context import Ctx
from macronex.models import F_GOVREV
from macronex.result import Notice, Cancelled
from macronex.store import DataStore
from macronex.util import num, money

from .design import (Tile, RoundPanel, NavItem, TrendChart, draw_icon, draw_logo, spaced_text, app_icon_pixels)
from .dialogs import TkUI, ask_params, message, yes_no
from .result_window import ResultWindow
from .themes import THEMES, DEFAULT_THEME, mix
from .widgets import Btn, ScrollFrame, font, style_ttk, UI, px, ZOOM

PREFS = "gui_prefs.txt"
SIDE_W = 232


class App:
    def __init__(self, root, data_dir=None):
        self.root = root
        try:
            f = min(max(root.winfo_fpixels("1i") / 96.0, 1.0), 1.25)
            root.tk.call("tk", "scaling", 96.0 / 72.0 * f)       # text size follows the same zoom as the layout
        except Exception:
            f = 1.0
        UI["f"] = f
        self.data_dir = data_dir or os.path.join(os.getcwd(), "data")
        self.store = DataStore(self.data_dir)
        self.store.load()
        self.prefs = self._read_prefs()
        self.theme_name = self.prefs.get("theme", DEFAULT_THEME)
        if self.theme_name not in THEMES:
            self.theme_name = DEFAULT_THEME
        self.user = ""
        self.typed_name = self.prefs.get("user", "")
        self.page = ("dash",)
        self.shown = ""              # text of the last result, shown in the Results panel
        self.dash_year = None        # year chosen in the dashboard filter (None = the latest year)
        self.nav_items = []
        root.title("MacroLens - Pakistan Macroeconomic Analysis & Intelligence Portal")
        root.geometry("1280x800")
        root.minsize(1040, 680)
        root.protocol("WM_DELETE_WINDOW", self.quit)
        self.set_icon()
        self.build_login()

    # ------------------------------------------------------------------ settings
    @property
    def th(self):
        return THEMES[self.theme_name]

    def set_icon(self):
        try:
            th = THEMES[DEFAULT_THEME]
            img = tk.PhotoImage(width=32, height=32)
            rows = app_icon_pixels(32, th["logo_hi"], th["logo_lo"], th["primary"])
            img.put(" ".join("{" + " ".join(r) + "}" for r in rows), to=(0, 0))
            self.root.iconphoto(True, img)
            self._icon = img
        except Exception:
            pass

    def _read_prefs(self):
        out = {}
        try:
            with open(os.path.join(self.data_dir, PREFS), encoding="utf-8") as f:
                for line in f:
                    if "=" in line:
                        k, v = line.rstrip("\n").split("=", 1)
                        out[k.strip()] = v.strip()
        except OSError:
            pass
        return out

    def _write_prefs(self):
        try:
            os.makedirs(self.data_dir, exist_ok=True)
            with open(os.path.join(self.data_dir, PREFS), "w", encoding="utf-8") as f:
                for k, v in self.prefs.items():
                    f.write("%s=%s\n" % (k, v))
        except OSError:
            pass

    def clear_root(self):
        for w in self.root.winfo_children():
            w.destroy()
        self.root.configure(bg=self.th["bg"])
        self.root.columnconfigure(0, weight=0, minsize=0, uniform="")
        self.root.columnconfigure(1, weight=0, minsize=0, uniform="")
        self.nav_items = []
        style_ttk(self.root, self.th)

    def set_theme(self, name):
        """Theme changes affect colours only: the same screen is simply drawn again."""
        self.theme_name = name
        self.prefs["theme"] = name
        self._write_prefs()
        if self.user:
            self.build_shell()
            self.show_page(self.page)
        else:
            self.build_login()

    # ------------------------------------------------------------------ login
    def build_login(self):
        self.user = ""
        self.clear_root()
        th = self.th
        self.root.columnconfigure(0, weight=1, uniform="half")
        self.root.columnconfigure(1, weight=1, uniform="half")
        self.root.rowconfigure(0, weight=1)
        left = tk.Canvas(self.root, bg=th["side"], highlightthickness=0, bd=0)
        left.grid(row=0, column=0, sticky="nsew")
        left.bind("<Configure>", lambda e: self.draw_login_left(left))
        right = tk.Frame(self.root, bg=th["bg"])
        right.grid(row=0, column=1, sticky="nsew")
        box = tk.Frame(right, bg=th["bg"], width=400)
        box.place(relx=0.5, rely=0.5, anchor="center")
        tk.Label(box, text="Welcome to MacroLens", font=font(26, "bold", head=True), bg=th["bg"], fg=th["head"]).pack()
        tk.Label(box, text="Enter your name to continue", font=font(13), bg=th["bg"], fg=th["text"]).pack(pady=(6, 26))
        field = tk.Frame(box, bg=th["card"], highlightthickness=1, highlightbackground=th["border"], highlightcolor=th["accent"])
        field.pack(fill="x")
        ic = tk.Canvas(field, width=44, height=44, bg=th["card"], highlightthickness=0, bd=0)
        ic.pack(side="left")
        draw_icon(ic, "user", 24, 20, 9, th["muted"], th["card"])
        self.name_var = tk.StringVar(value=self.typed_name)
        entry = tk.Entry(field, textvariable=self.name_var, font=font(13), bg=th["card"], fg=th["text"],
                         insertbackground=th["text"], relief="flat", bd=0, highlightthickness=0)
        entry.pack(side="left", fill="x", expand=True, ipady=10, padx=(0, 10))
        entry.focus_set()
        entry.bind("<Return>", lambda e: self.on_continue())
        self.login_msg = tk.Label(box, text="", font=font(10), bg=th["bg"], fg=th["error"], anchor="w")
        self.login_msg.pack(fill="x", pady=(6, 6))
        Btn(box, "Continue   \u2192", self.on_continue, th, "primary", width=400, height=48, size=13).pack(fill="x")
        line = tk.Canvas(box, width=400, height=50, bg=th["bg"], highlightthickness=0, bd=0)
        line.pack(fill="x", pady=(26, 0))
        line.create_line(0, 25, 140, 25, fill=th["border"])
        line.create_line(260, 25, 400, 25, fill=th["border"])
        line.create_text(200, 25, text="Choose Theme", font=font(11), fill=th["text"])
        dots = tk.Canvas(box, width=400, height=48, bg=th["bg"], highlightthickness=0, bd=0)
        dots.pack()
        self.theme_label = tk.Label(box, text=self.theme_name, font=font(10), bg=th["bg"], fg=th["muted"])
        for i, (name, t) in enumerate(THEMES.items()):
            cx = 200 + (i - 2.5) * 50
            if name == self.theme_name:
                dots.create_oval(cx - 19, 5, cx + 19, 43, outline=th["text"], width=2)
            tag = "dot%d" % i
            dots.create_oval(cx - 15, 9, cx + 15, 39, fill=t["dot"], outline=t["dot"], tags=(tag,))
            dots.tag_bind(tag, "<Button-1>", lambda e, n=name: self.pick_theme(n))
            dots.tag_bind(tag, "<Enter>", lambda e, n=name: self.theme_label.configure(text=n))
            dots.tag_bind(tag, "<Leave>", lambda e: self.theme_label.configure(text=self.theme_name))
        self.theme_label.pack(pady=(2, 0))
        tk.Label(box, text="No password needed.", font=font(9), bg=th["bg"], fg=th["muted"]).pack(pady=(18, 0))
        # Exit (top-right corner of the login screen) closes the whole program. Logout inside the dashboard returns here.
        Btn(right, "Exit", self.quit, th, "primary", width=96, height=40, size=11).place(relx=1.0, x=-26, y=22, anchor="ne")

    def draw_login_left(self, c):
        import math
        th = self.th
        w, h = c.winfo_width(), c.winfo_height()
        if w < 50:
            return
        c.delete("all")
        for layer, colour, base, amp in ((0, th["wave2"], 0.80, 0.045), (1, th["wave1"], 0.87, 0.04)):
            pts = [0, h]
            for i in range(0, 41):
                x = w * i / 40.0
                y = h * base + math.sin(i / 40.0 * 2 * math.pi * 0.9 + layer * 1.6) * h * amp
                pts.extend([x, y])
            pts.extend([w, h])
            c.create_polygon(pts, fill=colour, outline=colour, smooth=True)
        cx = w / 2.0
        top = h * 0.5 - 175
        draw_logo(c, cx - 45, top, 90, th["logo_hi"], th["logo_lo"])
        spaced_text(c, cx, top + 135, "MACROLENS", font(38, "bold", head=True), th["bg"], 4)
        c.create_line(cx - 140, top + 175, cx + 140, top + 175, fill=mix(th["side"], "#FFFFFF", 0.3))
        c.create_text(cx, top + 210, text="Pakistan Macroeconomic Analysis & Intelligence Portal", font=font(15, "italic", head=True),
                      fill=th["side_mute"], width=w - 60, justify="center")
        c.create_text(cx, top + 262, text="Economic data, analysis and insight in one place", font=font(11),
                      fill=th["side_mute"], width=w - 60, justify="center")

    def pick_theme(self, name):
        self.typed_name = self.name_var.get().strip()
        self.set_theme(name)

    def on_continue(self):
        name = self.name_var.get().strip()
        if not name:
            self.login_msg.configure(text="Please type your name to continue.")
            return
        self.enter(name)

    def enter(self, name):
        self.user = name
        self.typed_name = name
        self.prefs["user"] = name
        self._write_prefs()
        self.page = ("dash",)
        self.shown = ""
        self.build_shell()
        self.show_page(self.page)
        if self.store.load_warnings:
            message(self, "Data file notice", "\n".join(self.store.load_warnings[:6]), "warn")

    def logout(self):
        """Logout from the dashboard: back to the login screen (the program keeps running). Exit there closes it."""
        self.dash_year = None
        self.build_login()

    def quit(self):
        """Close the program: save any unsaved data, then end the window (the program finishes)."""
        if self.store.dirty:
            self.store.save()
        self.root.destroy()

    # ------------------------------------------------------------------ shell: sidebar + top bar + page host
    def build_shell(self):
        self.clear_root()
        th = self.th
        sw = px(SIDE_W)
        self.root.columnconfigure(0, weight=0, minsize=sw)
        self.root.columnconfigure(1, weight=1)
        self.root.rowconfigure(0, weight=1)
        side = tk.Frame(self.root, bg=th["side"], width=sw)
        side.grid(row=0, column=0, sticky="nsew")
        side.pack_propagate(False)
        brand = tk.Canvas(side, width=sw, height=px(170), bg=th["side"], highlightthickness=0, bd=0)
        brand.pack(fill="x")
        draw_logo(brand, sw / 2.0 - px(24), px(20), px(48), th["logo_hi"], th["logo_lo"])
        spaced_text(brand, sw / 2.0, px(98), "MACROLENS", font(17, "bold", head=True), th["bg"], 2)
        brand.create_text(sw / 2.0, px(130), text="Pakistan Economic Portal", font=font(8), fill=th["side_mute"])
        brand.create_line(px(28), px(156), sw - px(28), px(156), fill=mix(th["side"], "#FFFFFF", 0.22))
        tk.Frame(side, bg=th["side"], height=14).pack(fill="x")
        self.nav_items = []
        entries = [("dash", "Dashboard", "home")] + [(m.key, m.title, m.icon) for m in A.MODULES]
        for key, label, icon in entries:
            item = NavItem(side, th, label, icon, lambda k=key: self.go(k))
            item.pack(fill="x", padx=12, pady=2)
            self.nav_items.append((key, item))
        foot = tk.Frame(side, bg=th["side"])
        foot.pack(side="bottom", fill="x", pady=(0, 14))
        tk.Frame(foot, bg=mix(th["side"], "#FFFFFF", 0.22), height=1).pack(fill="x", padx=28, pady=(0, 10))
        NavItem(foot, th, "Logout", "power", self.logout, center=True).pack(fill="x", padx=12)
        right = tk.Frame(self.root, bg=th["bg"])
        right.grid(row=0, column=1, sticky="nsew")
        right.rowconfigure(1, weight=1)
        right.columnconfigure(0, weight=1)
        self.build_topbar(right)
        self.host = tk.Frame(right, bg=th["bg"])
        self.host.grid(row=1, column=0, sticky="nsew")
        self.guide_cmd = self.app_guide
        strip = tk.Frame(self.host, bg=th["bg"])          # never zoomed: zoom buttons + User Guide, just below the top bar
        strip.pack(fill="x", padx=24, pady=(10, 0))
        Btn(strip, "User Guide", lambda: self.guide_cmd(), th, "primary", width=124, height=36).pack(side="right")
        Btn(strip, "Run Analysis", lambda: self.run(A.ANALYSIS_ACTION), th, "primary", width=132, height=36).pack(side="right", padx=(0, 10))
        Btn(strip, "History", self.show_history, th, "soft", width=104, height=36).pack(side="right", padx=(0, 10))
        pill = tk.Frame(strip, bg=th["card"], highlightthickness=1, highlightbackground=th["border"], bd=0)
        pill.pack(side="left")

        def tool(text, cmd, width, size=11, bold=False):
            lab = tk.Label(pill, text=text, width=width, font=font(size, "bold" if bold else None, z=1.0), bg=th["card"],
                           fg=th["text"], cursor="hand2", pady=5)
            lab.bind("<Button-1>", lambda e: cmd())
            lab.bind("<Enter>", lambda e: lab.configure(bg=th["tile"]))
            lab.bind("<Leave>", lambda e: lab.configure(bg=th["card"]))
            lab.pack(side="left")
            return lab
        tk.Label(pill, text="Zoom", font=font(10, z=1.0), bg=th["card"], fg=th["muted"], padx=10).pack(side="left")
        self.zoom_label = tk.Label(pill, text="%d%%" % round(ZOOM["z"] * 100), width=5, font=font(10, "bold", z=1.0),
                                   bg=th["card"], fg=th["text"])
        self.zoom_label.pack(side="left")
        tool("\u2212", lambda: self.zoom_by(-1), 3, 13)
        tool("+", lambda: self.zoom_by(1), 3, 13)
        tool("Reset", lambda: self.zoom_by(0, reset=True), 6, 10)
        self.content = tk.Frame(self.host, bg=th["bg"])
        self.content.pack(fill="both", expand=True)

    def build_topbar(self, parent):
        th = self.th
        top = tk.Frame(parent, bg=th["top"], height=72)
        top.grid(row=0, column=0, sticky="ew")
        top.pack_propagate(False)
        cal = tk.Canvas(top, width=34, height=72, bg=th["top"], highlightthickness=0, bd=0)
        cal.pack(side="left", padx=(20, 0))
        draw_icon(cal, "calendar", 17, 36, 9, th["side_text"], th["top"])
        tk.Label(top, text=time.strftime("%A, %B %d, %Y"), font=font(11), bg=th["top"], fg=th["side_text"]).pack(side="left", padx=(6, 0))
        prof = tk.Frame(top, bg=th["top"], cursor="hand2")
        prof.pack(side="right", padx=(0, 18))
        face = tk.Canvas(prof, width=40, height=40, bg=th["top"], highlightthickness=0, bd=0)
        face.pack(side="left", pady=16)
        face.create_oval(2, 2, 38, 38, fill=th["top_chip"], outline=th["side_mute"])
        draw_icon(face, "user", 20, 19, 9, th["side_text"], th["top_chip"])
        welcome = tk.Label(prof, text="Welcome, %s \u25be" % self.user, font=font(10), bg=th["top"], fg=th["side_text"])
        welcome.pack(side="left", padx=(8, 0))
        menu = self.popup([("History", self.show_history), ("Save data now", self.save_now), ("User Guide", self.app_guide),
                           ("Switch user", self.logout), ("Logout", self.logout)])
        for w in (prof, face, welcome):
            w.bind("<Button-1>", lambda e, m=menu, p=prof: self.drop(m, p))
        tk.Frame(top, bg=th["side_mute"], width=1).pack(side="right", fill="y", pady=14, padx=(12, 12))
        chip = tk.Label(top, text="%s  \u25be" % self.theme_name, font=font(10), bg=th["top_chip"], fg=th["side_text"],
                        padx=14, pady=8, cursor="hand2")
        chip.pack(side="right")
        tmenu = self.popup([(n, lambda n=n: self.set_theme(n)) for n in THEMES])
        chip.bind("<Button-1>", lambda e: self.drop(tmenu, chip))
        tk.Label(top, text="Theme:", font=font(10), bg=th["top"], fg=th["side_text"]).pack(side="right", padx=(0, 8))

    def popup(self, entries):
        th = self.th
        m = tk.Menu(self.root, tearoff=0, bg=th["card"], fg=th["text"], activebackground=th["accent"],
                    activeforeground=th["on_accent"], font=font(10), bd=1, relief="solid")
        for label, command in entries:
            m.add_command(label=label, command=command)
        return m

    def drop(self, menu, widget):
        menu.tk_popup(widget.winfo_rootx(), widget.winfo_rooty() + widget.winfo_height() + 2)

    # ------------------------------------------------------------------ navigation
    def go(self, key):
        self.shown = ""
        if key == "browse":
            self.show_page(("sub", "data.browse", "data"))
            return
        self.show_page(("dash",) if key == "dash" else ("module", key))

    def back(self):
        if getattr(self, "host", None) is None or not self.user:
            return
        self.shown = ""
        if self.page[0] == "sub":
            self.show_page(("module", self.page[2]))
        elif self.page[0] == "module":
            self.show_page(("dash",))

    def show_page(self, page):
        self.page = page
        key = "dash" if page[0] == "dash" else (page[1] if page[0] == "module" else page[2])
        for k, item in self.nav_items:
            item.set_active(k == key)
        for w in self.content.winfo_children():
            w.destroy()
        scroll = ScrollFrame(self.content, self.th["bg"])
        scroll.pack(fill="both", expand=True)
        pad = tk.Frame(scroll.body, bg=self.th["bg"])
        pad.pack(fill="both", expand=True, padx=30, pady=(14, 30))
        ZOOM["on"] = True                      # only what is built here follows the page zoom
        try:
            if page[0] == "dash":
                self.guide_cmd = self.app_guide
                self.draw_dashboard(pad)
            elif page[0] == "module":
                m = A.module_by_key(page[1])
                self.guide_cmd = lambda k=m.guide: self.show_guide(k)
                self.draw_menu(pad, m.title, m.tagline, m.actions, m.guide, crumb=["Dashboard", m.title], module_key=m.key)
            else:
                parent = A.REGISTRY[page[1]]
                m = A.module_by_key(page[2])
                self.guide_cmd = lambda k=parent.guide: self.show_guide(k)
                self.draw_menu(pad, parent.title, "Choose an operation.", parent.children, parent.guide,
                               crumb=["Dashboard", m.title, parent.title], module_key=m.key)
        finally:
            ZOOM["on"] = False
        # Paint the dashboard graph before the next screen refresh. Without this the graph canvas stays empty until a later
        # resize event arrives, which showed as a blink every time the zoom buttons rebuilt the page.
        scroll.sync()
        self.paint_charts(scroll)

    def paint_charts(self, widget):
        if isinstance(widget, TrendChart):
            widget.draw()
        for child in widget.winfo_children():
            self.paint_charts(child)

    ZOOM_STEPS = (0.8, 0.9, 1.0, 1.1, 1.25, 1.4)

    def zoom_by(self, step, reset=False):
        if reset:
            ZOOM["z"] = 1.0
            self.zoom_label.configure(text="100%")
            self.show_page(self.page)
            return
        i = min(range(len(self.ZOOM_STEPS)), key=lambda k: abs(self.ZOOM_STEPS[k] - ZOOM["z"]))
        i = max(0, min(len(self.ZOOM_STEPS) - 1, i + step))
        ZOOM["z"] = self.ZOOM_STEPS[i]
        self.zoom_label.configure(text="%d%%" % round(ZOOM["z"] * 100))
        self.show_page(self.page)

    def heading(self, parent, title, subtitle, back=False, guide=None):
        th = self.th
        row = tk.Frame(parent, bg=th["bg"])
        row.pack(fill="x")
        if back:
            Btn(row, "\u2190  Back", self.back, th, "soft", width=104, height=38).pack(side="left", padx=(0, 18))
        col = tk.Frame(row, bg=th["bg"])
        col.pack(side="left", fill="x", expand=True)
        tk.Label(col, text=title, font=font(24, "bold", head=True), bg=th["bg"], fg=th["head"], anchor="w").pack(fill="x")
        tk.Label(col, text=subtitle, font=font(12), bg=th["bg"], fg=th["text"], anchor="w").pack(fill="x", pady=(2, 0))

    # ------------------------------------------------------------------ module page (numbered option cards + Results)
    def draw_menu(self, page, title, tagline, actions, guide_key, crumb, module_key):
        th = self.th
        tk.Label(page, text="  \u203a  ".join(crumb), font=font(10), bg=th["bg"], fg=th["muted"], anchor="w").pack(fill="x", pady=(0, 6))
        self.heading(page, title, tagline, back=True, guide=guide_key)
        grid = tk.Frame(page, bg=th["bg"])
        grid.pack(fill="x", pady=(22, 0))
        cols = 3
        for c in range(cols):
            grid.columnconfigure(c, weight=1, uniform="opt")
        for i, a in enumerate(actions):
            Tile(grid, th, "option", a.title, badge=str(i + 1), command=lambda a=a: self.open_action(a, module_key),
                 height=84).grid(row=i // cols, column=i % cols, sticky="ew", padx=6, pady=6)
        panel = RoundPanel(page, th)
        panel.pack(fill="x", pady=(18, 0))
        head = tk.Frame(panel.body, bg=th["card"])
        head.pack(fill="x", pady=(0, 8))
        tk.Label(head, text="Results", font=font(13, "bold"), bg=th["card"], fg=th["text"]).pack(side="left")
        if self.shown:
            lines = self.shown.count("\n") + 1
            wrap = tk.Frame(panel.body, bg=th["card"])
            wrap.pack(fill="x")
            out = tk.Text(wrap, wrap="none", font=font(10, mono=True), bg=th["tile"], fg=th["text"], relief="flat", bd=0,
                          padx=14, pady=10, height=min(max(lines, 6), 26), highlightthickness=1,
                          highlightbackground=th["border"], insertbackground=th["text"])
            ys = tk.Scrollbar(wrap, orient="vertical", command=out.yview)
            xs = tk.Scrollbar(wrap, orient="horizontal", command=out.xview)
            out.configure(yscrollcommand=ys.set, xscrollcommand=xs.set)
            ys.pack(side="right", fill="y")
            xs.pack(side="bottom", fill="x")
            out.pack(side="left", fill="x", expand=True)
            out.insert("1.0", self.shown)
            out.configure(state="disabled")
        else:
            tk.Label(panel.body, text="Choose an operation above. Its results appear on a result screen and are kept here.",
                     font=font(11), bg=th["card"], fg=th["muted"]).pack(anchor="w", pady=(2, 4))

    def open_action(self, a, module_key):
        if a.children:
            self.shown = ""
            self.show_page(("sub", a.id, module_key))
        else:
            self.run(a)

    # ------------------------------------------------------------------ dashboard
    def summary_rows(self):
        c = Ctx(self.store).calc
        rows = []
        for y in self.store.years():
            g, kind = c.gdp_growth(y, 1)[0], "real"
            if g is None:
                g, kind = c.gdp_growth(y, 0)[0], "nominal"
            infl = c.cpi_inflation(y)[0]
            if infl is None:
                infl = c.deflator_inflation(y)[0]
            sv, _ = c.national_saving(y)
            r = self.store.find(y)
            rows.append({"year": y, "growth": g, "kind": kind, "infl": infl, "saving": sv.rate if sv else None,
                         "rev": r.f[F_GOVREV].v if r.f[F_GOVREV].has else None,
                         "nom": c.nominal_gdp(y)[0], "real": c.real_gdp(y)[0]})
        return rows

    def draw_dashboard(self, page):
        th = self.th
        self.heading(page, "Welcome, %s!" % self.user, "Explore Pakistan's economic data and insights.")
        rows = self.summary_rows()
        years = [r["year"] for r in rows]
        if self.dash_year not in years:
            self.dash_year = None                       # the chosen year was deleted: back to the latest data
        chosen = self.dash_year
        by_year = dict((r["year"], r) for r in rows)
        self.year_filter_bar(page, years)

        def latest(key):
            if chosen is not None:                      # the year filter: show exactly that year
                return by_year.get(chosen)
            for r in reversed(rows):
                if r[key] is not None:
                    return r
            return None
        cards = tk.Frame(page, bg=th["bg"])
        cards.pack(fill="x", pady=(22, 0))
        spec = [("GDP Growth", "bars", "growth", "%", "#2E7D5B"), ("Inflation Rate", "percent", "infl", "%", "#2B4C8C"),
                ("Savings Rate", "coin", "saving", "%", "#C9972B"), ("Govt. Revenue", "bank", "rev", "", "#6B5B95")]
        for i, (title, icon, key, unit, tint) in enumerate(spec):
            cards.columnconfigure(i, weight=1, uniform="stat")
            r = latest(key)
            if r is None or r[key] is None:
                value = None
                if not rows:
                    sub = "No data yet"
                elif chosen is not None:
                    sub = "Not available for %d" % chosen
                else:
                    sub = "Not available yet"
            else:
                number = r[key]
                value = ("%s%s" % (format(number, ",.2f"), unit)) if unit else money(number)
                sub = "Year %d" % r["year"] + (" (%s)" % r["kind"] if key == "growth" else "")
            Tile(cards, th, "stat", title, icon=icon, value=value, sub=sub, height=104, tint=tint).grid(
                row=0, column=i, sticky="ew", padx=(0 if i == 0 else 7, 0 if i == 3 else 7))
        lower = tk.Frame(page, bg=th["bg"])
        lower.pack(fill="x", pady=(18, 0))
        lower.columnconfigure(0, weight=3, uniform="low")
        lower.columnconfigure(1, weight=2, uniform="low")
        chart_panel = RoundPanel(lower, th)
        chart_panel.grid(row=0, column=0, sticky="nsew", padx=(0, 9))
        TrendChart(chart_panel.body, th, rows, selected=chosen).pack(fill="x")
        quick = RoundPanel(lower, th)
        quick.grid(row=0, column=1, sticky="nsew", padx=(9, 0))
        tk.Label(quick.body, text="Quick Access", font=font(13, "bold"), bg=th["card"], fg=th["text"], anchor="w").pack(fill="x", pady=(0, 12))
        grid = tk.Frame(quick.body, bg=th["card"])
        grid.pack(fill="x")
        actions = [("Browse Tables", "db", "browse", "#2E7D5B"), ("View Reports", "doc", "reports", "#2B4C8C"),
                   ("Open DSA Lab", "flask", "dsa", "#C9972B"), ("GDP Analysis", "bars", "gdp", "#6B5B95")]
        for i, (title, icon, key, tint) in enumerate(actions):
            grid.columnconfigure(i % 2, weight=1, uniform="qa")
            Tile(grid, th, "action", title, icon=icon, command=lambda k=key: self.go(k), height=116, outer=th["card"], tint=tint).grid(
                row=i // 2, column=i % 2, sticky="ew", padx=5, pady=5)
        self.draw_year_table(page, rows)

    LATEST_TEXT = "Latest available"

    def year_filter_bar(self, page, years):
        """The dashboard year filter, in the top-right corner under the User Guide button.
        A solid button shows the chosen year; clicking it opens the list of stored years."""
        th = self.th
        bar = tk.Frame(page, bg=th["bg"])
        bar.place(relx=1.0, x=0, y=0, anchor="ne")
        tk.Label(bar, text="Show data for", font=font(9, "bold"), bg=th["bg"], fg=th["muted"], anchor="e").pack(side="left", padx=(0, 10))
        shown = self.LATEST_TEXT if self.dash_year is None else str(self.dash_year)
        entries = [(self.LATEST_TEXT, lambda: self.set_dash_year(self.LATEST_TEXT))]
        entries += [(str(y), lambda y=y: self.set_dash_year(str(y))) for y in reversed(years)]
        menu = self.popup(entries)
        btn = Btn(bar, "Year: %s  \u25be" % shown, lambda: self.drop(menu, btn), th, "primary", width=210, height=36, size=10)
        btn.pack(side="left")
        self.year_btn = btn

    def set_dash_year(self, text):
        """text = a year such as '2023' or 'Latest available'."""
        try:
            self.dash_year = int(text)
        except (TypeError, ValueError):
            self.dash_year = None
        if self.user and self.page[0] == "dash":
            self.show_page(("dash",))

    def draw_year_table(self, page, rows):
        """Year-by-year summary of every stored year. Clicking a row picks that year in the filter."""
        th = self.th
        panel = RoundPanel(page, th)
        panel.pack(fill="x", pady=(18, 0))
        tk.Label(panel.body, text="Year-by-Year Summary", font=font(13, "bold"), bg=th["card"], fg=th["text"], anchor="w").pack(fill="x")
        if not rows:
            tk.Label(panel.body, text="No data yet. Add data in GDP Management or Data Management and every year appears here.",
                     font=font(10), bg=th["card"], fg=th["muted"], anchor="w").pack(fill="x", pady=(6, 0))
            return
        tk.Label(panel.body, text="Every year stored in the portal. Click a row to show that year in the cards and on the graph.",
                 font=font(10), bg=th["card"], fg=th["muted"], anchor="w").pack(fill="x", pady=(2, 8))
        grid = tk.Frame(panel.body, bg=th["card"], highlightthickness=1, highlightbackground=th["accent"])
        grid.pack(fill="x")
        heads = ["Year", "Nominal GDP", "Real GDP", "GDP growth", "Inflation", "Saving rate", "Govt. revenue"]
        for c, h in enumerate(heads):                   # solid header band
            grid.columnconfigure(c, weight=1, uniform="yt")
            tk.Label(grid, text=h, font=font(10, "bold"), bg=th["accent"], fg=th["on_accent"], anchor="w" if c == 0 else "e",
                     padx=10, pady=7).grid(row=0, column=c, sticky="ew")

        def pct(v):
            return "N/A" if v is None else "%s%%" % format(v, ",.2f")

        def cash(v):
            return "N/A" if v is None else money(v)
        band = mix(th["card"], th["accent"], 0.10)
        for i, r in enumerate(rows):
            on = (r["year"] == self.dash_year)          # the chosen year is a solid accent row
            bg = th["accent"] if on else (band if i % 2 else th["card"])
            fg = th["on_accent"] if on else th["text"]
            vals = [str(r["year"]), cash(r["nom"]), cash(r["real"]), pct(r["growth"]), pct(r["infl"]), pct(r["saving"]), cash(r["rev"])]
            for c, v in enumerate(vals):
                lab = tk.Label(grid, text=v, font=font(10, "bold" if (on or c == 0) else None), bg=bg, fg=fg,
                               anchor="w" if c == 0 else "e", padx=10, pady=6, cursor="hand2")
                lab.grid(row=i + 1, column=c, sticky="ew")
                lab.bind("<Button-1>", lambda e, y=r["year"]: self.set_dash_year(str(y)))

    # ------------------------------------------------------------------ the core flow
    def run(self, action):
        """question form -> backend -> Save Yes/No -> result screen (OK closes it)."""
        if action.confirm and not yes_no(self, action.title, action.confirm):
            return
        values = {}
        if action.params:
            values = ask_params(self, action)
            if values is None:
                return
        try:
            out = A.run_action(action, self.store, TkUI(self), values)
        except Notice as n:
            message(self, n.title, n.message, "warn")
            return
        except Cancelled:
            return
        except Exception as e:                         # a bug must never look like "nothing happens"
            message(self, "Something went wrong", "%s: %s\n\n%s" % (type(e).__name__, e, traceback.format_exc()[-700:]), "error")
            return
        if self.store.dirty:
            self.store.save()                          # data is written to the data file after every change
        if isinstance(out, str):
            message(self, action.title, out)
            if self.page[0] == "dash":
                self.show_page(self.page)
            return
        self.present(out, action)

    def present(self, result, action=None):
        saved = ""
        if (action is None or action.save) and (self.store.ask_save or getattr(action, "force_ask", False)):
            kind = "text report (.txt)" if result.file_kind() == "txt" else "table file (.csv)"
            if yes_no(self, "Save to file?", "Do you want to save \"%s\" to a file?\n\nIt would be saved as a %s in your reports folder.\n"
                      "The result is shown on the next screen either way." % (result.title, kind), "Yes, save", "No"):
                try:
                    saved = self.save_result(result)
                except OSError as e:
                    message(self, "Could not save", str(e), "error")
        ResultWindow(self, result, saved).show()
        self.shown = result.to_text()                  # kept in the page's Results panel after OK is pressed
        self.show_page(self.page)

    def save_result(self, result):
        path = reports.save_result_file(self.store, result)
        return path

    def save_now(self):
        ok = self.store.save()
        message(self, "Data saved" if ok else "Not saved", "Your data was written to the data file." if ok else "Could not write the data file.",
                "info" if ok else "error")


    def refresh_page(self):
        self.show_page(self.page)

    # ------------------------------------------------------------------ guides, history
    def show_guide(self, key):
        ResultWindow(self, guides.module_guide_result(key)).show()

    def app_guide(self):
        ResultWindow(self, guides.app_guide_result()).show()

    def show_history(self):
        try:
            res = reports.history_result(self.store)
        except Notice as n:
            message(self, "History", n.message)
            return
        ResultWindow(self, res, title="History").show()
