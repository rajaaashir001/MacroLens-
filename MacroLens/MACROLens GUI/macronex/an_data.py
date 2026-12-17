"""an_data.py - Module 7: Data Management (browse tables, completeness, edit inputs, delete, undo, CSV, search, save)."""
from .an_gdp import opt, year_details
from .models import (NCOMP, COMP_NAME, NFIELDS, FIELD_NAME, FIELD_MIN, FIELD_MAX, FIELD_MIN_INCLUSIVE, field_ok,
                     field_range_text, F_POP, F_UNEMP, F_CPI, F_TAX, F_TRANS, F_GOVREV, F_GOVEXP, F_INTEREST,
                     SRC_MANUAL, SRC_CUSTOM, SRC_PBS, YEAR_MIN, YEAR_MAX)
from .result import Result, Notice, Cancelled
from .structures import Queue
from .algorithms import sort_list
from .util import money, num, parse_number, split_csv, clean_name

TABLE_NAMES = ["Nominal GDP", "Real GDP", "Deflator and growth", "Population and per capita", "CPI and inflation",
               "National saving", "Government finance", "Unemployment and interest rate",
               "Sector entries (read-only)", "Custom CPI basket (read-only)"]
_MODE = ["none", "full", "by item"]


def _val(v):
    return "N/A" if v is None else money(v)


def browse_table(ctx, which):
    """which = 0..9 (index into TABLE_NAMES). Returns a Result holding ONE table."""
    st, c = ctx.store, ctx.calc
    ys = st.years()
    sc = st.scale_label
    rows = []
    if which == 0:
        title, heads = "Nominal GDP (%s)" % sc, ["Year", "Entry mode", "Nominal GDP (calc)", "Per capita (calc)"]
        for y in ys:
            r = st.find(y)
            rows.append([str(y), _MODE[r.nom_mode], _val(c.nominal_gdp(y)[0]), _val(c.per_capita(y, 0)[0])])
    elif which == 1:
        title, heads = "Real GDP (%s)" % sc, ["Year", "Entry mode", "Base year", "Real GDP (calc)"]
        for y in ys:
            r = st.find(y)
            rows.append([str(y), _MODE[r.real_mode], str(r.real_base) if r.real_base > 0 else "N/A", _val(c.real_gdp(y)[0])])
    elif which == 2:
        title, heads = "Deflator and growth", ["Year", "Deflator (calc)", "Nominal growth % (calc)", "Real growth % (calc)"]
        for y in ys:
            rows.append([str(y), _val(c.deflator_of(y)[0]), _val(c.gdp_growth(y, 0)[0]), _val(c.gdp_growth(y, 1)[0])])
    elif which == 3:
        title, heads = "Population and per capita GDP", ["Year", "Population (millions)", "Per capita (calc)"]
        for y in ys:
            r = st.find(y)
            rows.append([str(y), num(r.f[F_POP].v) if r.f[F_POP].has else "N/A", _val(c.per_capita(y, 0)[0])])
    elif which == 4:
        title, heads = "CPI and inflation", ["Year", "CPI", "CPI inflation % (calc)", "Kind"]
        for y in ys:
            v, _, src = c.cpi_of_src(y)
            kind = "-" if v is None else {SRC_MANUAL: "manual", SRC_CUSTOM: "custom", SRC_PBS: "PBS"}.get(src, "-")
            rows.append([str(y), _val(v), _val(c.cpi_inflation(y)[0]), kind])
    elif which == 5:
        title, heads = "National saving (%s)" % sc, ["Year", "Private saving (calc)", "Public saving (calc)",
                                                     "National saving (calc)", "Saving rate % (calc)"]
        for y in ys:
            s, _ = c.national_saving(y)
            rows.append([str(y)] + ([money(s.private_saving), money(s.public_saving), money(s.national_saving), money(s.rate)]
                                    if s else ["N/A"] * 4))
    elif which == 6:
        title, heads = "Government finance (%s)" % sc, ["Year", "Tax revenue", "Transfers", "Govt revenue",
                                                        "Govt expenditure (override)"]
        for y in ys:
            r = st.find(y)
            rows.append([str(y)] + [money(r.f[f].v) if r.f[f].has else "N/A" for f in (F_TAX, F_TRANS, F_GOVREV, F_GOVEXP)])
    elif which == 7:
        title, heads = "Unemployment and interest rate", ["Year", "Unemployment %", "Nominal interest rate %"]
        for y in ys:
            r = st.find(y)
            rows.append([str(y)] + [money(r.f[f].v) if r.f[f].has else "N/A" for f in (F_UNEMP, F_INTEREST)])
    elif which == 8:
        title, heads = "Sector entries (edit them in GDP Management)", ["Year", "Type", "Component", "Sector", "Price",
                                                                         "Quantity", "Value"]
        for y in ys:
            r = st.find(y)
            for mode in (0, 1):
                for comp in range(NCOMP):
                    for e in st.items(r, mode, comp):
                        rows.append([str(y), "nominal" if mode == 0 else "real", COMP_NAME[comp], e.sector,
                                     money(e.price), money(e.qty), money(e.value())])
    elif which == 9:
        title, heads = "Custom CPI basket (edit it in the CPI module)", ["Item", "Unit", "Q0 (user-defined)", "Base price",
                                                                        "Base year"]
        for b in st.basket:
            rows.append([b.name, b.unit or "-", money(b.qty) if b.qty > 0 else "N/A", money(b.base_price), str(st.basket_base)])
    else:
        raise Notice("Choose a table.", "Table needed")
    res = Result(title, "View only. Columns marked 'calc' are calculated.", "Table_" + TABLE_NAMES[which].replace(" ", "_"))
    if not rows:
        res.note("Nothing to show yet - no data has been entered for this table.")
    res.table(heads, rows, title, name=TABLE_NAMES[which])
    return res


