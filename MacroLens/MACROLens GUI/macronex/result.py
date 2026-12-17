"""
result.py - what every calculation returns: a Result made of blocks (headline numbers, key/value lines,
tables, paragraphs, formulas, charts).  The window shows it nicely; the same Result is turned into plain
text (a report file) or CSV (a table file).  A Result never needs a window, so it can be tested alone.

Blocks (kind, ...):
    heading   text
    stats     list of (label, value, sub)         - big "headline" numbers
    kv        title, list of (label, value, note) - aligned label / value lines
    table     title, headers, rows (strings), align (list of 'l'/'r'), name
    text      text, style   style: normal | note | good | bad | warn | formula | muted
    pre       text                                - monospaced text (reports, demos)
    chart     spec dict (see chart_* helpers)     - drawn in the window, listed as a table in the file
"""
import textwrap

from .util import csv_cell, pad_r, pad_l, now_text


class Notice(Exception):
    """Raised when a calculation cannot go on for an ordinary reason (no data, bad input...).
    The window shows the message in a small dialog instead of a result."""

    def __init__(self, message, title="Cannot continue"):
        Exception.__init__(self, message)
        self.message = message
        self.title = title


class Cancelled(Exception):
    """The user closed a question dialog: the action stops quietly."""


class Result:
    def __init__(self, title, subtitle="", file_base="Result", save_as=None, history=None):
        self.title = title
        self.subtitle = subtitle
        self.file_base = file_base       # start of the file name when saved
        self.save_as = save_as           # 'txt' (a report), 'csv' (a table) or None = decide from the content
        self.blocks = []
        self.saved_path = ""             # filled in when the result was saved

    # ---------------------------------------------------------------- building
    def heading(self, text):
        self.blocks.append(("heading", text))
        return self

    def stats(self, items):
        norm = []
        for i in items:
            i = tuple(i) + ("",) * (3 - len(i))
            norm.append((str(i[0]), str(i[1]), str(i[2])))
        self.blocks.append(("stats", norm))
        return self

    def kv(self, rows, title=""):
        norm = []
        for r in rows:
            r = tuple(r) + ("",) * (3 - len(r))
            norm.append((str(r[0]), str(r[1]), str(r[2])))
        self.blocks.append(("kv", title, norm))
        return self

    def table(self, headers, rows, title="", align=None, name="Table"):
        rows = [[str(c) for c in r] for r in rows]
        if align is None:
            align = ["l"] + ["r"] * (len(headers) - 1)
        self.blocks.append(("table", title, [str(h) for h in headers], rows, align, name))
        return self

    def text(self, text, style="normal"):
        self.blocks.append(("text", str(text), style))
        return self

    def note(self, text):
        return self.text(text, "note")

    def formula(self, text):
        return self.text(text, "formula")

    def pre(self, text):
        self.blocks.append(("pre", str(text)))
        return self

    def chart(self, spec):
        self.blocks.append(("chart", spec))
        return self

    # ---------------------------------------------------------------- reading
    def tables(self):
        return [b for b in self.blocks if b[0] == "table"]

    def has_table(self):
        return len(self.tables()) > 0

    def file_kind(self):
        """'csv' or 'txt': the kind of file this result is saved as."""
        if self.save_as:
            return self.save_as
        return "csv" if self.only_table() else "txt"

    def only_table(self):
        """True when the result is just a table (so it is saved as a CSV file)."""
        return len(self.tables()) >= 1 and all(b[0] in ("table", "heading") for b in self.blocks)

    # ---------------------------------------------------------------- plain text (report file)
    def to_text(self, width=78):
        out = []
        bar = "=" * width
        out.append(bar)
        out.append(self.title.center(width).rstrip())
        if self.subtitle:
            out.append(self.subtitle.center(width).rstrip())
        out.append(bar)
        out.append("Generated: " + now_text())
        for b in self.blocks:
            kind = b[0]
            out.append("")
            if kind == "heading":
                out.append(b[1].upper())
                out.append("-" * min(width, max(8, len(b[1]))))
            elif kind == "stats":
                for label, value, sub in b[1]:
                    line = "  %-34s %s" % (label, value)
                    if sub:
                        line += "   (%s)" % sub
                    out.append(line)
            elif kind == "kv":
                if b[1]:
                    out.append(b[1])
                    out.append("-" * min(width, max(8, len(b[1]))))
                lw = min(44, max([len(r[0]) for r in b[2]] + [10]))
                vw = max([len(r[1]) for r in b[2]] + [4])
                for label, value, note in b[2]:
                    line = "  %s  %s" % (pad_r(label, lw), pad_l(value, vw))
                    if note:
                        line += "   " + note
                    out.append(line)
            elif kind == "table":
                out.extend(_table_text(b[1], b[2], b[3], b[4]))
            elif kind == "text":
                text, style = b[1], b[2]
                prefix = {"formula": "  ", "note": "Note: ", "warn": "Warning: "}.get(style, "")
                for para in text.split("\n"):
                    if not para.strip():
                        out.append("")
                        continue
                    out.extend(textwrap.wrap(prefix + para, width=width, subsequent_indent="  " if prefix else "")
                               or [""])
            elif kind == "pre":
                out.extend(b[1].split("\n"))
            elif kind == "chart":
                spec = b[1]
                if spec.get("text"):
                    out.extend(spec["text"].split("\n"))
        out.append("")
        out.append(bar)
        return "\n".join(out) + "\n"

    # ---------------------------------------------------------------- CSV (table file)
    def to_csv(self):
        lines = []
        tabs = self.tables()
        for n, (_k, title, headers, rows, _a, _name) in enumerate(tabs):
            if n > 0:
                lines.append("")
            if len(tabs) > 1 and title:
                lines.append(csv_cell(title))
            lines.append(",".join(csv_cell(h) for h in headers))
            for r in rows:
                lines.append(",".join(csv_cell(c) for c in r))
        return "\n".join(lines) + "\n"


def _table_text(title, headers, rows, align):
    out = []
    if title:
        out.append(title)
    widths = [len(h) for h in headers]
    for r in rows:
        for i, c in enumerate(r):
            if len(c) > widths[i]:
                widths[i] = len(c)
    total = sum(widths) + 2 * len(widths)
    out.append("-" * total)

    def fmt(cells):
        parts = []
        for i, c in enumerate(cells):
            parts.append(pad_l(c, widths[i]) if align[i] == "r" else pad_r(c, widths[i]))
        return "  ".join(parts).rstrip()
    out.append(fmt(headers))
    out.append("-" * total)
    if not rows:
        out.append("(no rows)")
    for r in rows:
        out.append(fmt(r))
    out.append("-" * total)
    return out


# ------------------------------------------------------------------------------------ chart specs
def chart_lines(title, x_labels, series, unit="", text=""):
    """series: list of dicts {name, values (list, None = gap), forecast_from (index or None)}."""
    return {"kind": "line", "title": title, "x": [str(x) for x in x_labels], "series": series, "unit": unit,
            "text": text}


def chart_bars(title, labels, values, unit="", text=""):
    """Bars (negative values go below the zero line)."""
    return {"kind": "bar", "title": title, "labels": [str(x) for x in labels], "values": list(values), "unit": unit,
            "text": text}


def chart_scatter(title, xs, ys, labels, fit=None, x_name="x", y_name="y", text=""):
    """Scatter plot with an optional regression line fit = (a, b)."""
    return {"kind": "scatter", "title": title, "xs": list(xs), "ys": list(ys), "labels": [str(x) for x in labels],
            "fit": fit, "x_name": x_name, "y_name": y_name, "text": text}
