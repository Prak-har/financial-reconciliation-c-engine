#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include "csvsorter.hpp"

using namespace std;

struct Transaction {
    string id;
    string status;

    bool operator<=(const Transaction& other) const { return id <= other.id; }
    bool operator<(const Transaction& other) const { return id < other.id; }
};

vector<Transaction> loadData(const string& filename) {
    vector<Transaction> txns;
    ifstream file(filename);
    string line, id, status;
    while (getline(file, line)) {
        stringstream ss(line);
        getline(ss, id, ',');
        getline(ss, status, ',');
        if (!id.empty()) {
            txns.push_back({id, status});
        }
    }
    return txns;
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        cout << "{\"error\": \"Missing files\"}" << endl;
        return 1;
    }
    
    vector<Transaction> user_txns = loadData(argv[1]);
    vector<Transaction> system_txns = loadData(argv[2]);

    CsvParallelMergeSort<Transaction> sorter1(&user_txns);
    CsvParallelMergeSort<Transaction> sorter2(&system_txns);
    sorter1.sorting();
    sorter2.sorting();

    vector<string> discrepancies;
    int i = 0, j = 0;

    while (i < user_txns.size() && j < system_txns.size()) {
        if (user_txns[i].id == system_txns[j].id) {
            if (user_txns[i].status != system_txns[j].status) {
                discrepancies.push_back(user_txns[i].id);
            }
            i++; j++;
        } 
        else if (user_txns[i].id < system_txns[j].id) i++;
        else j++;
    }

    cout << "{\n";
    cout << "  \"discrepancy_count\": " << discrepancies.size() << ",\n";
    cout << "  \"mismatched_ids\": [";
    for (size_t k = 0; k < discrepancies.size(); k++) {
        cout << "\"" << discrepancies[k] << "\"";
        if (k < discrepancies.size() - 1) cout << ", ";
    }
    cout << "]\n}";

    return 0;
}