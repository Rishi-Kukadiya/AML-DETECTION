#pragma once
#include <vector>
#include <stack>
#include <algorithm>
using namespace std;

class KosarajuSCC {
public:
    vector<vector<int>> findSCCs(vector<vector<int>>& adj, vector<vector<int>>& adjRev) {
        int n = adj.size();
        vector<bool> visited(n, false);
        stack<int> finishStack;

        for (int i = 0; i < n; i++) {
            if (!visited[i]) {
                stack<pair<int,int>> st;
                st.push({i, 0});
                visited[i] = true;

                while (!st.empty()) {
                    int u = st.top().first;
                    int &idx = st.top().second;

                    if (idx < adj[u].size()) {
                        int v = adj[u][idx++];
                        if (!visited[v]) {
                            visited[v] = true;
                            st.push({v, 0});
                        }
                    } else {
                        finishStack.push(u);
                        st.pop();
                    }
                }
            }
        }


        visited.assign(n, false);
        vector<vector<int>> sccs;

        while (!finishStack.empty()) {
            int node = finishStack.top();
            finishStack.pop();

            if (!visited[node]) {
                vector<int> comp;
                stack<int> st;
                st.push(node);
                visited[node] = true;

                while (!st.empty()) {
                    int u = st.top(); st.pop();
                    comp.push_back(u);

                    for (int v : adjRev[u]) {
                        if (!visited[v]) {
                            visited[v] = true;
                            st.push(v);
                        }
                    }
                }
                sccs.push_back(comp);
            }
        }

        return sccs;
    }
};