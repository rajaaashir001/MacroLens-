"""util.py - small helpers: number parsing, number formatting, text padding, time stamps."""
import re
import time

_BAD_WORDS = ("nan", "inf", "infinity")


_SUFFIX = {"k": 1e3, "thousand": 1e3, "m": 1e6, "mn": 1e6, "million": 1e6, "b": 1e9, "bn": 1e9, "billion": 1e9,
           "t": 1e12, "tn": 1e12, "trillion": 1e12}


def parse_number(text):
    """Text -> float, or None if it is not a valid number.
    Spaces and thousands commas are accepted ("1,250,000"); so are the shortcuts 12.5m, 2.3bn, 31.8tn; nan / inf / underscores are not."""
    if text is None:
        return None
    s = str(text).strip().replace(" ", "")
    if not s:
        return None
    mult = 1.0
    m = re.fullmatch(r"([+-]?[\d,]*\.?\d+)(thousand|k|million|mn|m|billion|bn|b|trillion|tn|t)", s, re.I)
    if m:                                  # 12.5m / 2.3bn / 31.8tn : typing shortcuts for big rupee amounts
        s = m.group(1)
        mult = _SUFFIX[m.group(2).lower()[0] if m.group(2).lower() in ("k", "m", "b", "t") else m.group(2).lower()]
    if "," in s:
        # only accept commas used as thousands separators: 1,234 / 12,345,678.9
        if not re.fullmatch(r"[+-]?\d{1,3}(,\d{3})+(\.\d+)?", s):
            return None
        s = s.replace(",", "")
    if "_" in s or s.lower().lstrip("+-") in _BAD_WORDS:
        return None
    try:
        v = float(s)
    except ValueError:
        return None
    if v != v or v in (float("inf"), float("-inf")):
        return None
    return round(v * mult, 2) if mult != 1.0 else v


def parse_int(text):
    v = parse_number(text)
    if v is None or v != int(v):
        return None
    return int(v)


def clean_name(s):
    """Commas separate the fields of our data files, so a typed name must not contain one."""
    return str(s).replace(",", " ").replace("\n", " ").replace("\r", " ").strip()


def split_csv(line):
    return [p.strip() for p in line.split(",")]


# ------------------------------------------------------------------ number -> text
def num(v, decimals=2):
    """Number for the screen: thousands separators and fixed decimals (-0.00 is shown as 0.00)."""
    s = "{:,.{d}f}".format(v, d=decimals)
    if s.startswith("-") and float(s.replace(",", "")) == 0:
        s = s[1:]
    return s


_TIERS = ((1e12, "trillion"), (1e9, "billion"), (1e6, "million"))


def money(v, decimals=2):
    """Rupee amount for the screen. Below 1,000 the plain number; thousands with separators (12,000);
    from one million up it is shortened: 1.20 million, 2.30 billion, 31.80 trillion."""
    a = abs(v)
    if a < 1000:
        return num(v, decimals)
    if a < 1e6 and round(a, 2) < 1e6:
        return num(v, 0 if float(round(v, 2)).is_integer() else decimals)
    for i, (size, word) in enumerate(_TIERS):
        if a >= size:
            if round(a / size, decimals) >= 1000 and i > 0:      # 999.999 million is shown as 1.00 billion
                size, word = _TIERS[i - 1]
            return "%s %s" % (num(v / size, decimals), word)
    return num(v, decimals)


def num_raw(v):
    """Number for data files (no separators, enough digits)."""
    return "%.10g" % v


def int_text(v):
    return str(int(v))


def num_or_na(ok, v, decimals=2):
    return num(v, decimals) if ok else "N/A"


def pct(v, decimals=2):
    return num(v, decimals) + " %"


def pct_text(ok, part, whole):
    """part / whole as a percentage text, 'N/A' when it cannot be calculated."""
    if not ok or whole == 0:
        return "N/A"
    return num(part / whole * 100.0) + " %"


def signed_term(b):
    """'+ 1.2345' or '- 1.2345' so a negative slope does not print as '+ -1.2345'."""
    if b < 0:
        return "- " + num(-b, 4)
    return "+ " + num(b, 4)


def pad_r(s, width):
    s = str(s)
    return s + " " * (width - len(s)) if len(s) < width else s


def pad_l(s, width):
    s = str(s)
    return " " * (width - len(s)) + s if len(s) < width else s


def now_text():
    return time.strftime("%d-%b-%Y %H:%M")


def file_stamp():
    return time.strftime("%Y%m%d_%H%M%S")


def looks_numeric(cell):
    return re.fullmatch(r"-?[\d,]+(\.\d+)?( ?%)?", str(cell).strip()) is not None


def csv_cell(cell):
    """A table cell for a CSV file: numbers lose thousands commas and the % sign; text is quoted if needed."""
    s = str(cell)
    if looks_numeric(s):
        s = s.replace(",", "").replace("%", "").strip()
    if any(ch in s for ch in ',"\n'):
        s = '"' + s.replace('"', '""') + '"'
    return s
