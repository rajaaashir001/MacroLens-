// ====================================================================
//  MACROLENS - Pakistan Macroeconomic Analysis & Intelligence Portal (console, C++17)
//  MULTI-FILE version. DSA project: every data structure and algorithm is written by hand.
//  Compile:  g++ -std=c++17 main.cpp -o macrolens
//
//  Contents (one folder per part):
//    1. DATA STRUCTURES  dynamic array, linked list, stack, queue, BST, hash table, min-heap
//    2. ALGORITHMS       bubble / selection / insertion / merge sort, linear / binary search
//    3. ECONOMICS        helpers, data records, DataStore (files, undo), all formulas, tables
//    4. MENUS            GDP, Inflation, Other Analysis, Relationship,
//                        Data Management, DSA Laboratory, Reports, Formulas
//    5. main()           main menu and Exit
//  Libraries: iostream string fstream cmath ctime cstdio cstdlib (no STL containers/algorithms).
// ====================================================================
#include <iostream>
#include <string>
#include <fstream>
#include <cmath>
#include <ctime>
#include <cstdio>
#include <cstdlib>

// Order matters: each file uses the ones above it.
#include "DataStructures/DynamicArray.h"
#include "DataStructures/LinkedList.h"
#include "DataStructures/Stack.h"
#include "DataStructures/Queue.h"
#include "DataStructures/Bst.h"
#include "DataStructures/HashTable.h"
#include "DataStructures/MinHeap.h"
#include "Algorithms/Sorting.h"
#include "Algorithms/Searching.h"
#include "Economics/Utils.h"
#include "Economics/YearRecord.h"
#include "Economics/DataStore.h"
#include "Economics/Calc.h"
#include "Economics/Table.h"
#include "Menus/Common.h"
#include "Menus/GdpMenu.h"
#include "Menus/InflationMenu.h"
#include "Menus/OtherMenu.h"
#include "Menus/RelationshipMenu.h"
#include "Menus/DataMenu.h"
#include "Menus/DsaMenu.h"
#include "Menus/ReportMenu.h"
#include "Menus/FormulaMenu.h"

// Called if the input stream closes (for example the console window is closed).
static void saveBeforeInputEnds() {
    if (store.dirty) {
        if (store.save()) cout << "Unsaved data was saved to " << DATA_FILE << ".\n";
    }
}

// ---- Read-only summary for the GUI dashboard:  macrolens --summary
// Prints one line per year: year|growth|kind|inflation|saving rate|government revenue  ("-" = not available).
// It only reads the saved data file and calls the same formulas the menus use. Nothing is changed.
static int printSummary() {
    if (!store.load()) {
        cout << "SUMMARY_EMPTY\n";
        return 0;
    }
    DynamicArray<int> ys;
    store.years(ys);
    cout << "SUMMARY_BEGIN\n";
    for (int i = 0; i < ys.size(); i++) {
        int y = ys[i];
        double v = 0;
        string w;
        cout << y << "|";
        if (gdpGrowth(y, 1, v, w)) cout << num(v) << "|real|";
        else if (gdpGrowth(y, 0, v, w)) cout << num(v) << "|nominal|";
        else cout << "-|-|";
        cout << (cpiInflation(y, v, w) ? num(v) : "-") << "|";
        SavingResult s;
        string missing;
        cout << (nationalSaving(y, s, missing) ? num(s.rate) : "-") << "|";
        YearRecord* r = store.find(y);
        cout << ((r != nullptr && r->f[F_GOVREV].has) ? num(r->f[F_GOVREV].v) : "-") << "\n";
    }
    cout << "SUMMARY_END\n";
    return 0;
}

int main(int argc, char** argv) {
    if (argc > 1 && string(argv[1]) == "--summary") return printSummary();
    g_inputEndHook = saveBeforeInputEnds;

    store.loadSettings();
    store.loadHistory();
    cout << "\n" << rep('=', 56) << "\n";
    cout << "                 MACROLENS\n";
    cout << "   Pakistan Macroeconomic Analysis & Intelligence Portal\n";
    cout << rep('=', 56) << "\n";
    if (store.load()) cout << "Saved data loaded: " << store.yearCount() << " year(s).\n";
    else cout << "No saved data found. Starting with no data.\n";

    const char* items[] = {"GDP Management", "Inflation", "Other Economic Analysis", "Relationship Analysis",
                           "Data Management", "DSA Laboratory", "Reports", "Formulas"};
    while (true) {
        int c = showMenu("MACROLENS - MAIN MENU", items, 8, "Exit");
        if (c == 1) gdpMenu();
        else if (c == 2) inflationMenu();
        else if (c == 3) otherMenu();
        else if (c == 4) relationshipMenu();
        else if (c == 5) dataMenu();
        else if (c == 6) dsaMenu();
        else if (c == 7) reportMenu();
        else if (c == 8) formulaMenu();
        else break;   // 0 = Exit
    }

    // ---- Exit: save if needed, then everything is freed by the destructors.
    if (store.dirty) {
        if (askYes("You have unsaved data. Save it before exiting?")) {
            if (store.save()) cout << "Data saved to " << DATA_FILE << ".\n";
            else cout << "Could not save the data file. Your changes were NOT saved.\n";
        }
    }
    cout << "\nThank you for using MACROLENS. Goodbye.\n";
    return 0;
}
