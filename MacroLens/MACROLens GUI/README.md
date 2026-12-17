# MacroLens GUI
### Pakistan Macroeconomic Analysis & Intelligence Portal (graphical version)

> [!IMPORTANT]
> 🔴 **GUI VERSION.** This is the graphical version of MacroLens. It is written in **Python (Tkinter)**. We also have a **console version** written in **C++**. You can visit it in the folder `Console_Based` (`multi_file` or `single_file/MacroLens.cpp`).

**Course:** Data Structures and Algorithms (CSC-211), COMSATS University Islamabad

**Instructor:** Ms Manahil

## Group Members

| Name | Registration No. |
|---|---|
| QIRAT HAYAT | CIIT/SP25-BED-078/ISB |
| RAJA AASHIR MEHMOOD | CIIT/SP25-BED-079/ISB |

---

## 1. What is Macrolens GUI?

MacroLens GUI shows the same MacroLens ideas in a window with buttons, menus, tables and charts instead of a black console:

- **GDP Management:** nominal GDP, real GDP, deflator, per capita, growth, contribution, ranking
- **Inflation:** inflation, CPI (manual, PBS-weighted, custom basket), purchasing power, interest rates
- **Other Economic Analysis:** trade, budget, consumption, national saving, ratios, misery index
- **Relationship Analysis:** correlation and regression
- **Data Management:** browse tables, edit, delete, undo, load CSV, load demo data
- **DSA Laboratory:** demonstrations of the data structures and algorithms
- **Reports** and **Formulas**
- **Run Analysis** button: choose one year or all years and get three sections: GDP, Inflation and Other Economic Analysis.
- **6 colour themes:** Margalla Mist (default), Institutional Blue, Ivory Press, Sage Calm, Indigo Night, Graphite.

It is a **Python program**. The data structures and algorithms in it are written **by hand in Python** (no ready-made lists, dictionaries or sort functions are used for the DSA parts). The C++ version of the same project is the console program in this repository.

---

## 2. What you need

- **VS Code** with the **Python extension** (by Microsoft).
- **Python 3.9 or newer.** Tkinter (the window library) comes with it. No other library is needed.

---

## 3. How to run (step by step)

### Step 1: Download the whole folder
GitHub page → green **Code** button → **Download ZIP** → **extract (unzip)** it.
Download the **whole folder**, not single files. The program needs all its folders (`gui`, `macronex`) next to `macrolens_gui.py`.

### Step 2: Open the folder in VS Code
VS Code → **File → Open Folder…** → choose the extracted folder that contains `macrolens_gui.py`.

### Step 3: Run `macrolens_gui.py`
Open `macrolens_gui.py` in VS Code and press the **Run (▶)** button at the top right.

Or use the terminal (**Terminal → New Terminal**) and type:

**Windows**
```
python macrolens_gui.py
```
(if that does not work: `py macrolens_gui.py`)

**macOS / Linux**
```
python3 macrolens_gui.py
```

**Easiest on Windows:** double-click **`run_macrolens.bat`** in the folder.

A window opens. That is your output.

---

## 4. First try (2 minutes)

1. On the login screen, type **any name** and continue.
2. Click **Data Management → Load Demo Data**. This fills the program with sample numbers (illustrative, **not** official statistics).
3. **Data Management → Browse Tables → Nominal GDP** shows the full table.
4. Click **Run Analysis** (top right), choose a year or all years, and read the three sections: GDP, Inflation, Other Economic Analysis.
5. Open **GDP Management → Detailed GDP Analysis**.

Every calculation works the same way: **fill the form → choose "Save to file?" Yes or No → see the result screen → OK closes it.**
Each module page has a **User Guide** button, and every form has a "How to use this" box.

---

## 5. How to type money

Type money in full rupees, or use short forms:

