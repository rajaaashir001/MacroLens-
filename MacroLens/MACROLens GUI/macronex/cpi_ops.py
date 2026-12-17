"""
cpi_ops.py - the data operations behind the PBS price window, the custom basket window and the GDP entry window.
They check the input and change the store. The windows only call these functions.
"""
from .models import (NCOMP, COMP_NAME, N_ITEMS, PBS_ITEMS, F_CPI, PbsPrice, PriceEntry, find_entry, items_of_group)
from .store import BasketItem
from .result import Notice
from .util import clean_name


# ======================================================================================= PBS prices
def _set_pbs(lst, idx, price):
    for p in lst:
        if p.cov == 0 and p.idx == idx:
            p.price = price
            return
    lst.insert_back(PbsPrice(0, idx, price))


def pbs_set_base_year(ctx, year):
    ctx.need_year(year)
    st = ctx.store
    st.pbs_base_year = year
    st.get_or_create(year)
    st.dirty = True


def pbs_set_price(ctx, year, idx, price, base=False):
    """Save one PBS price (base-year price when base=True, otherwise the price of 'year')."""
    if price is None or price <= 0:
        raise Notice("A price must be a number greater than 0.", "Invalid price")
    st = ctx.store
    target = st.pbs_base if base else st.get_or_create(year).pbs_prices
    _set_pbs(target, idx, price)
    st.dirty = True


def pbs_clear_price(ctx, year, idx, base=False):
    st = ctx.store
    target = st.pbs_base if base else st.get_or_create(year).pbs_prices
    pos = 0
    for p in target:
        if p.cov == 0 and p.idx == idx:
            target.remove_at(pos)
            st.dirty = True
            return True
        pos += 1
    return False


def pbs_price(ctx, year, idx, base=False):
    st = ctx.store
    if base:
        lst = st.pbs_base
    else:
        r = st.find(year)
        if r is None:
            return None
        lst = r.pbs_prices
    return ctx.calc.pbs_find(lst, idx)


def pbs_group_counts(ctx, year, g, base=False):
    """(items with a price, items in the group)"""
    ids = items_of_group(g)
    have = sum(1 for i in ids if pbs_price(ctx, year, i, base) is not None)
    return have, len(ids)


def allow_item_prices(ctx, year):
    """A manual CPI and item prices are never mixed in one year. Returns True when item prices may be entered
    (after asking to remove an existing manual CPI)."""
    r = ctx.store.get_or_create(year)
    if not r.f[F_CPI].has:
        return True
    if not ctx.ui.ask_yes("%d already holds a MANUALLY ENTERED CPI (%.2f). Item prices are not mixed with it.\n\n"
                          "Remove the manual CPI of %d so item prices can be used?" % (year, r.f[F_CPI].v, year),
                          "Manual CPI exists"):
        return False
    ctx.store.clear_field(r, F_CPI)
    return True


# ======================================================================================= custom basket
def custom_prices_exist(ctx):
    for y in ctx.store.years():
        if ctx.store.find(y).basket_prices.size() > 0:
            return True
    return False


def custom_set_base_year(ctx, year):
    ctx.need_year(year)
    ctx.store.basket_base = year
    ctx.store.get_or_create(year)
    ctx.store.dirty = True


def custom_add_item(ctx, name, unit, qty, base_price):
    name, unit = clean_name(name), clean_name(unit)
    if not name:
        raise Notice("Type the item name.", "Name needed")
    if ctx.store.find_basket_item(name) >= 0:
        raise Notice("'%s' is already in the basket." % name, "Duplicate item")
    if qty is None or qty <= 0 or base_price is None or base_price <= 0:
        raise Notice("The base quantity Q0 and the base price P0 must both be greater than 0.", "Invalid number")
    ctx.store.basket.insert_back(BasketItem(name, unit, qty, base_price))
    ctx.store.dirty = True


def custom_set_item(ctx, position, qty, base_price):
    if qty is None or qty <= 0 or base_price is None or base_price <= 0:
        raise Notice("The base quantity Q0 and the base price P0 must both be greater than 0.", "Invalid number")
    b = ctx.store.basket.get(position)
    b.qty = qty
    b.base_price = base_price
    ctx.store.dirty = True