def _bn(v):
    """Billions with one decimal, e.g. 33,320.0 (keeps the year columns the same width)."""
    return "N/A" if v is None else "{:,.1f}".format(v / 1e9)


def _grid(title, row_names, years, cell, widths_first=34, col=11):
    """A fixed-width text grid: one row per name, one column per year. cell(name, year) -> text."""
    from .util import pad_r, pad_l
    lines = [title, pad_r("", widths_first) + "".join(pad_l(str(y), col) for y in years)]
    for n in row_names:
        lines.append(pad_r(n[:widths_first - 1], widths_first) + "".join(pad_l(cell(n, y), col) for y in years))
    return "\n".join(lines)


def full_data(ctx):
    """All stored data for every year in one sorted report (years sorted with the hand-written merge sort)."""
    from .models import PBS_ITEMS, GROUP_NAME
    st, c = ctx.store, ctx.calc
    ys = sort_list(ctx.need_any_data(), lambda a, b: a < b)
    sc = st.scale_label
    res = Result("Full Data: All Years", "Everything stored in the portal, one row per year, sorted by year "
                 "(merge sort). Columns marked 'calc' are calculated.", "FullData", save_as="txt")
    res.stats([("Years stored", str(len(ys)), ""), ("First year", str(ys[0]), ""), ("Last year", str(ys[-1]), "")])

    res.heading("1. GDP overview (%s)" % sc)
    rows = []
    for y in ys:
        rows.append([str(y), _val(c.nominal_gdp(y)[0]), _val(c.real_gdp(y)[0]), _val(c.deflator_of(y)[0]),
                     _val(c.gdp_growth(y, 0)[0]), _val(c.gdp_growth(y, 1)[0]), _val(c.per_capita(y, 0)[0])])
    res.table(["Year", "Nominal GDP", "Real GDP", "Deflator", "Nominal growth %", "Real growth %", "Per capita"], rows,
              "GDP overview", name="Overview")

    res.heading("2. Prices and inflation")
    rows = []
    for y in ys:
        v, _, src = c.cpi_of_src(y)
        kind = "-" if v is None else {SRC_MANUAL: "manual", SRC_CUSTOM: "custom", SRC_PBS: "PBS"}.get(src, "-")
        rows.append([str(y), _val(v), kind, _val(c.cpi_inflation(y)[0]), _val(c.deflator_inflation(y)[0])])
    res.table(["Year", "CPI", "CPI kind", "CPI inflation %", "Deflator inflation %"], rows, "Prices and inflation",
              name="Prices")

    res.heading("3. Population, unemployment and interest rate")
    rows = []
    for y in ys:
        r = st.find(y)
        rows.append([str(y)] + [money(r.f[f].v) if r.f[f].has else "N/A" for f in (F_POP, F_UNEMP, F_INTEREST)])
    res.table(["Year", "Population (millions)", "Unemployment %", "Interest rate %"], rows, "People and rates", name="People")

    res.heading("4. Government finance and national saving (%s)" % sc)
    rows = []
    for y in ys:
        r = st.find(y)
        s, _ = c.national_saving(y)
        rows.append([str(y)] + [money(r.f[f].v) if r.f[f].has else "N/A" for f in (F_TAX, F_TRANS, F_GOVREV, F_GOVEXP)]
                    + [money(s.national_saving) if s else "N/A", money(s.rate) if s else "N/A"])
    res.table(["Year", "Tax", "Transfers", "Govt revenue", "Govt expenditure", "National saving", "Saving rate %"], rows,
              "Government finance and saving", name="Government")

    for mode, mname in ((0, "Nominal"), (1, "Real")):
        res.heading("5. %s GDP by sector (%s)" % (mname, sc))
        for comp in range(NCOMP):
            names, vals = [], {}
            for y in ys:
                r = st.find(y)
                if st.mode_of(r, mode) != 2:
                    continue
                for e in st.items(r, mode, comp):
                    if e.sector not in names:
                        names.append(e.sector)
                    vals[(e.sector, y)] = vals.get((e.sector, y), 0.0) + e.value()
            if not names:
                continue
            names = sort_list(names, lambda a, b: a.lower() < b.lower())

            def cell(n, y, vals=vals):
                return _bn(vals[(n, y)]) if (n, y) in vals else "-"
            text = _grid("%s - %s (billion)" % (mname, COMP_NAME[comp]), names + ["TOTAL"], ys,
                         lambda n, y, cell=cell, comp=comp, mode=mode: (
                             _bn(c.comp_total(st.find(y), mode, comp)) if n == "TOTAL" else cell(n, y)))
            res.pre(text)

    if st.pbs_base_year and st.pbs_base.size() > 0:
        res.heading("6. PBS item prices (base year %d)" % st.pbs_base_year)
        by = {}
        for y in ys:
            for p in st.find(y).pbs_prices:
                by[(p.idx, y)] = p.price
        base = {p.idx: p.price for p in st.pbs_base}
        idxs = sort_list(list(base.keys()), lambda a, b: a < b)
        names = ["%d. %s" % (i + 1, PBS_ITEMS[i][1]) for i in idxs]
        lookup = dict(zip(names, idxs))
        res.pre(_grid("PBS item prices (base year %d in its own column)" % st.pbs_base_year, names, ys,
                      lambda n, y: money(base[lookup[n]]) if y == st.pbs_base_year else
                      (money(by[(lookup[n], y)]) if (lookup[n], y) in by else "-"), widths_first=46))
    if st.basket.size() > 0:
        res.heading("7. Custom CPI basket prices (base year %d)" % st.basket_base)
        by = {}
        for y in ys:
            for p in st.find(y).basket_prices:
                by[(p.name, y)] = p.price
        names = [b.name for b in st.basket]
        bp = {b.name: b.base_price for b in st.basket}
        res.pre(_grid("Basket prices", names, ys,
                      lambda n, y: money(bp[n]) if y == st.basket_base else (money(by[(n, y)]) if (n, y) in by else "-")))
    res.note("Printed values come from the stored entries; '-' or N/A means that value was not entered for that year.")
    return res


