"""result_window.py - the screen that shows a Result: headline numbers, tables, charts, formulas.
It always ends with an OK button that closes it."""
import tkinter as tk
from tkinter import ttk, filedialog

from macronex.util import csv_cell

from .charts import draw_chart
from .widgets import Btn, ScrollFrame, font, grab

WIDTH, HEIGHT = 960, 720
WRAP = 860


class ResultWindow:
    def __init__(self, app, result, saved_path="", title=None):
        self.app, self.th, self.result = app, app.th, result
        self.saved_path = saved_path
        th = self.th
        self.win = tk.Toplevel(app.root)
        self.win.title(title or result.title)
        self.win.configure(bg=th["bg"])
        self.win.transient(app.root)
        self.win.minsize(640, 480)
        self.win.protocol("WM_DELETE_WINDOW", self.close)
        self.win.bind("<Escape>", lambda e: self.close())
        self.win.bind("<Return>", lambda e: self.close())
        self._place()
        # header
        head = tk.Frame(self.win, bg=th["top"], padx=26, pady=16)
        head.pack(fill="x")
        tk.Label(head, text=result.title, bg=th["top"], fg=th["side_text"], font=font(18, "bold", head=True), anchor="w").pack(fill="x")
        if result.subtitle:
            tk.Label(head, text=result.subtitle, bg=th["top"], fg=th["side_mute"], font=font(10), anchor="w").pack(fill="x")
        # footer first (so it stays visible), then the scrolling body
        foot = tk.Frame(self.win, bg=th["bg"], padx=20, pady=12)
        foot.pack(side="bottom", fill="x")
        self.status = tk.Label(foot, text="", bg=th["bg"], fg=th["muted"], font=font(9), anchor="w")
        self.status.pack(side="left", fill="x", expand=True)
        Btn(foot, "OK", self.close, th, "primary", width=10).pack(side="right")
        self.save_btn = Btn(foot, "Save to file", self.save, th, "soft")
        if not saved_path:
            self.save_btn.pack(side="right", padx=8)
        Btn(foot, "Copy text", self.copy, th, "soft").pack(side="right", padx=(8, 0))
        if result.has_table():
            Btn(foot, "Export table (CSV)", self.export_csv, th, "soft").pack(side="right", padx=(8, 0))
        self._set_status()
        self.scroll = ScrollFrame(self.win, th["bg"])
        self.scroll.pack(fill="both", expand=True)
        body = self.scroll.body
        pad = tk.Frame(body, bg=th["bg"], padx=22, pady=14)
        pad.pack(fill="both", expand=True)
        self.pad = pad
        for block in result.blocks:
            getattr(self, "_b_" + block[0])(*block[1:])

    # ---- window
    def _place(self):
        root = self.app.root
        x = root.winfo_rootx() + max(0, (root.winfo_width() - WIDTH) // 2)
        y = root.winfo_rooty() + max(0, (root.winfo_height() - HEIGHT) // 4)
        self.win.geometry("%dx%d+%d+%d" % (WIDTH, HEIGHT, max(0, x), max(0, y)))

    def show(self):
        grab(self.win)
        self.win.focus_set()
        self.win.wait_window(self.win)

    def close(self):
        try:
            self.win.grab_release()
        except tk.TclError:
            pass
        self.win.destroy()

    def _set_status(self):
        if self.saved_path:
            self.status.configure(text="Saved to: " + self.saved_path, fg=self.th["good"])
        else:
            self.status.configure(text="Not saved to a file.", fg=self.th["muted"])

    # ---- actions
    def save(self):
        try:
            self.saved_path = self.app.save_result(self.result)
        except OSError as e:
            self.status.configure(text="Could not save: %s" % e, fg=self.th["bad"])
            return
        self.save_btn.pack_forget()
        self._set_status()

    def copy(self):
        self.win.clipboard_clear()
        self.win.clipboard_append(self.result.to_text())
        self.status.configure(text="Copied to the clipboard.", fg=self.th["muted"])

    def export_csv(self):
        path = filedialog.asksaveasfilename(parent=self.win, defaultextension=".csv", initialfile=self.result.file_base + ".csv",
                                            filetypes=[("CSV files", "*.csv")])
        if not path:
            return
        try:
            with open(path, "w", encoding="utf-8", newline="") as f:
                f.write(self.result.to_csv())
            self.status.configure(text="Table exported to: " + path, fg=self.th["good"])
        except OSError as e:
            self.status.configure(text="Could not export: %s" % e, fg=self.th["bad"])

    # ---- blocks
    def _b_heading(self, text):
        tk.Label(self.pad, text=text, bg=self.th["bg"], fg=self.th["head"], font=font(14, bold=True), anchor="w").pack(
            fill="x", pady=(16, 4))

    def _b_stats(self, items):
        th = self.th
        row = tk.Frame(self.pad, bg=th["bg"])
        row.pack(fill="x", pady=(2, 8))
        per = 4 if len(items) > 4 else max(1, len(items))
        for i, (label, value, sub) in enumerate(items):
            tile = tk.Frame(row, bg=th["card"], highlightthickness=1, highlightbackground=th["border"], padx=14, pady=10)
            tile.grid(row=i // per, column=i % per, sticky="nsew", padx=5, pady=5)
            row.columnconfigure(i % per, weight=1, uniform="stat")
            tk.Label(tile, text=label, bg=th["card"], fg=th["muted"], font=font(9), anchor="w").pack(fill="x")
            tk.Label(tile, text=value, bg=th["card"], fg=th["head"], font=font(18, "bold", head=True), anchor="w").pack(fill="x")
            if sub:
                tk.Label(tile, text=sub, bg=th["card"], fg=th["muted"], font=font(9), anchor="w", wraplength=200,
                         justify="left").pack(fill="x")

    def _b_kv(self, title, rows):
        th = self.th
        card = tk.Frame(self.pad, bg=th["card"], highlightthickness=1, highlightbackground=th["border"], padx=16, pady=10)
        card.pack(fill="x", pady=6)
        if title:
            tk.Label(card, text=title, bg=th["card"], fg=th["head"], font=font(11, bold=True), anchor="w").grid(
                row=0, column=0, columnspan=3, sticky="w", pady=(0, 6))
        card.columnconfigure(1, weight=1)
        for i, (label, value, note) in enumerate(rows):
            r = i + 1
            tk.Label(card, text=label, bg=th["card"], fg=th["text"], font=font(10), anchor="w").grid(row=r, column=0, sticky="w", pady=2)
            tk.Label(card, text=value, bg=th["card"], fg=th["head"], font=font(10, bold=True), anchor="e", justify="right",
                     wraplength=420).grid(row=r, column=1, sticky="e", padx=14)
            if note:
                tk.Label(card, text=note, bg=th["card"], fg=th["muted"], font=font(9), anchor="w").grid(row=r, column=2, sticky="w")

    def _b_table(self, title, headers, rows, align, name):
        th = self.th
        card = tk.Frame(self.pad, bg=th["card"], highlightthickness=1, highlightbackground=th["border"], padx=12, pady=10)
        card.pack(fill="x", pady=8)
        if title:
            tk.Label(card, text=title, bg=th["card"], fg=th["head"], font=font(11, bold=True), anchor="w").pack(fill="x", pady=(0, 6))
        wrap = tk.Frame(card, bg=th["card"])
        wrap.pack(fill="x")
        cols = ["c%d" % i for i in range(len(headers))]
        tree = ttk.Treeview(wrap, columns=cols, show="headings", height=max(2, min(len(rows), 14)))
        for i, h in enumerate(headers):
            longest = max([len(h)] + [len(r[i]) for r in rows[:300]])
            tree.heading(cols[i], text=h)
            tree.column(cols[i], width=min(380, max(80, longest * 9 + 26)), anchor="e" if align[i] == "r" else "w",
                        stretch=True)
        tree.tag_configure("alt", background=th["row_alt"])
        for n, r in enumerate(rows):
            tree.insert("", "end", values=r, tags=("alt",) if n % 2 else ())
        bar = ttk.Scrollbar(wrap, orient="vertical", command=tree.yview)
        tree.configure(yscrollcommand=bar.set)
        tree.pack(side="left", fill="x", expand=True)
        bar.pack(side="right", fill="y")
        if not rows:
            tk.Label(card, text="(no rows)", bg=th["card"], fg=th["muted"], font=font(10)).pack(anchor="w", pady=4)

    def _b_text(self, text, style):
        th = self.th
        if style == "formula":
            box = tk.Frame(self.pad, bg=th["formula_bg"], padx=16, pady=12)
            box.pack(fill="x", pady=6)
            tk.Label(box, text=text, bg=th["formula_bg"], fg=th["head"], font=font(10, mono=True), anchor="w",
                     justify="left", wraplength=WRAP).pack(fill="x")
            return
        fg = {"good": th["good"], "bad": th["bad"], "warn": th["warn"], "note": th["muted"], "muted": th["muted"]}.get(style, th["text"])
        f = font(10, italic=(style == "note"), bold=(style in ("good", "bad", "warn")))
        tk.Label(self.pad, text=text, bg=th["bg"], fg=fg, font=f, anchor="w", justify="left", wraplength=WRAP).pack(
            fill="x", pady=3)

    def _b_pre(self, text):
        th = self.th
        lines = text.split("\n")
        box = tk.Frame(self.pad, bg=th["card"], highlightthickness=1, highlightbackground=th["border"])
        box.pack(fill="x", pady=6)
        t = tk.Text(box, font=font(10, mono=True), bg=th["card"], fg=th["text"], relief="flat", wrap="none", padx=12,
                    pady=10, height=min(max(len(lines), 3), 32), width=min(max(len(l) for l in lines) + 2, 110))
        ys = ttk.Scrollbar(box, orient="vertical", command=t.yview)
        xs = ttk.Scrollbar(box, orient="horizontal", command=t.xview)
        t.configure(yscrollcommand=ys.set, xscrollcommand=xs.set)
        t.insert("1.0", text)
        t.configure(state="disabled")
        ys.pack(side="right", fill="y")
        xs.pack(side="bottom", fill="x")
        t.pack(side="left", fill="both", expand=True)

    def _b_chart(self, spec):
        th = self.th
        card = tk.Frame(self.pad, bg=th["card"], highlightthickness=1, highlightbackground=th["border"], padx=10, pady=10)
        card.pack(fill="x", pady=8)
        draw_chart(card, spec, th, 800, 320).pack()