| You type | Meaning |
|---|---|
| `12000` | Rs. 12,000 |
| `12.5m` | 12.5 million |
| `2.3bn` | 2.3 billion |
| `31.8tn` | 31.8 trillion |

Results are shown in a short form: `12,000`, `1.20 million`, `2.30 billion`, `31.80 trillion`.
Population is typed in **millions**. GDP per capita is shown as Rs. per person.

---

## 6. Folder structure

```
GUI/
├── README.md                 this file
├── macrolens_gui.py          START HERE: run this file
├── run_macrolens.bat         Windows: double-click to start
├── gui/                      the windows, buttons, themes, charts
├── macronex/                 the calculations, data storage, data structures, algorithms
│   ├── structures.py         the 7 data structures (hand-written)
│   ├── algorithms.py         sorting and searching (hand-written)
│   ├── store.py              keeps all years (tree + hash table + undo stack), save and load
│   ├── calc.py               economic formulas
│   └── ...                   analysis, reports, DSA lab, guides
├── tests/                    automatic tests (optional)
├── console_cpp_single_file/  the C++ console program in ONE file (MacroLens.cpp)
└── data/                     created automatically: your saved data (economic_ledger.dat), settings, history, reports
```

Your data is saved in the **`data`** folder next to `macrolens_gui.py`. To start fresh, close the program and delete that folder's `economic_ledger.dat`.

---

## 7. Major data structures used in the GUI version

All are **written by hand** in `macronex/structures.py` (the sorts and searches are in `macronex/algorithms.py`). They are the same ideas as in the C++ console program.

| Data structure | Class | Where it is used |
|---|---|---|
| **Dynamic Array** | `DynamicArray` | Lists of years, table cells, ranking data (grows by doubling) |
| **Linked List** | `LinkedList` | Sector entries of each year, CPI price lists, custom basket, history |
| **Stack** | `Stack` | **Undo** of every data change (`store.py`) |
| **Queue** | `Queue` | **CSV import**: lines wait in a queue and are processed in order (`an_data.py`) |
| **Binary Search Tree** | `Bst` | Keeps all **years sorted**; range queries (`store.py`) |
| **Hash Table** | `HashTable` | **Instant lookup** of a year (`store.py`) |
| **Min-Heap** | `MinHeap` | **Top-K**: highest or lowest K values in ranking (`calc.py`) |

| Algorithm | Where it is used |
|---|---|
| **Merge Sort** | Ranking years by an indicator; sorting years when data is loaded |
| Bubble, Selection, Insertion Sort | DSA Laboratory (comparisons and swaps are counted) |
| Linear Search, Binary Search | DSA Laboratory |
| Top-K with the heap | Ranking screens and DSA Laboratory |
| Linear regression (r, R², line) | Relationship Analysis |

You can see all of these working live in the **DSA Laboratory** module.

---

## 8. Troubleshooting

| Problem | Fix |
|---|---|
| `python` is not recognised | Reinstall Python and tick **Add Python to PATH**, or use `py macrolens_gui.py` on Windows |
| `No module named tkinter` | Linux: `sudo apt install python3-tk`. Windows/macOS: install Python from python.org (Tkinter is included) |
| `No module named macronex` or `gui` | You downloaded single files. Download the **whole folder** and run from inside it |
| Nothing happens when I double-click the `.bat` | Open the folder in VS Code and run `macrolens_gui.py` instead |
| The window is too small or text is too big | Use the zoom control on the page, or try another theme |
| I want fresh data | Close the program and delete `data/economic_ledger.dat` |

---

## 9. The C++ version

The **C++ console version** is in the folder `MacroLens/Console_Based`: `multi_file` (many files) and `single_file` (`MacroLens.cpp`, everything in one file). See the README in `Console_Based` for how to compile and run it.
A copy of the single-file C++ program is also inside this folder: `console_cpp_single_file/MacroLens.cpp`.

---

*MacroLens: Data Structures and Algorithms project, COMSATS University Islamabad.*