def completeness(ctx):
    st, c = ctx.store, ctx.calc
    ys = ctx.need_any_data()
    ok = lambda b: "ok" if b else "MISSING"
    rows = []
    for y in ys:
        r = st.find(y)
        rows.append([str(y), ok(c.nominal_gdp(y)[0] is not None), ok(c.real_gdp(y)[0] is not None), ok(r.f[F_POP].has),
                     ok(c.cpi_of(y)[0] is not None), ok(r.f[F_UNEMP].has), ok(r.f[F_TAX].has and r.f[F_TRANS].has),
                     ok(r.f[F_GOVREV].has)])
    res = Result("Completeness Check", "ok = available, MISSING = still to be entered", "Completeness")
    missing = sum(row.count("MISSING") for row in rows)
    res.stats([("Years stored", str(len(ys)), ""), ("Missing items", str(missing), "")])
    res.table(["Year", "Nominal GDP", "Real GDP", "Population", "CPI", "Unemployment", "Tax+Transfers", "Govt revenue"],
              rows, "Completeness", name="Completeness")
    return res


def edit_field(ctx, field, year, action, value=None):
    """action 0 = add/update, 1 = delete. Returns a message."""
    st = ctx.store
    year = ctx.need_year(year)
    r = st.find(year)
    if action == 1:
        if r is None or not r.f[field].has:
            raise Notice("Nothing to delete: %s is not entered for %d." % (FIELD_NAME[field], year), "Nothing to delete")
        st.clear_field(r, field)
        return "%s for %d deleted (Undo is available)." % (FIELD_NAME[field], year)
    if field == F_CPI and r is not None and ctx.calc.year_has_item_prices(r):
        raise Notice("%d already has item prices; a manual CPI is never mixed with a calculated one." % year, "Not allowed")
    if value is None or not field_ok(field, value):
        raise Notice("%s must be in the range %s." % (FIELD_NAME[field], field_range_text(field)), "Invalid value")
    st.set_field(st.get_or_create(year), field, value)
    return "%s for %d saved: %s" % (FIELD_NAME[field], year, money(value))


