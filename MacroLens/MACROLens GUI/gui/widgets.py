"""widgets.py - small reusable widgets (buttons, cards, scrolling area, logo, fonts)."""
import sys
import tkinter as tk
from tkinter import ttk

HEAD_FONT = "Georgia"          # serif for headings (Tk falls back to another serif if missing)
BODY_FONT = "Segoe UI"         # clean sans for the rest (Tk falls back on Mac / Linux)
MONO_FONT = "Consolas"
SANS, MONO = BODY_FONT, MONO_FONT
UI = {"f": 1.0}                # screen zoom used for fixed pixel sizes (set once by App)


def px(n):
    return int(round(n * UI["f"]))


ZOOM = {"z": 1.0, "on": False}  # zoom of the page area only (the side panel and top bar are never zoomed)


def zf():
    """Zoom to use for something created right now (1.0 outside the page area)."""
    return ZOOM["z"] if ZOOM["on"] else 1.0


def font(size=10, weight=None, head=False, italic=False, bold=False, mono=False, z=None):
    """font(11, "bold", head=True) or font(11, bold=True). head = serif heading font. z = zoom (default: current page zoom)."""
    size = max(6, int(round(size * (zf() if z is None else z))))
    parts = []
    if bold or weight == "bold":
        parts.append("bold")
    if italic:
        parts.append("italic")
    fam = MONO_FONT if mono else (HEAD_FONT if head else BODY_FONT)
    return (fam, size, " ".join(parts)) if parts else (fam, size)


def rrect(c, x1, y1, x2, y2, r, **kw):
    r = max(0, min(r, (x2 - x1) / 2.0, (y2 - y1) / 2.0))
    pts = [x1 + r, y1, x2 - r, y1, x2, y1, x2, y1 + r, x2, y2 - r, x2, y2, x2 - r, y2, x1 + r, y2,
           x1, y2, x1, y2 - r, x1, y1 + r, x1, y1]
    return c.create_polygon(pts, smooth=True, **kw)


class Btn(tk.Canvas):
    """A flat rounded button drawn on a canvas. kind: primary (filled) or soft/ghost (outlined)."""

    def __init__(self, parent, text, command, th, kind="primary", width=None, size=10, height=40):
        try:
            outer = parent.cget("bg")
        except Exception:
            outer = th["bg"]
        if width is not None and width < 60:            # a width in characters
            width = width * 11 + 34
        self.z = zf()
        px = int((width or max(92, int(len(text) * (size * 0.78) + 40))) * self.z)
        height = int(height * self.z)
        tk.Canvas.__init__(self, parent, width=px, height=height, bg=outer, highlightthickness=0, bd=0, cursor="hand2",
                           takefocus=1)
        self.th, self.text, self.command, self.size = th, text, command, size
        self.style = "primary" if kind == "primary" else "outline"
        self.hover = False
        self.bind("<Configure>", lambda e: self.draw())
        self.bind("<Enter>", lambda e: self.set_hover(True))
        self.bind("<Leave>", lambda e: self.set_hover(False))
        self.bind("<Button-1>", self._click)
        self.bind("<Return>", self._click)
        self.bind("<space>", self._click)
        self.draw()

    def _click(self, _e=None):
        if self.command:
            self.command()
        return "break"

    def set_hover(self, value):
        self.hover = value
        self.draw()

    def set_text(self, text):
        self.text = text
        self.draw()

    def draw(self):
        th = self.th
        w = max(self.winfo_width(), int(self["width"]))
        h = max(self.winfo_height(), int(self["height"]))
        self.delete("all")
        if self.style == "primary":
            fill = th["accent_hi"] if self.hover else th["accent"]
            rrect(self, 1, 1, w - 1, h - 1, 9, fill=fill, outline=fill)
            fg = th["on_accent"]
        else:
            fill = th["tile"] if self.hover else th["card"]
            rrect(self, 1, 1, w - 1, h - 1, 9, fill=fill, outline=th["border"] if th["dark"] else th["accent"])
            fg = th["head"]
        self.create_text(w / 2.0, h / 2.0, text=self.text, font=font(self.size, "bold", z=self.z), fill=fg)


