"""an_intl.py - Module 6: International Comparison (the only module that is not about Pakistan).
Countries come from a CSV file you provide (e.g. World Bank figures): country,<metric 1>,<metric 2>,...
They are kept for this session only and never mix with the Pakistan data."""
from .algorithms import sort_list
from .result import Result, Notice, chart_bars
from .util import num, parse_number, split_csv, clean_name

SAMPLE_CSV = ("country,GDP per capita (US$),Inflation (%),Unemployment (%)\n"
              "Pakistan,1500,12.6,5.5\nIndia,2480,5.4,4.2\nBangladesh,2530,9.0,5.1\nSri Lanka,3830,17.4,5.0\n"
              "China,12700,0.2,5.2\nTurkey,13100,53.9,9.4\n")


class _Row:
    def __init__(self, name, vals):
        self.name, self.vals = name, vals


def load_countries(ctx, path):
    try:
        with open(path, encoding="utf-8-sig") as f:
            lines = [ln for ln in f.read().splitlines() if ln.strip()]
    except (OSError, UnicodeDecodeError) as e:
        raise Notice("Could not open '%s'.\n%s" % (path, e), "File error")
    if len(lines) < 2:
        raise Notice("The file needs a header line and at least one country.", "Empty file")
    head = split_csv(lines[0])
    if len(head) < 2:
        raise Notice("Line 1 must be: country,metric1,metric2,...", "Wrong format")
    rows, bad = [], []
    for no, ln in enumerate(lines[1:], 2):
        p = split_csv(ln)
        name = clean_name(p[0]) if p else ""
        vals = [parse_number(x) if i < len(p) else None for i, x in enumerate(p[1:len(head)] + [""] * (len(head) - len(p)))]
        if not name or all(v is None for v in vals):
            bad.append(no)
            continue
        rows.append(_Row(name, vals))
    if not rows:
        raise Notice("No valid country line was found.", "Nothing loaded")
    ctx.store.intl = (head[1:], rows)
    res = Result("Countries Loaded", path, "Intl_Loaded")
    res.stats([("Countries", str(len(rows)), ""), ("Metrics", str(len(head) - 1), ""), ("Lines skipped", str(len(bad)), "")])
    res.table(["Country"] + head[1:], [[r.name] + ["N/A" if v is None else num(v) for v in r.vals] for r in rows],
              "Loaded data (session only)", name="Countries")
    return res


def metrics(ctx):
    d = getattr(ctx.store, "intl", None)
    return list(d[0]) if d else []


def compare(ctx, metric, order=1):
    d = getattr(ctx.store, "intl", None)
    if not d:
        raise Notice("No countries loaded yet. Use 'Load country data' first.", "No data")
    names, rows = d
    if not 0 <= metric < len(names):
        raise Notice("Choose a metric.", "Metric needed")
    have = [r for r in rows if r.vals[metric] is not None]
    if not have:
        raise Notice("No country has a value for %s." % names[metric], "No values")
    asc = sort_list(have, lambda a, b: a.vals[metric] < b.vals[metric])
    seq = asc if order == 0 else list(reversed(asc))
    res = Result("International Comparison", names[metric], "Intl_Compare")
    res.stats([("Highest", seq[0].name if order else seq[-1].name, ""), ("Lowest", seq[-1].name if order else seq[0].name, ""),
               ("Countries ranked", str(len(have)), "")])
    pak = [i for i, r in enumerate(seq) if r.name.lower() == "pakistan"]
    res.table(["Rank", "Country", names[metric]], [[str(i + 1), r.name, num(r.vals[metric])] for i, r in enumerate(seq)],
              "Ranking (%s first)" % ("lowest" if order == 0 else "highest"), name="Comparison")
    res.chart(chart_bars(names[metric], [r.name for r in seq], [r.vals[metric] for r in seq], ""))
    if pak:
        res.text("Pakistan ranks %d of %d on this measure." % (pak[0] + 1, len(seq)), "good")
    res.note("Sorted with the hand-written merge sort. Figures are exactly as loaded from your file.")
    ctx.history("International comparison", names[metric], "%d countries" % len(seq))
    return res
