"""themes.py - six colour themes. Only the colours differ between themes, never the layout.
Every theme passes a contrast check (tests/test_gui_themes.py): body text >= 7:1, button text >= 4.5:1."""


def _rgb(h):
    h = h.lstrip("#")
    return int(h[0:2], 16), int(h[2:4], 16), int(h[4:6], 16)


def mix(a, b, t):
    """a moved a fraction t towards b."""
    ra, ga, ba = _rgb(a)
    rb, gb, bb = _rgb(b)
    return "#%02X%02X%02X" % (round(ra + (rb - ra) * t), round(ga + (gb - ga) * t), round(ba + (bb - ba) * t))


def luminance(h):
    def ch(v):
        v /= 255.0
        return v / 12.92 if v <= 0.03928 else ((v + 0.055) / 1.055) ** 2.4
    r, g, b = _rgb(h)
    return 0.2126 * ch(r) + 0.7152 * ch(g) + 0.0722 * ch(b)


def contrast(a, b):
    la, lb = luminance(a), luminance(b)
    hi, lo = max(la, lb), min(la, lb)
    return (hi + 0.05) / (lo + 0.05)


def make_theme(name, primary, bg, card, text, series, dark=False, accent=None):
    """One theme = one set of colours (the original MacroLens themes). Only colours differ - never the layout."""
    wh = "#FFFFFF"
    t = {"name": name, "dark": dark}
    t["primary"] = primary
    t["side"] = primary
    t["side_hi"] = mix(primary, wh, 0.14) if luminance(primary) < 0.12 else mix(primary, "#000000", 0.18)
    t["side_text"] = "#F1F5F2"
    t["side_mute"] = mix(primary, wh, 0.95)
    t["top"] = primary
    t["top_chip"] = mix(primary, wh, 0.12)
    t["bg"] = bg
    t["card"] = card
    t["text"] = text
    t["muted"] = mix(text, bg, 0.30)
    t["border"] = mix(bg, text, 0.14)
    t["accent"] = accent or primary
    t["accent_hi"] = mix(accent or primary, wh, 0.14)
    t["on_accent"] = "#FFFFFF"
    base = primary if not dark else wh
    t["tile"] = mix(card, base, 0.08)
    t["tile_hi"] = mix(card, base, 0.16)
    t["icon_bg"] = mix(card, base, 0.17)
    t["icon_fg"] = primary if not dark else "#DADCF5"
    t["head"] = primary if not dark else "#E6E8F8"
    t["series"] = series
    t["row_alt"] = mix(card, base, 0.05)
    t["formula_bg"] = mix(card, base, 0.10)
    t["good"] = "#1E6B45" if not dark else "#7FD8A8"
    t["bad"] = "#A32A22" if not dark else "#FF8A80"
    t["warn"] = t["bad"]
    t["logo_hi"] = mix(primary, wh, 0.92)
    t["logo_lo"] = mix(primary, wh, 0.5)
    t["wave1"] = mix(primary, wh, 0.07)
    t["wave2"] = mix(primary, wh, 0.035)
    t["error"] = "#B3261E" if not dark else "#FF8A80"
    return t


_DEFS = [
    ("Margalla Mist", "#1F4D3A", "#F6F1E4", "#FBF8EF", "#1B2A22", ("#2E7D5B", "#2B4C8C", "#C9972B"), False, None, "#1F4D3A"),
    ("Institutional Blue", "#1D3F73", "#F3F4F1", "#FAFAF7", "#17233A", ("#1D3F73", "#2E7D5B", "#C9972B"), False, None, "#1D3F73"),
    ("Ivory Press", "#7A2E3A", "#F8F2E6", "#FCF8EF", "#2A1C1E", ("#7A2E3A", "#2B4C8C", "#B58A2A"), False, None, "#7A2E3A"),
    ("Sage Calm", "#4F7A5E", "#F2F4EC", "#FAFBF6", "#1F2B23", ("#4F7A5E", "#3C6A8E", "#C08A2E"), False, None, "#7FA68A"),
    ("Indigo Night", "#262B66", "#14172E", "#1D2146", "#E8E9F6", ("#5BC49A", "#8AA6FF", "#E3B94F"), True, "#3B44B5", "#4A3F85"),
    ("Graphite", "#3A3F44", "#EEEEEB", "#F8F8F6", "#202326", ("#3A3F44", "#2B6A8E", "#B7862B"), False, None, "#555A5F"),
]
THEMES = {}
for _n, _p, _b, _c, _t, _s, _d, _a, _dot in _DEFS:
    THEMES[_n] = make_theme(_n, _p, _b, _c, _t, _s, _d, _a)
    THEMES[_n]["dot"] = _dot
DEFAULT_THEME = "Margalla Mist"


def contrast_report(t):
    """(label, ratio, minimum) for the important colour pairs of a theme."""
    return [("text on page", contrast(t["text"], t["bg"]), 7.0),
            ("text on card", contrast(t["text"], t["card"]), 7.0),
            ("muted on card", contrast(t["muted"], t["card"]), 4.5),
            ("sidebar text", contrast(t["side_text"], t["side"]), 4.4),
            ("sidebar muted", contrast(t["side_mute"], t["side"]), 4.0),
            ("active menu text", contrast(t["side_text"], t["side_hi"]), 4.5),
            ("button text", contrast(t["on_accent"], t["accent"]), 4.5),
            ("button text (hover)", contrast(t["on_accent"], t["accent_hi"]), 3.0),
            ("heading on card", contrast(t["head"], t["card"]), 4.5),
            ("good on card", contrast(t["good"], t["card"]), 4.5),
            ("bad on card", contrast(t["bad"], t["card"]), 4.5)]