class Card(tk.Frame):
    def __init__(self, parent, th, bg=None, **kw):
        tk.Frame.__init__(self, parent, bg=bg or th["card"], highlightthickness=1, highlightbackground=th["border"],
                          bd=0, **kw)
        self.th = th


class ScrollFrame(tk.Frame):
    """A frame that scrolls vertically. Put content into .body"""

    def __init__(self, parent, bg):
        tk.Frame.__init__(self, parent, bg=bg)
        self.canvas = tk.Canvas(self, bg=bg, highlightthickness=0, bd=0)
        self.bar = ttk.Scrollbar(self, orient="vertical", command=self.canvas.yview)
        self.canvas.configure(yscrollcommand=self.bar.set)
        self.bar.pack(side="right", fill="y")
        self.canvas.pack(side="left", fill="both", expand=True)
        self.body = tk.Frame(self.canvas, bg=bg)
        self._win = self.canvas.create_window((0, 0), window=self.body, anchor="nw")
        self.body.bind("<Configure>", self._on_body)
        self.canvas.bind("<Configure>", self._on_canvas)
        for w in (self.canvas, self.body):
            w.bind("<Enter>", self._bind_wheel)
            w.bind("<Leave>", self._unbind_wheel)

    def _on_body(self, _e=None):
        self.canvas.configure(scrollregion=self.canvas.bbox("all"))

    def _on_canvas(self, e):
        self.canvas.itemconfigure(self._win, width=e.width)

    def _bind_wheel(self, _e=None):
        self.canvas.bind_all("<MouseWheel>", self._wheel)
        self.canvas.bind_all("<Button-4>", lambda e: self.canvas.yview_scroll(-3, "units"))
        self.canvas.bind_all("<Button-5>", lambda e: self.canvas.yview_scroll(3, "units"))

    def _unbind_wheel(self, _e=None):
        self.canvas.unbind_all("<MouseWheel>")
        self.canvas.unbind_all("<Button-4>")
        self.canvas.unbind_all("<Button-5>")

    def _wheel(self, e):
        self.canvas.yview_scroll((-1 if e.delta > 0 else 1) * 3, "units")

    def scroll_top(self):
        self.canvas.yview_moveto(0)

    def sync(self):
        """Lay the page out NOW (instead of waiting for the next event) so widgets that draw themselves from their
        real size, such as the dashboard graph, can paint immediately and never show an empty frame."""
        self.update_idletasks()
        w = self.canvas.winfo_width()
        if w > 1:
            self.canvas.itemconfigure(self._win, width=w)
            self.update_idletasks()


def style_ttk(root, th):
    """Colours for the ttk widgets (tables, scroll bars, drop-downs)."""
    s = ttk.Style(root)
    try:
        s.theme_use("clam")
    except tk.TclError:
        pass
    s.configure("Treeview", background=th["card"], fieldbackground=th["card"], foreground=th["text"], rowheight=26,
                borderwidth=0, font=font(10))
    s.configure("Treeview.Heading", background=th["tile_hi"], foreground=th["head"], font=font(10, bold=True),
                relief="flat", padding=(8, 6))
    s.map("Treeview", background=[("selected", th["accent"])], foreground=[("selected", th["on_accent"])])
    s.configure("Vertical.TScrollbar", background=th["tile_hi"], troughcolor=th["bg"], bordercolor=th["bg"],
                arrowcolor=th["text"], relief="flat")
    s.configure("Horizontal.TScrollbar", background=th["tile_hi"], troughcolor=th["bg"], bordercolor=th["bg"],
                arrowcolor=th["text"], relief="flat")
    s.configure("TCombobox", fieldbackground=th["card"], background=th["tile"], foreground=th["text"],
                arrowcolor=th["text"], bordercolor=th["border"])
    s.map("TCombobox", fieldbackground=[("readonly", th["card"])], foreground=[("readonly", th["text"])])
    root.option_add("*TCombobox*Listbox.background", th["card"])
    root.option_add("*TCombobox*Listbox.foreground", th["text"])
    root.option_add("*TCombobox*Listbox.selectBackground", th["accent"])
    root.option_add("*TCombobox*Listbox.selectForeground", th["on_accent"])


def grab(win):
    """Make a window modal. (Some systems need the window to be visible before the grab works.)"""
    try:
        win.wait_visibility()
        win.grab_set()
    except tk.TclError:
        pass
