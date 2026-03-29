#pragma once
#include <bits/stdc++.h>
using namespace std;


struct Edge {
    int from;           
    int to;             
    double amount;         
    string currency;       
    string fromBank;        
    string toBank;         
    int isLaundering;    
};


struct SCCRiskResult {
    int sccId;
    vector<int> nodes;          
    int size;           

    int r1_sizeScore;           
    int r2_currencyScore;       
    int r3_structuringScore;    
    int r4_crossBankScore;
    int r5_amountScore;

    int totalScore;             
    string riskLabel;              


    int truePositiveNodes;      
    int falsePositiveNodes;


    set<string> currencies;
    set<string> banks;             
    double totalAmount;       
    int structuringCount;  
};

class RiskScorer {
public:

    vector<SCCRiskResult> scoreAllSCCs(
        const vector<vector<int>>& sccs,
        const vector<Edge>& edges,
        const vector<int>&  nodeLabels,
        int totalNodes
    ) {

        vector<vector<int>> nodeToEdges(totalNodes);
        for (int i = 0; i < (int)edges.size(); i++) {
            nodeToEdges[edges[i].from].push_back(i);
        }

        vector<SCCRiskResult> results;
        int sccId = 0;

        for (const auto& scc : sccs) {
            if (scc.size() < 2) {
                sccId++;
                continue;
            }

            unordered_set<int> sccNodeSet(scc.begin(), scc.end());

            vector<int> internalEdgeIds;
            for (int node : scc) {
                for (int edgeId : nodeToEdges[node]) {
                    if (sccNodeSet.count(edges[edgeId].to)) {
                        internalEdgeIds.push_back(edgeId);
                    }
                }
            }

            if (internalEdgeIds.empty()) {
                sccId++;
                continue;
            }


            set<string> currencies, banks;
            double totalAmount       = 0.0;
            int structuringCount  = 0;

            for (int eid : internalEdgeIds) {
                const Edge& e = edges[eid];

                currencies.insert(e.currency);
                banks.insert(e.fromBank);
                banks.insert(e.toBank);
                totalAmount += e.amount;

                if (e.amount >= 9000.0 && e.amount < 10000.0) {
                    structuringCount++;
                }
            }


            int r1 = 0;
            int sz = (int)scc.size();
            if      (sz >= 8) r1 = 25;
            else if (sz >= 4) r1 = 15;
            else if (sz >= 2) r1 = 5;


            int r2 = 0;
            int numCurrencies = (int)currencies.size();
            if      (numCurrencies >= 4) r2 = 25;
            else if (numCurrencies == 3) r2 = 18;
            else if (numCurrencies == 2) r2 = 8;
            else                         r2 = 0;  


            int r3 = 0;
            if      (structuringCount >= 3) r3 = 20;
            else if (structuringCount == 2) r3 = 12;
            else if (structuringCount == 1) r3 = 6;

            
            int r4 = 0;
            int numBanks = (int)banks.size();
            if      (numBanks >= 4) r4 = 20;
            else if (numBanks == 3) r4 = 13;
            else if (numBanks == 2) r4 = 6;
            else                    r4 = 0;  

           
            int r5 = 0;
            if      (totalAmount >= 1000000.0) r5 = 10;  
            else if (totalAmount >= 100000.0)  r5 = 7;   
            else if (totalAmount >= 10000.0)   r5 = 4;   
            else                                r5 = 1;

            int totalScore = r1 + r2 + r3 + r4 + r5;

            string riskLabel;
            if      (totalScore >= 70) riskLabel = "HIGH";
            else if (totalScore >= 40) riskLabel = "MEDIUM";
            else                       riskLabel = "LOW";

            int truePositives  = 0;
            int falsePositives = 0;
            for (int node : scc) {
                if (nodeLabels[node] == 1) truePositives++;
                else                       falsePositives++;
            }

        
            double launderingDensity = (double)truePositives / sz;
            if (sz > 100 && launderingDensity < 0.1 && riskLabel == "HIGH") {
                riskLabel = "MEDIUM";
            }


            SCCRiskResult result;
            result.sccId              = sccId;
            result.nodes              = scc;
            result.size               = sz;
            result.r1_sizeScore       = r1;
            result.r2_currencyScore   = r2;
            result.r3_structuringScore= r3;
            result.r4_crossBankScore  = r4;
            result.r5_amountScore     = r5;
            result.totalScore         = totalScore;
            result.riskLabel          = riskLabel;
            result.truePositiveNodes  = truePositives;
            result.falsePositiveNodes = falsePositives;
            result.currencies         = currencies;
            result.banks              = banks;
            result.totalAmount        = totalAmount;
            result.structuringCount   = structuringCount;

            results.push_back(result);
            sccId++;
        }

        return results;
    }

