#include <bits/stdc++.h>
using namespace std;
#include "Kosaraju.hpp"
#define ll long long 

unordered_map<string, int> id;
vector<pair<int, int>> edges;
ll totalnode = 0; 

void parshData(){
    ifstream file("./data/HI-Small_Trans.csv");
    int node_id = 0;

    string line;
    getline(file, line); 
    while (getline(file, line)) {

        vector<string> row;
        string token;
        stringstream ss(line);

        while (getline(ss, token, ',')) {
            row.push_back(token);
        }


        if (row.size() < 11){
            cout<<"Invalid row: "<<line<<endl;
            continue ; 
        }


        string fromAcc = row[2];
        string toAcc = row[4];

        if (!id.count(fromAcc))
            id[fromAcc] = node_id++;

        if (!id.count(toAcc))
            id[toAcc] = node_id++;

        edges.push_back({id[fromAcc], id[toAcc]});
    }

    file.close();
    totalnode = node_id;
    return ; 
}
int main()
{   
    parshData();    
    cout<<"Total Nodes : "<<totalnode<<endl;
    cout<<"Total Edges : "<<edges.size()<<endl;

    vector<vector<int>> adj(totalnode), adjRev(totalnode);
    for (auto &e : edges) {
        adj[e.first].push_back(e.second);
        adjRev[e.second].push_back(e.first);
    }   

    KosarajuSCC solver;
    auto sccs = solver.findSCCs(adj, adjRev);
    cout << "Total SCCs: " << sccs.size() << "\n";

    return 0;
}