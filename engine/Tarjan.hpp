#pragma once
#include <vector>
#include <stack>
#include <algorithm>
#include "Graph.hpp"

class TarjanSCC {
public:
    std::vector<std::vector<int>> findSCCs(const FinancialGraph& g) {
        int n = g.numNodes;
        std::vector<int> disc(n, -1), low(n, -1);
        std::vector<bool> onStack(n, false);
        std::stack<int> st;
        std::vector<std::vector<int>> sccs;
        int timer = 0;

        for (int i = 0; i < n; i++) {
            if (disc[i] == -1) {
                // Manual Stack for DFS: stores {current_node, edge_index}
                std::stack<std::pair<int, int>> dfsStack;
                dfsStack.push({i, 0});

                while (!dfsStack.empty()) {
                    int u = dfsStack.top().first;
                    int& edgeIdx = dfsStack.top().second;

                    if (edgeIdx == 0) {
                        disc[u] = low[u] = ++timer;
                        st.push(u);
                        onStack[u] = true;
                    }

                    bool foundChild = false;
                    while (edgeIdx < g.adj[u].size()) {
                        int v = g.adj[u][edgeIdx].to;
                        edgeIdx++;

                        if (disc[v] == -1) {
                            dfsStack.push({v, 0});
                            foundChild = true;
                            break;
                        } else if (onStack[v]) {
                            low[u] = std::min(low[u], disc[v]);
                        }
                    }

                    if (foundChild) continue;

                    if (low[u] == disc[u]) {
                        std::vector<int> component;
                        while (true) {
                            int node = st.top();
                            st.pop();
                            onStack[node] = false;
                            component.push_back(node);
                            if (u == node) break;
                        }
                        sccs.push_back(component);
                    }

                    dfsStack.pop();
                    if (!dfsStack.empty()) {
                        int parent = dfsStack.top().first;
                        low[parent] = std::min(low[parent], low[u]);
                    }
                }
            }
        }
        return sccs;
    }
};