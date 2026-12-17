"""design.py - the visual building blocks of the original MacroLens design: M logo, line icons, rounded cards (Tile),
rounded panels, sidebar rows and the trend chart. They only draw; they never calculate."""
import math
import tkinter as tk
try:
    from tkinter import font as tkfont
except ImportError:                       # pragma: no cover
    tkfont = None

from .themes import mix
from .widgets import zf, font, rrect, BODY_FONT, MONO_FONT, HEAD_FONT


def logo_polygons(x, y, w):
    """The M symbol: two mirrored halves (light left, darker right) forming a geometric M."""
    s = w / 100.0
    left = [(0, 80), (0, 0), (22, 0), (50, 38), (50, 66), (22, 32), (22, 80)]
    right = [(50, 38), (78, 0), (100, 0), (100, 80), (78, 80), (78, 32), (50, 66)]

    def place(poly):
        out = []
        for px, py in poly:
            out.extend([x + px * s, y + py * s])
        return out
    return place(left), place(right)


def draw_logo(c, x, y, w, hi, lo):
    """Draw the logo with its top-left corner at (x, y) and width w."""
    left, right = logo_polygons(x, y, w)
    c.create_polygon(left, fill=hi, outline=hi)
    c.create_polygon(right, fill=lo, outline=lo)


def spaced_text(c, cx, y, text, fnt, fill, gap):
    """Centered text with extra space between the letters (a wordmark)."""
    if tkfont is None:
        c.create_text(cx, y, text=text, font=fnt, fill=fill)
        return
    f = tkfont.Font(font=fnt)
    widths = [f.measure(ch) for ch in text]
    total = sum(widths) + gap * (len(text) - 1)
    x = cx - total / 2.0
    for ch, wd in zip(text, widths):
        c.create_text(x + wd / 2.0, y, text=ch, font=fnt, fill=fill)
        x += wd + gap



