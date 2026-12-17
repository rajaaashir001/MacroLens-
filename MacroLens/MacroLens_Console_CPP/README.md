# MacroLens
### Pakistan Macroeconomic Analysis & Intelligence Portal

> [!IMPORTANT]
> 🔴 **CONSOLE VERSION.** This is the console version of MacroLens, written in **C++**. It is available as many files (`multi_file`) and as one file (`MacroLens.cpp` in `single_file`), both inside `Console_Based`. We also have a **GUI version** (written in Python). You can visit it in the `GUI` folder.

A console program written in **C++17** that stores Pakistan's yearly economic data and analyses it: GDP, inflation, CPI, trade, budget, saving, relationships between indicators, and reports.
All the data structures and algorithms (dynamic array, linked list, stack, queue, binary search tree, hash table, min-heap, four sorting algorithms, two searching algorithms). The program uses **no STL containers and no `<algorithm>`**.

**Course:** Data Structures and Algorithms (CSC-211), COMSATS University Islamabad

**Instructor:** Ms Manahil

## Group Members

| Name | Registration No. |
|---|---|
| QIRAT HAYAT | CIIT/SP25-BED-078/ISB |
| RAJA AASHIR MEHMOOD | CIIT/SP25-BED-079/ISB |

---

## Major data structures at a glance

| Data structure | Where it is used in MacroLens |
|---|---|
| Dynamic Array | Lists of years, table cells, ranking data (grows by doubling) |
| Linked List | Sector entries, CPI price lists, custom basket, history |
| Stack | **Undo** of every data change |
| Queue | **CSV import** (lines are processed in order) |
| Binary Search Tree | Keeps all **years sorted**, range queries |
| Hash Table | **Instant lookup** of a year |
| Min-Heap | **Top-K** ranking (highest or lowest K values) |
| Algorithms | Merge sort (ranking), bubble / selection / insertion sort, linear and binary search (DSA Laboratory), linear regression |

