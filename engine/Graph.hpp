#pragma once
#include <vector>
#include <string>
using namespace std ;

struct Edge {
    int to;             
    double amount;
    string currency;
    bool isLaundering;  
};

struct FinancialGraph {
    int numNodes;
    std::vector<std::vector<Edge>> adj;     
    FinancialGraph(int n) : numNodes(n), adj(n) {}
    void addEdge(int from, int to, double amt, std::string curr, bool label) {
        adj[from].push_back({to, amt, curr, label});
    }
};