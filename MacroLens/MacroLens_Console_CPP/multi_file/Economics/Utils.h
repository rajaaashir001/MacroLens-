#pragma once
// Utils.h
// Small helper functions: reading input safely, text formatting, menus.
// Only basic input/output and string functions are used.


using std::string;
using std::cout;
using std::cin;
using std::endl;
using std::ostream;

// An "optional" number: has = false means the value is MISSING (never treated as zero).
struct Opt {
    bool has;
    double v;
    Opt() : has(false), v(0) {}
    void set(double x) { has = true; v = x; }
    void clear() { has = false; v = 0; }
};

// ---------------------------------------------------------------- text helpers
inline string trim(const string& s) {
    int start = 0;
    int end = (int)s.size() - 1;
    while (start <= end && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r' || s[start] == '\n')) start++;
    while (end >= start && (s[end] == ' ' || s[end] == '\t' || s[end] == '\r' || s[end] == '\n')) end--;
    return s.substr(start, end - start + 1);
}

// Commas are used as separators in our files, so a typed name must not contain one.
inline string cleanName(const string& s) {
    string r = s;
    for (int i = 0; i < (int)r.size(); i++) {
        if (r[i] == ',') r[i] = ' ';
    }
    return trim(r);
}

// Split a line at commas into separate pieces.
inline void splitCsv(const string& text, DynamicArray<string>& parts) {
    string piece = "";
    for (int i = 0; i < (int)text.size(); i++) {
        if (text[i] == ',') {
            parts.push_back(trim(piece));
            piece = "";
        } else {
            piece += text[i];
        }
    }
    parts.push_back(trim(piece));
}

// Convert text to a number by hand. Returns false if the text is not a valid number.
inline bool parseDouble(const string& text, double& out) {
    string s = trim(text);
    int n = (int)s.size();
    if (n == 0) return false;
    int i = 0;
    bool negative = false;
    if (s[i] == '-' || s[i] == '+') {
        negative = (s[i] == '-');
        i++;
    }
    double value = 0;
    bool digits = false;
    while (i < n && s[i] >= '0' && s[i] <= '9') {
        value = value * 10 + (s[i] - '0');
        digits = true;
        i++;
    }
    if (i < n && s[i] == '.') {
        i++;
        double place = 0.1;
        while (i < n && s[i] >= '0' && s[i] <= '9') {
            value = value + (s[i] - '0') * place;
            place = place / 10;
            digits = true;
            i++;
        }
    }
    double mult = 1;                 // typing shortcuts: 12.5m, 2.3bn, 31.8tn (also k, million, billion, trillion)
    if (digits && i < n) {
        string w;
        for (int j = i; j < n; j++) w += (char)tolower((unsigned char)s[j]);
        if (w == "k" || w == "thousand") mult = 1e3;
        else if (w == "m" || w == "mn" || w == "million") mult = 1e6;
        else if (w == "b" || w == "bn" || w == "billion") mult = 1e9;
        else if (w == "t" || w == "tn" || w == "trillion") mult = 1e12;
        else return false;
        i = n;
        value = (double)((long long)(value * mult * 100.0 + 0.5)) / 100.0;
    }
    if (!digits || i != n) return false;
    out = negative ? -value : value;
    return true;
}

// ---------------------------------------------------------------- number to text
inline string num(double v, int decimals = 2) {
    char buffer[64];
    snprintf(buffer, sizeof(buffer), "%.*f", decimals, v);
    string s = buffer;
    if (s == "-0.00") s = "0.00";
    return s;
}

// Rupee amount for the screen: plain below 1,000; 12,000 with a separator; from a million up it is
// shortened (1.20 million, 2.30 billion, 31.80 trillion).
inline string groupThousands(double v, int decimals) {
    char buffer[64];
    snprintf(buffer, sizeof(buffer), "%.*f", decimals, v);
    string s = buffer, sign, frac;
    if (!s.empty() && s[0] == '-') { sign = "-"; s = s.substr(1); }
    size_t dot = s.find('.');
    if (dot != string::npos) { frac = s.substr(dot); s = s.substr(0, dot); }
    string out;
    int count = 0;
    for (int i = (int)s.size() - 1; i >= 0; i--) {
        out.insert(out.begin(), s[i]);
        if (++count % 3 == 0 && i > 0) out.insert(out.begin(), ',');
    }
    return sign + out + frac;
}

inline string money(double v, int decimals = 2) {
    double a = v < 0 ? -v : v;
    if (a < 1000) return num(v, decimals);
    if (a < 1e6) {
        bool whole = (v == (double)(long long)v);
        return groupThousands(v, whole ? 0 : decimals);
    }
    const double size[3] = {1e12, 1e9, 1e6};
    const char* word[3] = {"trillion", "billion", "million"};
    for (int i = 0; i < 3; i++) {
        if (a >= size[i]) {
            int use = i;
            char probe[64];
            snprintf(probe, sizeof(probe), "%.*f", decimals, a / size[i]);
            if (i > 0 && atof(probe) >= 1000) use = i - 1;      // 999.999 million is shown as 1.00 billion
            return groupThousands(v / size[use], decimals) + " " + word[use];
        }
    }
    return num(v, decimals);
}

// Number for saving in files (keeps enough digits).
inline string numRaw(double v) {
    char buffer[64];
    snprintf(buffer, sizeof(buffer), "%.10g", v);
    return string(buffer);
}

inline string intText(int v) {
    return std::to_string(v);
}

// "N/A" when the value is missing.
inline string numOrNA(bool ok, double v, int decimals = 2) {
    if (!ok) return "N/A";
    return money(v, decimals);
}

// part / whole as a percentage text, "N/A" when it cannot be calculated.
inline string pctText(bool ok, double part, double whole) {
    if (!ok || whole == 0) return "N/A";
    return money(part / whole * 100.0) + " %";
}

inline string padR(const string& s, int width) {   // left aligned
    string r = s;
    while ((int)r.size() < width) r += ' ';
    return r;
}

inline string padL(const string& s, int width) {   // right aligned
    string r = s;
    while ((int)r.size() < width) r = " " + r;
    return r;
}

inline string rep(char c, int n) {
    string r = "";
    for (int i = 0; i < n; i++) r += c;
    return r;
}

inline string nowText() {
    time_t t = time(nullptr);
    struct tm* info = localtime(&t);
    char buffer[64];
    strftime(buffer, sizeof(buffer), "%d-%b-%Y %H:%M", info);
    return string(buffer);
}

inline string fileStamp() {
    time_t t = time(nullptr);
    struct tm* info = localtime(&t);
    char buffer[64];
    strftime(buffer, sizeof(buffer), "%Y%m%d_%H%M%S", info);
    return string(buffer);
}

// ---------------------------------------------------------------- reading input
// main.cpp sets this so unsaved data is saved if the input stream closes.
static void (*g_inputEndHook)() = nullptr;

inline string readLine() {
    string s;
    if (!std::getline(cin, s)) {
        cout << "\nInput ended. Closing the program.\n";
        if (g_inputEndHook != nullptr) g_inputEndHook();
        std::exit(0);
    }
    return s;
}

// Whole number between lo and hi (inclusive). Asks again if the input is wrong.
inline int readInt(const string& prompt, int lo, int hi) {
    while (true) {
        cout << prompt;
        string s = readLine();
        double d;
        if (parseDouble(s, d) && d == (int)d && d >= lo && d <= hi) return (int)d;
        cout << "  Please enter a whole number from " << lo << " to " << hi << ".\n";
    }
}

// Decimal number. loInclusive = true means lo itself is allowed.
inline double readNumber(const string& prompt, double lo, double hi, bool loInclusive) {
    while (true) {
        cout << prompt;
        string s = readLine();
        double d;
        if (parseDouble(s, d)) {
            bool lowOk = loInclusive ? (d >= lo) : (d > lo);
            if (lowOk && d <= hi) return d;
        }
        if (loInclusive) cout << "  Please enter a number from " << money(lo) << " to " << money(hi) << ".\n";
        else cout << "  Please enter a number greater than " << money(lo) << " (and at most " << money(hi) << ").\n";
    }
}

inline double readPositive(const string& prompt) {
    return readNumber(prompt, 0, 1e15, false);
}

inline double readNonNegative(const string& prompt) {
    return readNumber(prompt, 0, 1e15, true);
}

inline bool askYes(const string& prompt) {
    while (true) {
        cout << prompt << " (Y/N): ";
        string s = trim(readLine());
        if (s == "Y" || s == "y") return true;
        if (s == "N" || s == "n") return false;
        cout << "  Please type Y or N.\n";
    }
}

// ---------------------------------------------------------------- menus
inline void banner(const string& title) {
    cout << "\n" << rep('=', 56) << "\n";
    int space = (56 - (int)title.size()) / 2;
    if (space < 0) space = 0;
    cout << rep(' ', space) << title << "\n";
    cout << rep('=', 56) << "\n";
}

// Shows a numbered menu and returns the choice (0 = back / exit).
inline int showMenu(const string& title, const char* const items[], int n, const char* zeroLabel = "Back") {
    banner(title);
    for (int i = 0; i < n; i++) {
        cout << "  " << (i + 1) << ". " << items[i] << "\n";
    }
    cout << "  0. " << zeroLabel << "\n";
    cout << rep('-', 56) << "\n";
    return readInt("Enter choice: ", 0, n);
}

// Pick one name from a list (a "drop-down"). If allowOther is true the user may type a new name.
inline bool pickFromList(const string& title, const char* const items[], int n, string& out, bool allowOther) {
    cout << "\n" << title << "\n";
    for (int i = 0; i < n; i++) {
        cout << "  " << (i + 1) << ". " << items[i] << "\n";
    }
    if (allowOther) cout << "  " << (n + 1) << ". Other (type a name)\n";
    cout << "  0. Cancel\n";
    int maxChoice = allowOther ? n + 1 : n;
    int c = readInt("Choose: ", 0, maxChoice);
    if (c == 0) return false;
    if (c <= n) {
        out = items[c - 1];
        return true;
    }
    cout << "Type the name: ";
    string typed = cleanName(readLine());
    if (typed.empty()) {
        cout << "  The name cannot be empty.\n";
        return false;
    }
    out = typed;
    return true;
}