def draw_icon(c, name, cx, cy, s, col, bg):
    """Small line icons drawn with simple shapes. s = half size in pixels."""
    w = max(1, int(round(s / 5.0)))
    if name == "home":
        c.create_polygon(cx - s, cy, cx, cy - s, cx + s, cy, fill=col, outline=col)
        c.create_rectangle(cx - s * 0.65, cy, cx + s * 0.65, cy + s * 0.9, fill=col, outline=col)
        c.create_rectangle(cx - s * 0.2, cy + s * 0.3, cx + s * 0.2, cy + s * 0.9, fill=bg, outline=bg)
    elif name == "bars":
        for i, hgt in enumerate((0.5, 1.0, 1.5)):
            x = cx - s * 0.9 + i * s * 0.7
            c.create_rectangle(x, cy + s * 0.9 - hgt * s, x + s * 0.5, cy + s * 0.9, fill=col, outline=col)
    elif name == "percent":
        c.create_text(cx, cy, text="%", font=(BODY_FONT, int(s * 1.7), "bold"), fill=col)
    elif name == "trend":
        c.create_line(cx - s, cy - s, cx - s, cy + s, cx + s, cy + s, fill=col, width=w)
        c.create_line(cx - s * 0.7, cy + s * 0.4, cx - s * 0.2, cy - s * 0.1, cx + s * 0.2, cy + s * 0.2, cx + s * 0.9, cy - s * 0.6,
                      fill=col, width=w)
    elif name == "forecast":
        c.create_line(cx - s, cy + s * 0.6, cx - s * 0.2, cy - s * 0.1, cx + s * 0.2, cy + s * 0.3, cx + s * 0.9, cy - s * 0.6,
                      fill=col, width=w)
        c.create_polygon(cx + s, cy - s * 0.8, cx + s * 0.4, cy - s * 0.8, cx + s, cy - s * 0.2, fill=col, outline=col)
    elif name == "link":
        c.create_oval(cx - s, cy - s * 0.2, cx + s * 0.1, cy + s * 0.9, outline=col, width=w)
        c.create_oval(cx - s * 0.1, cy - s * 0.9, cx + s, cy + s * 0.2, outline=col, width=w)
    elif name == "globe":
        c.create_oval(cx - s, cy - s, cx + s, cy + s, outline=col, width=w)
        c.create_oval(cx - s * 0.45, cy - s, cx + s * 0.45, cy + s, outline=col, width=max(1, w - 1))
        c.create_line(cx - s, cy, cx + s, cy, fill=col, width=max(1, w - 1))
    elif name == "db":
        for i in range(3):
            y = cy - s * 0.7 + i * s * 0.7
            c.create_oval(cx - s * 0.9, y - s * 0.3, cx + s * 0.9, y + s * 0.3, fill=col, outline=bg)
        c.create_rectangle(cx - s * 0.9, cy - s * 0.7, cx + s * 0.9, cy + s * 0.7, fill=col, outline=col)
        for i in range(3):
            y = cy - s * 0.7 + i * s * 0.7
            c.create_oval(cx - s * 0.9, y - s * 0.3, cx + s * 0.9, y + s * 0.3, fill=col, outline=bg)
    elif name == "flask":
        c.create_rectangle(cx - s * 0.3, cy - s, cx + s * 0.3, cy - s * 0.2, fill=col, outline=col)
        c.create_polygon(cx - s * 0.3, cy - s * 0.2, cx + s * 0.3, cy - s * 0.2, cx + s, cy + s, cx - s, cy + s,
                         fill=col, outline=col)
        c.create_line(cx - s * 0.55, cy + s * 0.35, cx + s * 0.55, cy + s * 0.35, fill=bg, width=w)
    elif name == "doc":
        c.create_polygon(cx - s * 0.7, cy - s, cx + s * 0.3, cy - s, cx + s * 0.7, cy - s * 0.5, cx + s * 0.7, cy + s,
                         cx - s * 0.7, cy + s, fill=col, outline=col)
        for k in (-0.1, 0.25, 0.6):
            c.create_line(cx - s * 0.4, cy + s * k, cx + s * 0.4, cy + s * k, fill=bg, width=max(1, w - 1))
    elif name == "calc":
        c.create_rectangle(cx - s * 0.75, cy - s, cx + s * 0.75, cy + s, fill=col, outline=col)
        c.create_rectangle(cx - s * 0.5, cy - s * 0.75, cx + s * 0.5, cy - s * 0.3, fill=bg, outline=bg)
        for r in range(2):
            for q in range(3):
                x = cx - s * 0.45 + q * s * 0.45
                y = cy + s * 0.05 + r * s * 0.5
                c.create_rectangle(x, y, x + s * 0.22, y + s * 0.25, fill=bg, outline=bg)
    elif name == "power":
        c.create_arc(cx - s * 0.8, cy - s * 0.7, cx + s * 0.8, cy + s * 0.9, start=125, extent=290, style="arc", outline=col, width=w)
        c.create_line(cx, cy - s, cx, cy, fill=col, width=w)
    elif name == "calendar":
        c.create_rectangle(cx - s * 0.9, cy - s * 0.7, cx + s * 0.9, cy + s * 0.9, outline=col, width=max(1, w - 1))
        c.create_rectangle(cx - s * 0.9, cy - s * 0.7, cx + s * 0.9, cy - s * 0.2, fill=col, outline=col)
        for x in (-0.45, 0.45):
            c.create_line(cx + s * x, cy - s, cx + s * x, cy - s * 0.5, fill=col, width=w)
        for k in range(3):
            c.create_rectangle(cx - s * 0.6 + k * s * 0.45, cy + s * 0.15, cx - s * 0.4 + k * s * 0.45, cy + s * 0.4, fill=col, outline=col)
    elif name == "user":
        c.create_oval(cx - s * 0.4, cy - s * 0.9, cx + s * 0.4, cy - s * 0.1, fill=col, outline=col)
        c.create_arc(cx - s * 0.9, cy + s * 0.05, cx + s * 0.9, cy + s * 1.8, start=0, extent=180, fill=col, outline=col)
    elif name == "coin":
        for i in range(3):
            y = cy + s * 0.55 - i * s * 0.45
            c.create_oval(cx - s * 0.8, y - s * 0.28, cx + s * 0.8, y + s * 0.28, fill=col, outline=bg)
    elif name == "bank":
        c.create_polygon(cx - s, cy - s * 0.35, cx, cy - s, cx + s, cy - s * 0.35, fill=col, outline=col)
        for x in (-0.65, -0.2, 0.25, 0.7):
            c.create_rectangle(cx + s * x - s * 0.1, cy - s * 0.2, cx + s * x + s * 0.1, cy + s * 0.55, fill=col, outline=col)
        c.create_rectangle(cx - s, cy + s * 0.65, cx + s, cy + s * 0.9, fill=col, outline=col)
    elif name == "chev":
        c.create_line(cx - s * 0.5, cy - s * 0.25, cx, cy + s * 0.25, cx + s * 0.5, cy - s * 0.25, fill=col, width=max(1, w))



