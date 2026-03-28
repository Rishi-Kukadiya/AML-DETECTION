#pragma once
#include <vector>
#include <stack>
#include <algorithm>
#include "Graph.hpp"

class KosarajuSCC {
public:
    std::vector<std::vector<int>> findSCCs(const FinancialGraph& g) {
        int n = g.numNodes;
        std::vector<bool> visited(n, false);
        std::stack<int> finishStack;
        std::vector<std::vector<int>> sccs;

        // --- PASS 1: Fill Finish Stack ---
        for (int i = 0; i < n; i++) {
            if (!visited[i]) {
                std::stack<std::pair<int, int>> dfsStack;
                dfsStack.push({i, 0});
                visited[i] = true;

                while (!dfsStack.empty()) {
                    int u = dfsStack.top().first;
                    int& edgeIdx = dfsStack.top().second;

                    if (edgeIdx < g.adj[u].size()) {
                        int v = g.adj[u][edgeIdx].to;
                        edgeIdx++;
                        if (!visited[v]) {
                            visited[v] = true;
                            dfsStack.push({v, 0});
                        }
                    } else {
                        finishStack.push(u);
                        dfsStack.pop();
                    }
                }
            }
        }

        // --- STEP 2: Create Transpose Graph ---
        // We need to reverse every edge for the second pass
        std::vector<std::vector<int>> adjRev(n);
        for (int u = 0; u < n; u++) {
            for (auto& edge : g.adj[u]) {
                adjRev[edge.to].push_back(u);
            }
        }

        // --- PASS 3: DFS on Transpose Graph ---
        visited.assign(n, false);
        while (!finishStack.empty()) {
            int root = finishStack.top();
            finishStack.pop();

            if (!visited[root]) {
                std::vector<int> component;
                std::stack<int> dfsStack;
                dfsStack.push(root);
                visited[root] = true;

                while (!dfsStack.empty()) {
                    int u = dfsStack.top();
                    dfsStack.pop();
                    component.push_back(u);

                    for (int v : adjRev[u]) {
                        if (!visited[v]) {
                            visited[v] = true;
                            dfsStack.push(v);
                        }
                    }
                }
                sccs.push_back(component);
            }
        }
        return sccs;
    }
};