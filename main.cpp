#include <bits/stdc++.h>
using namespace std;
#include "Kosaraju.hpp"
#include "Risk.hpp"


unordered_map<string, int> accountId;   
unordered_map<string, string> nodeBank; 
vector<Edge> edges;                     
long long totalNodes = 0;

void parseData() {
    ifstream file("./data/HI-Small_Trans.csv");
    if (!file.is_open()) {
        cerr << "File Not Found!!"<<endl;
        exit(1);
    }

    int nodeId = 0;
    string line;
    getline(file, line); 
    long long rowCount = 0;

    while (getline(file, line)) {
        rowCount++;
        if (rowCount % 500000 == 0)
            cout << "  Parsed " << rowCount << " rows...\n";

        vector<string> row;
        string token;
        stringstream ss(line);
        while (getline(ss, token, ','))
            row.push_back(token);

        if (row.size() < 11) continue;

        string fromBank = row[1];
        string fromAcc  = row[2];
        string toBank   = row[3];
        string toAcc    = row[4];
        double amtPaid  = 0.0;
        try { amtPaid   = stod(row[7]); } catch (...) { amtPaid = 0.0; }
        string currency = row[8];
        int    label    = 0;
        try { label     = stoi(row[10]); } catch (...) { label = 0; }


        if (!accountId.count(fromAcc)) {
            accountId[fromAcc] = nodeId;
            nodeBank[to_string(nodeId)] = fromBank;
            nodeId++;
        }
        if (!accountId.count(toAcc)) {
            accountId[toAcc] = nodeId;
            nodeBank[to_string(nodeId)] = toBank;
            nodeId++;
        }

        int fromId = accountId[fromAcc];
        int toId   = accountId[toAcc];

        Edge e;
        e.from         = fromId;
        e.to           = toId;
        e.amount       = amtPaid;
        e.currency     = currency;
        e.fromBank     = fromBank;
        e.toBank       = toBank;
        e.isLaundering = label;

        edges.push_back(e);
    }

    file.close();
    totalNodes = nodeId;
    cout << "  Total nodes (accounts) : " << totalNodes << "\n";
    cout << "  Total edges (transfers): " << edges.size() << "\n";
}


int main() {
    cout << "\n[1/4] Parsing transaction data...\n";
    parseData();

    cout << "\n[2/4] Building graph...\n";
    vector<vector<int>> adj(totalNodes), adjRev(totalNodes);
    for (const auto& e : edges) {
        adj[e.from].push_back(e.to);
        adjRev[e.to].push_back(e.from);
    }
    cout << "  Graph built: " << totalNodes << " nodes, " << edges.size() << " edges\n";


    cout << "\n[3/4] Running Kosaraju SCC algorithm...\n";
    auto startTime = chrono::high_resolution_clock::now();

    KosarajuSCC solver;
    auto sccs = solver.findSCCs(adj, adjRev);

    auto endTime  = chrono::high_resolution_clock::now();
    double elapsed = chrono::duration<double, milli>(endTime - startTime).count();

    cout << "  Total SCCs found : " << sccs.size() << "\n";
    cout << "  Time taken       : " << fixed << setprecision(2) << elapsed << " ms\n";

    
    int size1 = 0, size2to3 = 0, size4to7 = 0, size8plus = 0;
    for (const auto& scc : sccs) {
        if      (scc.size() == 1)  size1++;
        else if (scc.size() <= 3)  size2to3++;
        else if (scc.size() <= 7)  size4to7++;
        else                       size8plus++;
    }

    cout << "  Size distribution:\n";
    cout << "    Size 1 (self-loops) : " << size1     << "normal reinvestments\n";
    cout << "    Size 2&3            : " << size2to3  << "\n";
    cout << "    Size 4&7            : " << size4to7  << "watch these\n";
    cout << "    Size 8+             : " << size8plus << "highly suspicious\n";


    cout << "\n[4/4] Applying risk scoring layer...\n";
    vector<int> nodeLabels(totalNodes, 0);
    for (const auto& e : edges) {
        if (e.isLaundering == 1) {
            nodeLabels[e.from] = 1;
            nodeLabels[e.to]   = 1;
        }
    }
    int groundTruthLaunderingNodes = 0;
    for (int l : nodeLabels) if (l == 1) groundTruthLaunderingNodes++;
    cout << "  Ground truth laundering nodes: " << groundTruthLaunderingNodes << "\n";


    RiskScorer scorer;
    auto results = scorer.scoreAllSCCs(sccs, edges, nodeLabels, totalNodes);
    cout << "  Scored " << results.size() << " non-trivial SCCs (size >= 2)\n";
    scorer.printTopSuspicious(results, 10);
    scorer.evaluateAccuracy(results, nodeLabels, totalNodes);

    
    cout << "\n[5/5] Exporting dashboard data to JSON...\n";
    int sizeDist[4] = { size1, size2to3, size4to7, size8plus };
    scorer.exportToJSON(results, edges, nodeLabels, totalNodes,
                        (int)edges.size(), (int)sccs.size(), elapsed, sizeDist);

    return 0;
}