def custom_delete_item(ctx, position):
    ctx.store.basket.remove_at(position)
    ctx.store.dirty = True


def custom_set_price(ctx, year, name, price):
    if price is None or price <= 0:
        raise Notice("A price must be a number greater than 0.", "Invalid price")
    r = ctx.store.get_or_create(year)
    for q in r.basket_prices:
        if q.name == name:
            q.price = price
            ctx.store.dirty = True
            return
    r.basket_prices.insert_back(PriceEntry(name, price))
    ctx.store.dirty = True


def custom_get_price(ctx, year, name):
    r = ctx.store.find(year)
    return None if r is None else ctx.calc.basket_price_of(r, name)


# ======================================================================================= GDP entry
def gdp_set_full(ctx, year, mode, amount, base=0):
    """Enter GDP as one full amount."""
    if amount is None or amount <= 0:
        raise Notice("The GDP amount must be greater than 0.", "Invalid amount")
    if mode == 1 and (base is None or base < 1960):
        raise Notice("Choose the base year of the real GDP (1960 - 2100).", "Base year needed")
    r = ctx.store.get_or_create(year)
    ctx.store.set_mode(r, mode, 1, amount, base if mode == 1 else 0)
    ctx.history(("NOMINAL" if mode == 0 else "REAL") + " GDP %d" % year, "entered in full", "%.2f" % amount)
    return r


def gdp_begin_items(ctx, year, mode, base=0):
    """Switch a year to 'by sector' entry (keeps the sectors already entered)."""
    if mode == 1 and (base is None or base < 1960):
        raise Notice("Choose the base year of the real GDP (1960 - 2100).", "Base year needed")
    r = ctx.store.get_or_create(year)
    if ctx.store.mode_of(r, mode) != 2 or (mode == 1 and r.real_base != base):
        ctx.store.set_mode(r, mode, 2, 0, base)
    return r


def gdp_add_sector(ctx, r, mode, comp, sector, price, qty):
    """Add a sector. For real GDP 'price' is None and the base-year price is looked up (or asked)."""
    sector = clean_name(sector)
    if not sector:
        raise Notice("Choose or type the sector.", "Sector needed")
    lst = ctx.store.items(r, mode, comp)
    if find_entry(lst, sector) >= 0:
        raise Notice("'%s' already exists for this year. Use Edit instead." % sector, "Duplicate sector")
    if mode == 1 and price is None:
        price = ctx.get_base_price(r.real_base, comp, sector)
    if price is None or price <= 0 or qty is None or qty <= 0:
        raise Notice("Price and quantity must both be greater than 0.", "Invalid number")
    ctx.store.add_entry(r, mode, comp, sector, price, qty)
    return price * qty


def gdp_update_sector(ctx, r, mode, comp, position, price, qty):
    if price is None or price <= 0 or qty is None or qty <= 0:
        raise Notice("Price and quantity must both be greater than 0.", "Invalid number")
    ctx.store.update_entry(r, mode, comp, position, price, qty)
    if mode == 1:
        ctx.store.save_base_price(r.real_base, comp, ctx.store.items(r, mode, comp).get(position).sector, price)


def gdp_delete_sector(ctx, r, mode, comp, position):
    ctx.store.delete_entry(r, mode, comp, position)


def gdp_mark_zero(ctx, r, mode, comp):
    if ctx.store.items(r, mode, comp).size() > 0:
        raise Notice("This component has sectors. Delete them first.", "Not allowed")
    ctx.store.mark_zero(r, mode, comp)


def gdp_fill_from_nominal(ctx, r, comp):
    """Real GDP: copy the sectors of this year's nominal data (nominal quantities, base-year prices)."""
    if r.nom_mode != 2 or r.nom_items[comp].size() == 0:
        raise Notice("This year has no nominal sector entries for this component.", "Nothing to copy")
    added = 0
    for e in r.nom_items[comp]:
        if find_entry(r.real_items[comp], e.sector) >= 0:
            continue
        price = ctx.get_base_price(r.real_base, comp, e.sector)
        ctx.store.add_entry(r, 1, comp, e.sector, price, e.qty)
        added += 1
    return added
