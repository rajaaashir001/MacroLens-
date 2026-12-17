"""charts.py - draws the chart specs of a Result on a Canvas (line, bar, scatter)."""
import tkinter as tk

from .widgets import font


def _pad(lo, hi):
    if lo == hi:
        lo, hi = lo - 1, hi + 1
    p = (hi - lo) * 0.08
    return lo - p, hi + p


def _fmt(v):
    for size, word in ((1e12, "tn"), (1e9, "bn"), (1e6, "m")):
        if abs(v) >= size:
            return "%.1f%s" % (v / size, word)
    if abs(v) >= 1000:
        return "{:,.0f}".format(v)
    if abs(v) >= 100:
        return "%.0f" % v
    return "%.1f" % v


def _frame(c, th, left, top, right, bottom, lo, hi, title, unit):
    c.create_text(left, 12, text=title, anchor="w", fill=th["head"], font=font(11, bold=True))
    for i in range(5):
        v = lo + (hi - lo) * i / 4.0
        y = bottom - (bottom - top) * i / 4.0
        c.create_line(left, y, right, y, fill=th["border"])
        c.create_text(left - 6, y, text=_fmt(v) + (unit if unit and i == 4 else ""), anchor="e", fill=th["muted"],
                      font=font(8))


def draw_chart(parent, spec, th, width=720, height=300):
    c = tk.Canvas(parent, width=width, height=height, bg=th["card"], highlightthickness=0, bd=0)
    area = (62, 34, width - 18, height - 44)
    {"bar": _bars, "line": _lines, "scatter": _scatter}[spec["kind"]](c, spec, th, *area)
    return c


def _bars(c, spec, th, left, top, right, bottom):
    vals = [v for v in spec["values"] if v is not None]
    if not vals:
        return
    lo, hi = min(0, min(vals)), max(0, max(vals))
    if lo == hi:
        lo, hi = -1, 1
    hi += (hi - lo) * 0.08
    if lo < 0:
        lo -= (hi - lo) * 0.05
    _frame(c, th, left, top, right, bottom, lo, hi, spec["title"], spec.get("unit", ""))
    n = len(spec["values"])
    slot = (right - left) / max(1, n)
    zero = bottom - (0 - lo) / (hi - lo) * (bottom - top)
    c.create_line(left, zero, right, zero, fill=th["text"])
    for i, v in enumerate(spec["values"]):
        if v is None:
            continue
        x1, x2 = left + i * slot + slot * 0.2, left + (i + 1) * slot - slot * 0.2
        y = bottom - (v - lo) / (hi - lo) * (bottom - top)
        col = th["series"][0] if v >= 0 else th["bad"]
        c.create_rectangle(x1, min(y, zero), x2, max(y, zero), fill=col, outline=col)
        if n <= 14:
            c.create_text((x1 + x2) / 2, y - 8 if v >= 0 else y + 8, text=_fmt(v), fill=th["text"], font=font(8))
        if n <= 14 or i % 2 == 0:
            c.create_text((x1 + x2) / 2, bottom + 14, text=str(spec["labels"][i])[:10], fill=th["muted"], font=font(8))


def _lines(c, spec, th, left, top, right, bottom):
    allv = [v for s in spec["series"] for v in s["values"] if v is not None]
    if not allv:
        return
    lo, hi = _pad(min(allv), max(allv))
    _frame(c, th, left, top, right, bottom, lo, hi, spec["title"], spec.get("unit", ""))
    xs = spec["x"]
    n = len(xs)
    step = (right - left) / (n - 1) if n > 1 else 0

    def px(i):
        return left + i * step if n > 1 else (left + right) / 2

    def py(v):
        return bottom - (v - lo) / (hi - lo) * (bottom - top)
    for i, lab in enumerate(xs):
        if n <= 14 or i % 2 == 0:
            c.create_text(px(i), bottom + 14, text=str(lab), fill=th["muted"], font=font(8))
    cols = []
    for k, s in enumerate(spec["series"]):
        col = th["series"][2] if s.get("name") == "forecast" else th["series"][k % len(th["series"])]
        cols.append(col)
        prev = None
        for i, v in enumerate(s["values"]):
            if v is None:
                prev = None
                continue
            x, y = px(i), py(v)
            if prev is not None:
                if s.get("forecast_from") is not None and i > s["forecast_from"]:
                    c.create_line(prev[0], prev[1], x, y, fill=col, width=2, dash=(5, 3))
                else:
                    c.create_line(prev[0], prev[1], x, y, fill=col, width=2)
            c.create_oval(x - 3, y - 3, x + 3, y + 3, fill=col, outline=col)
            prev = (x, y)
    lx = right - 10
    for s, col in reversed(list(zip(spec["series"], cols))):
        name = s.get("name", "")
        if name:
            c.create_text(lx, 12, text=name, anchor="e", fill=th["muted"], font=font(9))
            lx -= 7 * len(name) + 22
            c.create_oval(lx + 6, 8, lx + 14, 16, fill=col, outline=col)
            lx -= 10


def _scatter(c, spec, th, left, top, right, bottom):
    xs, ys = spec["xs"], spec["ys"]
    if not xs:
        return
    xlo, xhi = _pad(min(xs), max(xs))
    ylo, yhi = _pad(min(ys), max(ys))
    _frame(c, th, left, top, right, bottom, ylo, yhi, spec["title"], "")

    def px(x):
        return left + (x - xlo) / (xhi - xlo) * (right - left)

    def py(y):
        return bottom - (y - ylo) / (yhi - ylo) * (bottom - top)
    for i in range(5):
        v = xlo + (xhi - xlo) * i / 4.0
        c.create_text(px(v), bottom + 14, text=_fmt(v), fill=th["muted"], font=font(8))
    c.create_text((left + right) / 2, bottom + 32, text=spec.get("x_name", ""), fill=th["muted"], font=font(9))
    if spec.get("fit"):
        a, b = spec["fit"]
        pts = []
        for x in (xlo, xhi):
            y = max(ylo, min(yhi, a + b * x))
            xx = (y - a) / b if b else x
            pts.append((px(max(xlo, min(xhi, xx))), py(y)))
        c.create_line(pts[0][0], pts[0][1], pts[1][0], pts[1][1], fill=th["series"][2], width=2, dash=(5, 3))
    for i, (x, y) in enumerate(zip(xs, ys)):
        c.create_oval(px(x) - 5, py(y) - 5, px(x) + 5, py(y) + 5, fill=th["series"][0], outline=th["card"])
        if len(xs) <= 20 and i < len(spec["labels"]):
            c.create_text(px(x) + 8, py(y) - 8, text=spec["labels"][i], anchor="w", fill=th["muted"], font=font(8))