The full table with files and reasons is in [section 12](#12-data-structures-and-algorithms-where-each-one-is-used).

---

## Table of Contents
1. [What the program does](#1-what-the-program-does)
2. [What you need (set up VS Code once)](#2-what-you-need-set-up-vs-code-once)
3. [Repository structure](#3-repository-structure)
4. [How to run (step by step)](#4-how-to-run-step-by-step)
5. [First run: what you will see](#5-first-run-what-you-will-see)
6. [How to type numbers and money](#6-how-to-type-numbers-and-money)
7. [Step-by-step tutorial](#7-step-by-step-tutorial)
8. [Module guide (all 8 modules)](#8-module-guide-all-8-modules)
9. [Files the program creates](#9-files-the-program-creates)
10. [Loading data from a CSV file](#10-loading-data-from-a-csv-file)
11. [Economic formulas used](#11-economic-formulas-used)
12. [Data structures and algorithms: where each one is used](#12-data-structures-and-algorithms-where-each-one-is-used)
13. [Code structure: file by file](#13-code-structure-file-by-file)
14. [Design decisions](#14-design-decisions)
15. [Limitations](#15-limitations)
16. [Troubleshooting](#16-troubleshooting)

---

## 1. What the program does

MacroLens works with **one record per year**. For each year you can enter:

- **Nominal GDP** and **Real GDP**, either as one total or sector by sector (Consumption, Investment, Government Spending, Exports, Imports, each with its own sectors).
- **Simple inputs:** population, unemployment rate, CPI, GDP deflator, tax revenue, transfers, government revenue, government expenditure, and interest rate.
- **CPI data** in one of three ways: a published CPI value, a PBS-weighted CPI built from 94 commodity prices, or your own custom Laspeyres basket.

From this data the program calculates GDP, GDP per capita, GDP growth, deflator, inflation, purchasing power, real interest rate, trade balance, budget balance, national saving, economic ratios, misery index, correlation and regression, and it prints and saves reports.

**Missing data is never treated as zero.** If something is not entered, the program says it is missing and tells you what to enter.

### The 8 modules

| # | Module | What it is for |
|---|---|---|
| 1 | GDP Management | Enter and analyse nominal and real GDP, deflator, per capita, growth, contribution, ranking |
| 2 | Inflation | Inflation, history, comparison, purchasing power, interest rates, and the CPI module |
| 3 | Other Economic Analysis | Trade balance, budget balance, consumption, national saving, ratios, misery index |
| 4 | Relationship Analysis | Correlation and regression between two indicators |
| 5 | Data Management | Browse tables, completeness check, edit inputs, delete, undo, CSV, search, save |
| 6 | DSA Laboratory | Live demonstrations of every data structure and algorithm |
| 7 | Reports | Create and save text reports |
| 8 | Formulas | Shows every formula used with an explanation |

---

## 2. What you need

- **VS Code** with the **C/C++ extension** (by Microsoft).
- A **C++ compiler (g++)**. To check, type `g++ --version` in the terminal. If a version number appears, you are ready.

No other library or download is needed.

---

## 3. Repository structure

```
MacroLens (repository)
├── README.md                          main README (project, members, which version to run)
└── MacroLens/
    ├── Console_Based/                 the C++ console version
    │   ├── README.md                  this file
    │   ├── multi_file/                the program split into many files
    │   │   ├── main.cpp               program start, main menu
    │   │   ├── DataStructures/
    │   │   │   ├── DynamicArray.h
    │   │   │   ├── LinkedList.h
    │   │   │   ├── Stack.h
    │   │   │   ├── Queue.h
    │   │   │   ├── Bst.h
    │   │   │   ├── HashTable.h
    │   │   │   └── MinHeap.h
    │   │   ├── Algorithms/
    │   │   │   ├── Sorting.h
    │   │   │   └── Searching.h
    │   │   ├── Economics/
    │   │   │   ├── Utils.h            input checking, number and money formatting
    │   │   │   ├── YearRecord.h       what is stored for one year
    │   │   │   ├── DataStore.h        storage, undo, save and load
    │   │   │   ├── Calc.h             all economic formulas
    │   │   │   └── Table.h            table printing and CSV export
    │   │   └── Menus/
    │   │       ├── Common.h           shared screens (year input, ranking)
    │   │       ├── GdpMenu.h
    │   │       ├── InflationMenu.h
    │   │       ├── OtherMenu.h
    │   │       ├── RelationshipMenu.h
    │   │       ├── DataMenu.h
    │   │       ├── DsaMenu.h
    │   │       ├── ReportMenu.h
    │   │       └── FormulaMenu.h
    │   └── single_file/               the same program in ONE file
    │       └── MacroLens.cpp
    └── GUI/                           GUI version (Python)
        ├── README.md
        ├── macrolens_gui.py
        ├── gui/
        └── macronex/
```

The **multi-file** and **single-file** versions are the same program. The single file is simply all the files joined in the correct order. If the multi-file version gives a problem, use the single file.

---

## 4. How to run (step by step)

### Step 1: Download the project
Go to the GitHub page of this project → click the green **Code** button → **Download ZIP** → **extract (unzip)** the ZIP on your computer.
Do not download single files. You need the **whole folder**, because the files include each other.

### Step 2: Open the folder in VS Code
VS Code → **File → Open Folder…** → go to `MacroLens/Console_Based` and choose the **multi_file** folder (the one that contains `main.cpp`).

### Step 3: Run it
Open the VS Code terminal (**Terminal → New Terminal**). It opens inside the folder. Type these two lines:

**Windows**
```
g++ -std=c++17 main.cpp -o MacroLens.exe
.\MacroLens.exe
```

**macOS / Linux**
```
g++ -std=c++17 main.cpp -o MacroLens
./MacroLens
```

You can compile only `main.cpp`. The other files are `.h` files that `main.cpp` includes by itself.
The program starts in the terminal and shows the **MACROLENS** main menu. That is your output. Type a menu number and press **Enter**.

> Tip: you can also open `main.cpp` and press the **Run (▶)** button at the top right. If it shows an error about C++17, use the terminal commands above. They always work.

### If it does not work: use the single file
If the multi-file version gives any problem, use the file **`MacroLens.cpp`** (folder `single_file`). It is the **same whole program in one file**, so it is easier to run.

1. Open the `single_file` folder in VS Code.
2. In the terminal run: `g++ -std=c++17 MacroLens.cpp -o MacroLens` (Windows: `-o MacroLens.exe`)
3. Start it: `./MacroLens` (Windows: `.\MacroLens.exe`)

### Where your data is saved
The program saves its files in the **folder you run it from**. Always run it from the same folder, so your saved data is found again.

### Quick check (optional)
`./MacroLens --summary` prints one line per saved year and then exits. It changes nothing.

---

## 5. First run: what you will see

```
========================================================
                 MACROLENS
   Pakistan Macroeconomic Analysis & Intelligence Portal
========================================================
No saved data found. Starting with no data.
```

Then the main menu appears with 8 numbered options and `0. Exit`.

- Type the **number** of an option and press **Enter**.
- `0` goes back (or exits from the main menu).
- If you type something invalid, the program tells you and asks again. It will not crash.
- When you exit, if you have unsaved changes, the program asks whether to save. You can also save at any time: **Data Management → Save Data File Now**.

---

## 6. How to type numbers and money

All money is typed in **full rupees**. You can use short forms:

| You type | Meaning |
|---|---|
| `12000` | Rs. 12,000 |
| `12.5m` | Rs. 12,500,000 (12.5 million) |
| `2.3bn` | Rs. 2,300,000,000 (2.3 billion) |
| `31.8tn` | Rs. 31,800,000,000,000 (31.8 trillion) |
| `14965bn` | Rs. 14,965 billion |

**How the program shows money:**

| Size | Shown as |
|---|---|
| Below 1,000 | plain, for example `250.00` |
| 1,000 to 999,999 | with commas, for example `12,000` |
| 1 million and above | short form: `1.20 million`, `2.30 billion`, `31.80 trillion` |

Percentages are typed as plain numbers (type `7.1` for 7.1%). Population is typed in **millions** (type `245` for 245 million people). Years must be between **1960 and 2100**.

---

## 7. Step-by-step tutorial

This walks through one complete example.

### Step 1: Enter nominal GDP for a year (by sector)
1. Main menu → **1. GDP Management** → **1. Nominal GDP**.
2. Type the year, for example `2024`.
3. Choose to enter **by item** (sector by sector) or as a **full amount**.
4. For by-item entry, pick a component (Consumption, Investment, Government Spending, Exports, Imports), then **Add**, choose a sector, and type:
   - **Price per unit:** `1`
   - **Quantity:** the sector's value, for example `35061bn`
5. Repeat for every sector.
6. The program shows **GDP = C + I + G + (X − M)** and the total.

*Why price 1?* Each sector's value is price × quantity. Typing price `1` and the value as the quantity gives that value. Real GDP uses base-year prices (see next step).

### Step 2: Enter real GDP
1. **GDP Management → 2. Real GDP**, choose the year.
2. Either type a full real amount (with a **base year**, for example 2021), or enter by item.
3. For by-item entry, the base-year price is taken from the base year's nominal entry, so you only type the **quantity** (the amount at base-year prices).

### Step 3: Enter the simple inputs
**Data Management → Edit Simple Inputs.** Enter population, unemployment, CPI (if you use manual CPI), deflator (optional), tax revenue, transfers, government revenue, government expenditure and interest rate.
Check what is missing at any time with **Data Management → Completeness Check**.

### Step 4: Enter the CPI
**Inflation → Consumer Price Index (CPI) Module.** Choose one of:
1. **Manual:** type a published CPI value for the year.
2. **PBS-weighted CPI:** enter prices of the 94 commodities (12 groups with fixed national weights). The base year's prices become CPI = 100.
3. **Custom Laspeyres basket:** build your own basket with items, base quantities and base prices.

The program uses **one CPI method per data set** and will refuse to compare inflation across different CPI types.

### Step 5: Run analysis
- **GDP Management:** deflator, per capita, growth rate, component contribution, ranking, summary.
- **Inflation:** inflation for a year, history, comparison, ranking, purchasing power, interest rates, summary.
- **Other Economic Analysis:** trade balance, budget balance, consumption, national saving, ratios, misery index.
- **Relationship Analysis:** correlation and regression between two indicators over a year range.

After a calculation, the program may ask **"save this result?"**. Answer yes to add it to your history.

### Step 6: Create a report
**Reports →** pick a report, choose one year or all years. The report is saved as a `.txt` file in the program folder and you can also show it on the screen.

### Step 7: Save
**Data Management → Save Data File Now**, or answer **yes** when asked on exit.

---

## 8. Module guide (all 8 modules)

### 1. GDP Management
| Option | What it does |
|---|---|
| Nominal GDP | Enter nominal GDP (full or by sector). Add, update or delete sector entries |
| Real GDP | Enter real GDP at base-year prices (full or by sector) |
| GDP Deflator | Nominal GDP ÷ Real GDP × 100 (or type your own) |
| Search GDP | Look up one year or show all years in a table |
| GDP Per Capita | GDP ÷ (population × 1,000,000) |
| GDP Growth Rate | Percentage change from the previous year |
| GDP Component Contribution | Share of C, I, G, X and M in GDP |
| Max / Min and Ranking | Highest and lowest year, full ranking, and Top-K |
| Summary and Detailed Analysis | One-page GDP summary |

### 2. Inflation
| Option | What it does |
|---|---|
| Calculate Inflation for a Year | Inflation from CPI (or from the deflator) |
| Annual Inflation History | Inflation for every year with data |
| Compare Inflation Between Years | Side-by-side comparison of two years |
| Max / Min and Ranking | Highest and lowest inflation, ranking, Top-K |
| Purchasing Power Calculator | What an amount from one year is worth in another year |
| Inflation Summary and Analysis | Overview of inflation |
| Interest Rates (real and nominal) | Real interest rate from nominal rate and inflation |
| Consumer Price Index (CPI) Module | Manual CPI, PBS-weighted CPI, custom basket |

### 3. Other Economic Analysis
| Option | What it does |
|---|---|
| Trade Balance | Exports − Imports, surplus or deficit, share of GDP |
| Budget Balance | Government revenue − expenditure, surplus or deficit |
| Consumption Analysis | Consumption by sector as a share of total consumption |
| National Saving Analysis | Private, public and national saving |
| Economic Ratios | Export, import, investment and government shares of GDP |
| Misery Index | Inflation + unemployment |

### 4. Relationship Analysis
Choose a pair, then a **start year** and an **end year**:
- GDP growth vs unemployment
- Inflation vs GDP growth (CPI or deflator inflation)
- Investment vs GDP growth
- Exports vs GDP growth
- Consumption vs GDP growth

The program shows the **Pearson correlation r** (weak below 0.3, moderate 0.3 to 0.7, strong above 0.7), the **regression line**, **R²**, and a **text scatter plot**. It uses only the years in your range that have all the needed data.

### 5. Data Management
| Option | What it does |
|---|---|
| Browse Tables | View stored data in tables (calculated columns are marked `calc`) |
| Completeness Check | Shows which years are missing which data |
| Edit Simple Inputs | Enter or change population, unemployment, CPI, tax, etc. |
| Delete a Year | Removes all data of a year (can be undone) |
| Undo Last Change | Reverses the most recent change (uses a stack) |
| Load CSV File | Loads year,value data from a file (uses a queue) |
| Search or List Years | Find one year, or list all years in order |
| Save Data File Now | Writes `economic_ledger.dat` |
| Settings (value label) | Changes the money label (default `Rs.`) |

### 6. DSA Laboratory
Live demonstrations with counters: Dynamic Array, Linked List, Stack, Queue, Binary Search Tree, Hash Table, Min-Heap and Top-K, Sorting Comparison, Searching Comparison, Time Complexities, and Statistics of My Data (shows how your own data is stored, including tree height and hash table chains).

### 7. Reports
Nominal GDP Report, Real GDP Report, Nominal and Real GDP Report, Inflation Report, Other Analysis Report (trade, budget, saving), Economic Year Profile, Calculation History, Saved Reports List.

### 8. Formulas
GDP formulas, inflation formulas, saving/budget/ratios, relationships (correlation, regression), and Show all.

---

## 9. Files the program creates

All files are created in the folder where you run the program.

| File | What it contains |
|---|---|
| `economic_ledger.dat` | All your data (years, sectors, inputs, CPI prices). Loaded automatically at start |
| `settings.txt` | Your settings (for example the money label) |
| `history.txt` | The calculation history |
| `reports_index.txt` | List of saved reports |
| `<ReportName>_<year>_<date-time>.txt` | A saved report |
| `<name>_<date-time>.csv` | A table exported to CSV (when you choose to export) |

To start fresh, close the program and delete `economic_ledger.dat`.

---

## 10. Loading data from a CSV file

**Data Management → Load CSV File.** The file must be in the program folder and have two columns, **year,value**:

```
2021,7.97
2022,12.20
2023,29.23
```

1. Choose which data the file contains (for example CPI, unemployment, nominal GDP, real GDP).
2. For real GDP, give the base year.
3. Type the file name, for example `inflation.csv`.

The program reads every line into a **queue**, then checks each one in order. Lines with errors are **rejected with their line number**, and a count of loaded and rejected lines is shown. After loading, the year tree is rebalanced and its height is shown before and after.

---

## 11. Economic formulas used

| Measure | Formula |
|---|---|
| GDP (expenditure approach) | GDP = C + I + G + (X − M) |
| Value of a sector | Value = Price × Quantity |
| Real GDP by sector | Base-year price × current quantity |
| GDP deflator | Nominal GDP ÷ Real GDP × 100 |
| GDP growth rate | (GDP this year − GDP last year) ÷ GDP last year × 100 |
| GDP per capita | GDP ÷ (Population in millions × 1,000,000) |
| Component share | Component ÷ GDP × 100 |
| PBS-weighted CPI | Group index = average of (price now ÷ base price) × 100; CPI = Σ(Weight × Group index) ÷ ΣWeight |
| Custom Laspeyres CPI | Σ(Price now × Base quantity) ÷ Σ(Base price × Base quantity) × 100 |
| Inflation rate | (CPI this year − CPI last year) ÷ CPI last year × 100 |
| Purchasing power | Value in year B = Amount × (CPI B ÷ CPI A) |
| Real interest rate (Fisher) | (1 + nominal rate) ÷ (1 + inflation) − 1 |
| Trade balance | Exports − Imports |
| Budget balance | Government revenue − Government expenditure |
| Net taxes | Tax revenue − Transfers |
| Private saving | GDP − Net taxes − Consumption |
| Public saving | Net taxes − Government spending |
| National saving | Private saving + Public saving |
| Misery index | Inflation + Unemployment |
| Pearson correlation r | Covariance of x and y ÷ (spread of x × spread of y) |
| Regression line | y = a + b·x, and R² = r² |

You can also see these inside the program under **Formulas**.

---

## 12. Data structures and algorithms: where each one is used

### Data structures (all written by hand, all templates)

| Structure | File | Used for | Why this one |
|---|---|---|---|
| **Dynamic Array** | `DynamicArray.h` | Lists of years, table cells, ranking data, CSV fields. Grows by doubling (`grow()`) | Fast access by index; automatic growth |
| **Linked List** | `LinkedList.h` | Sector entries of each year, CPI price lists, custom basket, history | Many inserts and deletes, sizes that change |
| **Stack** | `Stack.h` | **Undo** of every data change | Last change must be undone first (LIFO) |
| **Queue** | `Queue.h` | **CSV import**: lines are read in, then processed in the same order | First line read is the first one checked (FIFO) |
| **Binary Search Tree** | `Bst.h` | Keeps all years **sorted**; range queries; ordered lists | Sorted output without sorting; range search |
| **Hash Table** | `HashTable.h` | `store.find(year)`: instant lookup of a year. Chaining, prime size, rehash when load factor > 0.75 | Average O(1) lookup |
| **Min-Heap** | `MinHeap.h` | **Top-K** in the ranking screens | Only K items are kept; O(n log K) |

### Algorithms

| Algorithm | File | Used for |
|---|---|---|
| **Merge Sort** | `Sorting.h` | Ranking years by any indicator (O(n log n), stable) |
| Bubble, Selection, Insertion Sort | `Sorting.h` | DSA Laboratory: comparisons and swaps are counted and compared |
| **Linear Search** | `Searching.h` | DSA Laboratory (O(n)) |
| **Binary Search** | `Searching.h` | DSA Laboratory (O(log n), needs sorted data) |
| **Top-K** | `Calc.h` | Highest or lowest K values using the min-heap |
| **Linear regression** | `Calc.h` | Relationship Analysis (r, R², line) |

### How the main pieces work together
- `DataStore` keeps **every year in both** the BST (sorted order) and the hash table (instant lookup), pointing to the same record.
- Every edit **pushes** the previous state onto the undo **stack**.
- CSV rows go through the **queue**, and then the tree is **rebalanced** (median-first insertion) so it stays short.
- Ranking: values go into a dynamic array → **merge sort** → optional **Top-K with the heap**.

---

## 13. Code structure: file by file

The files are included in this order (each file only uses things defined before it):

1. **DataStructures/**: the 7 structures. They depend on nothing, except that `Bst`, `HashTable` and `MinHeap` use `DynamicArray`.
2. **Algorithms/**: sorting and searching on `DynamicArray`.
3. **Economics/Utils.h**: input reading and checking (`readInt`, `readNumber`, `readPositive`, `askYes`), number and money formatting (`num`, `money`), and text helpers.
4. **Economics/YearRecord.h**: the `YearRecord` (one year), `Entry` (sector, price, quantity), `Opt` (a value that can be missing), sector lists, and the 94 PBS items with their group weights.
5. **Economics/DataStore.h**: the one global `store` (tree, hash index, undo stack, lists), plus save and load.
6. **Economics/Calc.h**: all formulas (GDP, deflator, growth, CPI, inflation, saving, regression, indicators).
7. **Economics/Table.h**: aligned table printing and CSV export.
8. **Menus/**: the screens. `Common.h` holds shared screens; each module has its own file.
9. **main.cpp**: loads settings and data, shows the main menu, saves on exit.

---

## 14. Design decisions

- **No STL containers or algorithms.** Everything is hand-written to show how the structures work.
- **No memory leaks:** every structure frees its memory in its destructor. Copying of structures is disabled to prevent double-delete errors.
- **Missing data is explicit.** A missing value is stored as "not entered", never as zero.
- **Safe input.** Every number and menu choice is checked. Wrong input asks again.
- **Two indexes for the same data.** The hash table gives fast lookup, and the BST gives sorted order. Each does what the other cannot do cheaply.
- **Money in full rupees** with a readable display (million, billion, trillion).
- **One CPI method at a time.** Mixing manual, PBS and custom CPI in one comparison is refused, because they have different bases.

---

## 15. Limitations

- The data is entered by the user. The program does not download or fetch any data.
- Country: Pakistan only.
- A text (console) interface only.
- One user at a time. The data file is not protected against being edited by hand.
- The sample or demo values you enter are for demonstration and are not official statistics.

---

## 16. Troubleshooting

| Problem | Fix |
|---|---|
| `g++` is not recognised | Install a C++ compiler (MinGW-w64 on Windows, `build-essential` on Linux, Xcode tools on macOS) |
| Compile error about C++17 | Add `-std=c++17` to the command, or set the language standard to C++17 in your IDE |
| The program starts with no data again | You ran it from a different folder. Run it from the folder that holds `economic_ledger.dat`, or save with **Save Data File Now** |
| "Could not open file" when loading CSV | Put the CSV in the program folder and type its exact name, including `.csv` |
| A calculation says data is missing | Open **Data Management → Completeness Check** and enter what is listed |
| Inflation cannot be calculated between two years | Both years need a CPI of the **same type** (manual, PBS or custom) |
| Numbers look too long | Use the short forms: `bn`, `tn`, `m` (see section 6) |
| Want to start fresh | Close the program and delete `economic_ledger.dat` |

---

*MacroLens: Data Structures and Algorithms project, COMSATS University Islamabad.*