def delete_year(ctx, year):
    year = ctx.need_year(year)
    if ctx.store.find(year) is None:
        raise Notice("No data is stored for %d." % year, "No data")
    ctx.store.delete_year(year)
    ctx.history("Year deleted", str(year), "everything removed (undo possible)")
    return "Year %d deleted. You can still use Undo." % year


def undo(ctx):
    done, msg = ctx.store.undo_last()
    return done, msg


def load_csv(ctx, dataset, path, real_base=0):
    """dataset 0..NFIELDS-1 = a simple input, NFIELDS = nominal GDP (full), NFIELDS+1 = real GDP (full).
    Every line goes into a QUEUE first; then lines are taken out first-in-first-out, checked and loaded."""
    st = ctx.store
    if not 0 <= dataset <= NFIELDS + 1:
        raise Notice("Choose which data the file holds.", "Data type needed")
    if dataset == NFIELDS + 1 and not (YEAR_MIN <= (real_base or 0) <= YEAR_MAX):
        raise Notice("Enter the base year of the real GDP values.", "Base year needed")
    try:
        with open(path, encoding="utf-8-sig") as f:
            text = f.read().splitlines()
    except (OSError, UnicodeDecodeError) as e:
        raise Notice("Could not open '%s'.\n%s" % (path, e), "File error")
    waiting = Queue()
    for no, line in enumerate(text, 1):
        if line.strip():
            waiting.enqueue((no, line))
    queued = waiting.size()
    loaded = rejected = 0
    log = []
    while True:
        item = waiting.dequeue()
        if item is None:
            break
        no, line = item
        parts = split_csv(line)
        y = parse_number(parts[0]) if parts else None
        v = parse_number(parts[1]) if len(parts) > 1 else None
        if y is None or v is None:
            if no == 1:
                log.append("Line 1 skipped (header).")
                continue
            rejected += 1
            log.append("Line %d rejected: not in the form year,value." % no)
            continue
        if y != int(y) or not (YEAR_MIN <= y <= YEAR_MAX):
            rejected += 1
            log.append("Line %d rejected: year %s is not from %d to %d." % (no, num(y, 0), YEAR_MIN, YEAR_MAX))
            continue
        valid = field_ok(dataset, v) if dataset < NFIELDS else v > 0
        if not valid:
            rejected += 1
            log.append("Line %d rejected: value %s is outside the allowed range." % (no, money(v)))
            continue
        r = st.get_or_create(int(y))
        if dataset < NFIELDS:
            if dataset == F_CPI and ctx.calc.year_has_item_prices(r):
                rejected += 1
                log.append("Line %d rejected: %d already has item prices (no manual CPI is mixed in)." % (no, y))
                continue
            st.set_field(r, dataset, v)
        elif dataset == NFIELDS:
            st.set_mode(r, 0, 1, v, 0)
        else:
            st.set_mode(r, 1, 1, v, real_base)
        loaded += 1
    res = Result("CSV Load Finished", path, "CSV_Load")
    res.stats([("Lines read into queue", str(queued), ""), ("Loaded", str(loaded), "rows"), ("Rejected", str(rejected), "rows")])
    if loaded:
        before = st.tree.height()
        st.rebalance()
        res.text("BST rebalanced (median first): height %d -> %d." % (before, st.tree.height()))
    if log:
        res.pre("\n".join(log))
    ctx.history("CSV loaded from %s" % path, "queue", "%d loaded, %d rejected" % (loaded, rejected))
    return res


def find_year(ctx, year):
    year = ctx.need_year(year)
    if ctx.store.find(year) is None:
        raise Notice("No data is stored for %d." % year, "No data")
    res = Result("Year %d" % year, "Found with the hash table (index)", "Year_%d" % year)
    year_details(ctx, res, year)
    return res


def list_years(ctx):
    ys = ctx.need_any_data()
    res = Result("All Years in Order", "In-order walk of the binary search tree", "YearList")
    res.stats([("Years stored", str(len(ys)), ""), ("First", str(ys[0]), ""), ("Last", str(ys[-1]), ""),
               ("Tree height", str(ctx.store.tree.height()), "")])
    res.text(" ".join(map(str, ys)))
    return res


def save_now(ctx):
    if ctx.store.save():
        return True, "Data saved to %s." % ctx.store.path("economic_ledger.dat")
    return False, "Could not write the data file. Nothing was saved."


def set_scale_label(ctx, label):
    label = clean_name(label or "")
    if not label:
        raise Notice("Type a label such as 'Rs.'.", "Label needed")
    ctx.store.scale_label = label
    ctx.store.save_settings()
    return "Value label set to '%s'." % label