    void evaluateAccuracy(
        const vector<SCCRiskResult>& results,
        const vector<int>& nodeLabels,
        int totalNodes
    ) {
        unordered_set<int> flaggedNodes;
        for (const auto& r : results) {
            if (r.riskLabel == "HIGH") {
                for (int node : r.nodes) {
                    flaggedNodes.insert(node);
                }
            }
        }

        int TP = 0, FP = 0, FN = 0, TN = 0;
        for (int i = 0; i < totalNodes; i++) {
            bool predicted  = flaggedNodes.count(i) > 0;
            bool actual     = nodeLabels[i] == 1;

            if ( predicted &&  actual) TP++;
            if ( predicted && !actual) FP++;
            if (!predicted &&  actual) FN++;
            if (!predicted && !actual) TN++;
        }


        double precision = (TP + FP > 0) ? (double)TP / (TP + FP) : 0.0;
        double recall    = (TP + FN > 0) ? (double)TP / (TP + FN) : 0.0;
        double f1        = (precision + recall > 0)
                             ? 2.0 * precision * recall / (precision + recall)
                             : 0.0;
        double accuracy  = (double)(TP + TN) / totalNodes;
        cout <<   "           ACCURACY EVALUATION                \n";
        cout <<   "  Confusion Matrix:                           \n";
        cout << fixed << setprecision(0);
        cout <<   "    True Positives  (TP) : " << setw(6) << TP  << "               \n";
        cout <<   "    False Positives (FP) : " << setw(6) << FP  << "               \n";
        cout <<   "    False Negatives (FN) : " << setw(6) << FN  << "               \n";
        cout <<   "    True Negatives  (TN) : " << setw(6) << TN  << "               \n";

        cout << fixed << setprecision(4);
        cout <<   "  Precision  : " << setw(8) << precision << "                       \n";
        cout <<   "  Recall     : " << setw(8) << recall    << "                       \n";
        cout <<   "  F1 Score   : " << setw(8) << f1        << "                       \n";
        cout <<   "  Accuracy   : " << setw(8) << accuracy  << "                       \n";

    }

    
    void printTopSuspicious(const vector<SCCRiskResult>& results, int topN = 10) {
        vector<SCCRiskResult> sorted = results;
        sort(sorted.begin(), sorted.end(), [](const SCCRiskResult& a, const SCCRiskResult& b) {
            return a.totalScore > b.totalScore;
        });


        int count = 0;
        for (const auto& r : sorted) {
            if (count >= topN) break;
            if (r.riskLabel == "LOW") break; 

            cout << "\n  SCC #" << r.sccId
                 << "  [" << r.riskLabel << "]"
                 << "  Score: " << r.totalScore << "/100\n";
            cout << "  Accounts in cycle : " << r.size << "\n";
            cout << "  Total amount      : $" << fixed << setprecision(2) << r.totalAmount << "\n";
            cout << "  Currencies used   : ";
            for (const auto& c : r.currencies) cout << c << "  ";
            cout << "\n";
            cout << "  Banks involved    : " << r.banks.size() << "\n";
            cout << "  Structuring txns  : " << r.structuringCount << "\n";
            cout << "  Score breakdown   : "
                 << "Size(" << r.r1_sizeScore << ") + "
                 << "Currency(" << r.r2_currencyScore << ") + "
                 << "Structuring(" << r.r3_structuringScore << ") + "
                 << "CrossBank(" << r.r4_crossBankScore << ") + "
                 << "Amount(" << r.r5_amountScore << ")\n";
            cout << "  Ground truth match: "
                 << r.truePositiveNodes << " real laundering / "
                 << r.size << " total nodes\n";
            count++;
        }


        int highCount = 0, medCount = 0, lowCount = 0;
        for (const auto& r : results) {
            if      (r.riskLabel == "HIGH")   highCount++;
            else if (r.riskLabel == "MEDIUM") medCount++;
            else                              lowCount++;
        }

        cout <<   "  RISK DISTRIBUTION ACROSS ALL SCCs          \n";
        cout <<   "  HIGH   risk SCCs : " << setw(6) << highCount << "                    \n";
        cout <<   "  MEDIUM risk SCCs : " << setw(6) << medCount  << "                    \n";
        cout <<   "  LOW    risk SCCs : " << setw(6) << lowCount  << "                    \n";
    }
};