def app_icon_pixels(size, hi, lo, bg):
    """Rows of colours for the window icon (the M logo on a rounded green square)."""
    left, right = logo_polygons(size * 0.2, size * 0.27, size * 0.6)

    def inside(px, py, poly):
        n = len(poly) // 2
        hit = False
        j = n - 1
        for i in range(n):
            xi, yi, xj, yj = poly[2 * i], poly[2 * i + 1], poly[2 * j], poly[2 * j + 1]
            if (yi > py) != (yj > py) and px < (xj - xi) * (py - yi) / (yj - yi + 1e-9) + xi:
                hit = not hit
            j = i
        return hit
    rows = []
    for yy in range(size):
        row = []
        for xx in range(size):
            if inside(xx + 0.5, yy + 0.5, left):
                row.append(hi)
            elif inside(xx + 0.5, yy + 0.5, right):
                row.append(lo)
            else:
                row.append(bg)
        rows.append(row)
    return rows


class Tile(tk.Canvas):
    """A rounded card. kind: 'stat' (summary card), 'action' (quick access) or 'option' (menu choice)."""

    def __init__(self, parent, th, kind, title, icon="", value=None, sub="", badge="", command=None, height=96, outer=None, tint=None):
        self_z = zf()
        super().__init__(parent, width=10, height=int(height * self_z), bg=outer or th["bg"], highlightthickness=0, bd=0,
                         cursor="hand2" if command else "")
        self.z = self_z
        self.th, self.kind, self.title, self.icon, self.value = th, kind, title, icon, value
        self.sub, self.badge, self.command = sub, badge, command
        self.hover = False
        self.tint = tint
        self.base = th["card"] if kind in ("stat", "option") else th["tile"]
        self.bind("<Configure>", lambda e: self.draw())
        if command:
            self.bind("<Button-1>", lambda e: self.command())
            self.bind("<Enter>", lambda e: self.set_hover(True))
            self.bind("<Leave>", lambda e: self.set_hover(False))

    def set_hover(self, value):
        self.hover = value
        self.draw()

    def draw(self):
        th = self.th
        z = self.z
        w, h = self.winfo_width(), self.winfo_height()
        if w < 20:
            return
        self.delete("all")
        fill = self.base
        if self.hover:
            fill = th["tile_hi"] if self.kind != "action" else mix(th["tile"], th["primary"], 0.12)
        rrect(self, 1, 1, w - 1, h - 1, 10, fill=fill, outline=th["border"])
        ibg = mix(th["card"], self.tint, 0.18) if self.tint else th["icon_bg"]
        ifg = self.tint or th["icon_fg"]
        if self.kind == "stat":
            cx, cy = 38 * z, h / 2.0
            self.create_oval(cx - 23 * z, cy - 23 * z, cx + 23 * z, cy + 23 * z, fill=ibg, outline=ibg)
            draw_icon(self, self.icon, cx, cy, 11 * z, ifg, ibg)
            tx = 74 * z
            avail = max(40, w - tx - 8)
            self.create_text(tx, h * 0.28, text=self.title, anchor="w", width=avail, font=font(11, "bold", z=z), fill=th["text"])
            if self.value is None:
                self.create_text(tx, h * 0.58, text="\u2014", anchor="w", font=font(17, "bold", head=True, z=z), fill=th["muted"])
                self.create_text(tx, h * 0.82, text=self.sub or "No data yet", anchor="w", width=avail, font=font(9, z=z), fill=th["muted"])
            else:
                size = 18
                while size > 10 and len(self.value) * size * 0.72 > avail:
                    size -= 1
                self.create_text(tx, h * 0.58, text=self.value, anchor="w", font=font(size, "bold", head=True, z=z), fill=th["head"])
                self.create_text(tx, h * 0.82, text=self.sub, anchor="w", width=avail, font=font(9, z=z), fill=th["muted"])
        elif self.kind == "action":
            self.create_oval(w / 2.0 - 22 * z, h * 0.36 - 22 * z, w / 2.0 + 22 * z, h * 0.36 + 22 * z, fill=ibg, outline=ibg)
            draw_icon(self, self.icon, w / 2.0, h * 0.36, 10 * z, ifg, ibg)
            self.create_text(w / 2.0, h * 0.77, text=self.title, width=w - 16, justify="center", font=font(10, "bold", z=z), fill=th["text"])
        else:
            cx, cy = 38 * z, h / 2.0
            self.create_oval(cx - 20 * z, cy - 20 * z, cx + 20 * z, cy + 20 * z, fill=th["accent"], outline=th["accent"])
            self.create_text(cx, cy, text=self.badge, font=font(12, "bold", z=z), fill=th["on_accent"])
            self.create_text(72 * z, cy, text=self.title, anchor="w", width=max(40, w - 90 * z), font=font(11, "bold", z=z), fill=th["text"])
            draw_icon(self, "chev", w - 22 * z, cy, 7 * z, th["muted"], fill)


