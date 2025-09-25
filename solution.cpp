// solution.cpp
#include <iostream>
#include <vector>
#include <stack>
#include <fstream>
#include <cstdlib>
#include <ctime>
#include <algorithm>
#include <random>
#include <iomanip>

using namespace std;

void write_board_csv(const vector<vector<int>>& board, bool first) {
    ios_base::openmode mode = ios::app;
    if (first) mode = ios::trunc;
    ofstream fout("game_output.csv", mode);
    if (!fout) return;
    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
            fout << board[r][c];
            if (!(r == 3 && c == 3)) fout << ",";
        }
    }
    fout << "\n";
}

void print_board(const vector<vector<int>>& board, bool first) {
    // Print a simple board to stdout
    cout << "+------+------+------+------+\n";
    for (int r = 0; r < 4; ++r) {
        cout << "|";
        for (int c = 0; c < 4; ++c) {
            if (board[r][c] == 0) cout << setw(6) << " ";
            else cout << setw(6) << board[r][c];
            cout << "|";
        }
        cout << "\n+------+------+------+------+\n";
    }
    write_board_csv(board, first);
}

// spawn_tile: choose a random empty cell, place 2 (90%) or 4 (10%)
void spawn_tile(vector<vector<int>>& board) {
    vector<pair<int,int>> empties;
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 4; ++c)
            if (board[r][c] == 0) empties.emplace_back(r,c);

    if (empties.empty()) return;

    static std::mt19937 rng((unsigned)time(nullptr));
    std::uniform_int_distribution<int> pick_idx(0, (int)empties.size() - 1);
    std::uniform_real_distribution<double> prob(0.0, 1.0);

    auto pos = empties[pick_idx(rng)];
    double p = prob(rng);
    board[pos.first][pos.second] = (p < 0.9 ? 2 : 4);
}

// Compress a row: remove zeros, keep order, pad with zeros to length 4
std::vector<int> compress_row(const std::vector<int>& row) {
    std::vector<int> result;
    result.reserve(4);
    std::copy_if(row.begin(), row.end(), std::back_inserter(result),
                 [](int x){ return x != 0; });
    while ((int)result.size() < 4) result.push_back(0);
    return result;
}

// Merge a row (assumes row is compressed)
std::vector<int> merge_row(std::vector<int> row) {
    for (int i = 0; i < 3; ++i) {
        if (row[i] != 0 && row[i] == row[i+1]) {
            row[i] *= 2;
            row[i+1] = 0;
            ++i; // skip next to prevent double-merge
        }
    }
    return row;
}

// Move left: compress, merge, compress again per row. Return true if board changed.
bool move_left(vector<vector<int>>& board) {
    bool changed = false;
    for (int r = 0; r < 4; ++r) {
        auto old = board[r];
        auto compressed = compress_row(old);
        auto merged = merge_row(compressed);
        auto final_row = compress_row(merged);
        board[r] = final_row;
        if (board[r] != old) changed = true;
    }
    return changed;
}

// Move right: reverse row, apply left logic, reverse back.
bool move_right(vector<vector<int>>& board) {
    bool changed = false;
    for (int r = 0; r < 4; ++r) {
        auto old = board[r];
        std::vector<int> rev = old;
        std::reverse(rev.begin(), rev.end());
        rev = compress_row(rev);
        rev = merge_row(rev);
        rev = compress_row(rev);
        std::reverse(rev.begin(), rev.end());
        board[r] = rev;
        if (board[r] != old) changed = true;
    }
    return changed;
}

// Move up: operate on columns as if they were rows (top -> bottom).
bool move_up(vector<vector<int>>& board) {
    bool changed = false;
    for (int c = 0; c < 4; ++c) {
        vector<int> col(4);
        for (int r = 0; r < 4; ++r) col[r] = board[r][c];
        auto old = col;
        col = compress_row(col);
        col = merge_row(col);
        col = compress_row(col);
        for (int r = 0; r < 4; ++r) board[r][c] = col[r];
        if (col != old) changed = true;
    }
    return changed;
}

// Move down: reverse the column, apply up-logic, reverse back.
bool move_down(vector<vector<int>>& board) {
    bool changed = false;
    for (int c = 0; c < 4; ++c) {
        vector<int> col(4);
        for (int r = 0; r < 4; ++r) col[r] = board[r][c];
        auto old = col;
        std::reverse(col.begin(), col.end());
        col = compress_row(col);
        col = merge_row(col);
        col = compress_row(col);
        std::reverse(col.begin(), col.end());
        for (int r = 0; r < 4; ++r) board[r][c] = col[r];
        if (col != old) changed = true;
    }
    return changed;
}

int main() {
    srand((unsigned)time(nullptr));

    vector<vector<int>> board(4, vector<int>(4,0));
    spawn_tile(board);
    spawn_tile(board);

    stack<vector<vector<int>>> history;
    bool first = true;

    while (true) {
        print_board(board, first);
        first = false;
        cout << "Move (w=up, a=left, s=down, d=right), u=undo, q=quit: ";
        char cmd;
        if (!(cin >> cmd)) break;
        if (cmd == 'q') break;

        if (cmd == 'u') {
            if (!history.empty()) {
                board = history.top();
                history.pop();
            } else {
                cout << "No moves to undo.\n";
            }
            continue; // <-- removed extra print
        }

        vector<vector<int>> prev = board;
        bool moved = false;
        if (cmd == 'a') moved = move_left(board);
        else if (cmd == 'd') moved = move_right(board);
        else if (cmd == 'w') moved = move_up(board);
        else if (cmd == 's') moved = move_down(board);
        else {
            cout << "Unknown command. Use w/a/s/d/u/q.\n";
            continue;
        }

        if (moved) {
            history.push(prev);
            spawn_tile(board);
        } else {
            cout << "Move did not change board — no tile spawned.\n";
        }
    }
    return 0;
}
