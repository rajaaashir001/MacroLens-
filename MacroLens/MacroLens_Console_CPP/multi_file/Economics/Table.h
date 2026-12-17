#pragma once
// Table.h
// A small table: header names and rows of text cells.
// Used to show tables on screen and to export them as CSV files (fstream).


struct Table {
    string title;
    string head[14];
    int cols;
    DynamicArray<string> cells;   // row r, column c  ->  cells[r * cols + c]

    Table() : cols(0) {}

    void setHeaders(int n, const char* const names[]) {
        cols = n;
        for (int i = 0; i < n; i++) head[i] = names[i];
    }

    int rows() { return cols == 0 ? 0 : cells.size() / cols; }

    void addCell(const string& s) { cells.push_back(s); }

    void print() {
        cout << "\n" << title << "\n";
        int width[14];
        for (int c = 0; c < cols; c++) {
            width[c] = (int)head[c].size();
            for (int r = 0; r < rows(); r++) {
                int len = (int)cells[r * cols + c].size();
                if (len > width[c]) width[c] = len;
            }
        }
        int total = 0;
        for (int c = 0; c < cols; c++) total += width[c] + 2;
        cout << rep('-', total) << "\n";
        for (int c = 0; c < cols; c++) cout << padL(head[c], width[c]) << "  ";
        cout << "\n" << rep('-', total) << "\n";
        if (rows() == 0) cout << "(no rows)\n";
        for (int r = 0; r < rows(); r++) {
            for (int c = 0; c < cols; c++) cout << padL(cells[r * cols + c], width[c]) << "  ";
            cout << "\n";
        }
        cout << rep('-', total) << "\n";
    }

    bool exportCsv(const string& fileName) {
        std::ofstream out(fileName.c_str());
        if (!out) return false;
        for (int c = 0; c < cols; c++) {
            out << cleanName(head[c]);
            if (c < cols - 1) out << ",";
        }
        out << "\n";
        for (int r = 0; r < rows(); r++) {
            for (int c = 0; c < cols; c++) {
                out << cleanName(cells[r * cols + c]);
                if (c < cols - 1) out << ",";
            }
            out << "\n";
        }
        out.flush();
        return (bool)out;
    }

    // Show it, then offer to save as a CSV file.
    void showAndOffer(const string& fileBase) {
        print();
        if (rows() > 0 && askYes("Save this table as a CSV file?")) {
            string name = fileBase + "_" + fileStamp() + ".csv";
            if (exportCsv(name)) cout << "  Saved as " << name << "\n";
            else cout << "  Could not write the file " << name << ".\n";
        }
    }
};