class RoundPanel(tk.Frame):
    """A white panel with a thin border. Put widgets into  panel.body.  (A plain frame, so its height always follows its content.)"""

    def __init__(self, parent, th, outer=None, pad=18):
        super().__init__(parent, bg=th["card"], highlightthickness=1, highlightbackground=th["border"], highlightcolor=th["border"], bd=0)
        self.th, self.pad = th, pad
        self.body = tk.Frame(self, bg=th["card"])
        self.body.pack(fill="both", expand=True, padx=pad, pady=pad)


class NavItem(tk.Canvas):
    """One row of the sidebar: icon + text, lighter green when it is the open page."""

    def __init__(self, parent, th, label, icon, command, center=False):
        super().__init__(parent, width=10, height=40, bg=th["side"], highlightthickness=0, bd=0, cursor="hand2")
        self.th, self.label, self.icon, self.command, self.center = th, label, icon, command, center
        self.active = False
        self.hover = False
        self.bind("<Configure>", lambda e: self.draw())
        self.bind("<Button-1>", lambda e: self.command())
        self.bind("<Enter>", lambda e: self.set_hover(True))
        self.bind("<Leave>", lambda e: self.set_hover(False))

    def set_active(self, value):
        self.active = value
        self.draw()

    def set_hover(self, value):
        self.hover = value
        self.draw()

    def draw(self):
        th = self.th
        w, h = self.winfo_width(), self.winfo_height()
        if w < 20:
            return
        self.delete("all")
        if self.active:
            rrect(self, 2, 1, w - 2, h - 1, 18, fill=th["side_hi"], outline=th["side_hi"])
        elif self.hover:
            rrect(self, 2, 1, w - 2, h - 1, 18, fill=mix(th["side"], "#FFFFFF", 0.07), outline=mix(th["side"], "#FFFFFF", 0.07))
        fg = th["side_text"]
        weight = "bold" if self.active else "normal"
        under = th["side_hi"] if self.active else th["side"]
        if self.center:
            draw_icon(self, self.icon, w / 2.0 - 36, h / 2.0, 8, fg, under)
            self.create_text(w / 2.0 - 16, h / 2.0, text=self.label, anchor="w", font=font(11, weight, z=1.0), fill=fg)
        else:
            draw_icon(self, self.icon, 26, h / 2.0, 8, fg, under)
            self.create_text(54, h / 2.0, text=self.label, anchor="w", font=font(11, weight, z=1.0), fill=fg)



