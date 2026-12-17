"""demo_data.py - clearly labelled ILLUSTRATIVE Pakistan-style data so every screen can be tried at once.
These are made-up round numbers for demonstration only - NOT official statistics."""
from .models import (COMP_C, COMP_I, COMP_G, COMP_X, COMP_M, F_POP, F_UNEMP, F_CPI, F_TAX, F_TRANS, F_GOVREV, F_INTEREST)

# year: (C, I, G, X, M) totals in Rs. billion (illustrative) - multiplied by 1e9 on load so the store holds plain rupees, population (m), unemployment %, CPI, tax, transfers, revenue, rate
_ROWS = {
    2018: (26000, 4500, 4200, 3200, 6100, 208.0, 5.8, 100.0, 3800, 600, 5100, 8.0),
    2019: (28500, 4300, 4600, 3500, 5900, 212.2, 6.0, 110.7, 4000, 650, 5500, 12.0),
    2020: (30800, 4100, 5000, 3300, 5700, 216.5, 6.9, 120.8, 4200, 800, 5700, 7.0),
    2021: (34500, 4800, 5400, 4000, 7400, 220.9, 6.3, 132.4, 5000, 900, 6700, 9.8),
    2022: (41500, 5500, 6200, 4900, 9300, 225.2, 6.3, 160.0, 6000, 1000, 7800, 14.8),
    2023: (53000, 6400, 7600, 6200, 10100, 229.5, 8.5, 203.0, 7200, 1300, 9400, 21.0),
    2024: (61000, 7100, 8600, 6900, 10800, 234.0, 7.1, 218.0, 8800, 1500, 11500, 15.0),
}
_SECT = {COMP_C: ("Households", "Non-profit"), COMP_I: ("Private investment", "Public investment"),
         COMP_G: ("Federal government", "Provincial government"), COMP_X: ("Goods exports", "Services exports"),
         COMP_M: ("Goods imports", "Services imports")}
_SPLIT = 0.8
B = 1e9                                           # Rs. billion -> Rs.
_DEFL = {2018: 100, 2019: 106, 2020: 113, 2021: 121, 2022: 141, 2023: 176, 2024: 194}   # illustrative GDP deflator


def load_demo(store):
    """Adds (or overwrites the same fields of) 2018-2024. Returns the number of years loaded."""
    for y, row in _ROWS.items():
        r = store.get_or_create(y)
        store.set_mode(r, 0, 2, 0, 0)
        for comp, total in zip((COMP_C, COMP_I, COMP_G, COMP_X, COMP_M), row[:5]):
            a, b = _SECT[comp]
            for sector, share in ((a, _SPLIT), (b, 1 - _SPLIT)):
                store.add_entry(r, 0, comp, sector, 1.0, round(total * share * B, 2))
        store.set_field(r, F_POP, row[5])
        store.set_field(r, F_UNEMP, row[6])
        store.set_field(r, F_CPI, row[7])
        store.set_field(r, F_TAX, row[8] * B)
        store.set_field(r, F_TRANS, row[9] * B)
        store.set_field(r, F_GOVREV, row[10] * B)
        store.set_field(r, F_INTEREST, row[11])
    # a full real GDP at 2018 prices for each year (nominal / illustrative deflator)
    for y, row in _ROWS.items():
        r = store.find(y)
        nominal = row[0] + row[1] + row[2] + row[3] - row[4]
        store.set_mode(r, 1, 1, round(nominal * B / (_DEFL[y] / 100.0), 2), 2018)
    store.rebalance()
    store.dirty = True
    return len(_ROWS)