class TrendChart(tk.Canvas):
    """Line chart of the yearly values (rows = list of dicts: year, growth, infl, saving)."""

    SERIES = (("GDP Growth", "growth"), ("Inflation", "infl"), ("Savings Rate", "saving"))

    def __init__(self, parent, th, rows, selected=None):
        self.z = zf()
        tk.Canvas.__init__(self, parent, width=10, height=int(300 * self.z), bg=th["card"], highlightthickness=0, bd=0)
        self.th, self.rows = th, rows
        self.selected = selected          # the year chosen in the dashboard filter: marked on the graph
        self._drawn = None                # (width, height) of the last complete drawing
        self.bind("<Configure>", self._on_size)

    def _on_size(self, _e=None):
        """Redraw only when the size really changed (a repeated Configure with the same size used to cause a blink)."""
        if (self.winfo_width(), self.winfo_height()) != self._drawn:
            self.draw()

    @staticmethod
    def nice_step(span):
        for step in (1, 2, 5, 10, 20, 25, 50, 100, 200, 500, 1000):
            if span / step <= 5:
                return step
        return 2000

    def draw(self):
        th = self.th
        z = self.z
        w, h = self.winfo_width(), self.winfo_height()
        if w < 120:
            return
        self._drawn = (w, h)
        self.delete("all")
        self.create_text(0, 14, text="Economic Trends", anchor="w", font=font(13, "bold", z=z), fill=th["text"])
        x = w
        for (name, _key), colour in reversed(list(zip(self.SERIES, th["series"]))):
            x -= len(name) * 6.4 * z
            self.create_text(x, 16, text=name, anchor="w", font=font(9, z=z), fill=th["text"])
            self.create_oval(x - 16, 11, x - 8, 19, fill=colour, outline=colour)
            x -= 34 * z
        left, right, top, bottom = 56 * z, 14, 44 * z, 46 * z
        pw, ph = w - left - right, h - top - bottom
        values = [r[k] for r in self.rows for _n, k in self.SERIES if r[k] is not None]
        sample = False
        if not self.rows or not values:
            sample = True
            self.rows = [dict(year=2020 + i, growth=g, infl=f, saving=v, kind="", rev=None) for i, (g, f, v) in enumerate(
                [(3.1, 9.7, 12.0), (5.8, 8.9, 13.1), (6.2, 12.2, 13.6), (3.5, 17.0, 13.0), (4.2, 12.5, 14.1), (4.8, 9.2, 14.6)])]
            values = [r[k] for r in self.rows for _n, k in self.SERIES]
            self.create_text(w, 36, text="Sample graph (illustrative) - your own data appears here once you add it",
                             anchor="e", font=font(8, italic=True, z=z), fill=th["muted"])
        lo, hi = min(0.0, min(values)), max(values)
        if hi - lo < 1:
            hi = lo + 1
        step = self.nice_step(hi - lo)
        lo = math.floor(lo / step) * step
        hi = math.ceil(hi / step) * step

        def ypos(v):
            return top + ph - (v - lo) / (hi - lo) * ph
        tick = lo
        while tick <= hi + 1e-9:
            y = ypos(tick)
            self.create_line(left, y, left + pw, y, fill=th["border"])
            self.create_text(left - 8, y, text=("%g" % tick), anchor="e", font=font(9, z=z), fill=th["muted"])
            tick += step
        n = len(self.rows)
        every = max(1, int(math.ceil(n / 8.0)))

        def xpos(i):
            return left + pw / 2.0 if n == 1 else left + 20 + i * (pw - 40) / (n - 1)
        for i, r in enumerate(self.rows):
            if i % every == 0 or i == n - 1:
                self.create_text(xpos(i), top + ph + 14, text=str(r["year"]), font=font(9, z=z), fill=th["muted"])
        self.create_text(left + pw / 2.0, h - 8, text="Year", font=font(9, z=z), fill=th["muted"])
        self.create_text(12, top + ph / 2.0, text="Percent (%)", angle=90, font=font(9, z=z), fill=th["muted"])
        if not sample and self.selected is not None:
            for i, r in enumerate(self.rows):
                if r["year"] == self.selected:           # a solid marker line on the year chosen in the filter
                    self.create_line(xpos(i), top, xpos(i), top + ph, fill=th["accent"], width=2)
                    self.create_text(xpos(i), top - 8, text=str(self.selected), font=font(9, "bold", z=z), fill=th["accent"])
                    break
        for (_name, key), colour in zip(self.SERIES, th["series"]):
            pts = [(xpos(i), ypos(r[key])) for i, r in enumerate(self.rows) if r[key] is not None]
            if len(pts) >= 2:
                flat = []
                for px, py in pts:
                    flat.extend([px, py])
                self.create_line(*flat, fill=colour, width=2)
            for px, py in pts:
                self.create_oval(px - 4, py - 4, px + 4, py + 4, fill=th["card"], outline=colour, width=2)
