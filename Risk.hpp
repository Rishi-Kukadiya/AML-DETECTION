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

    // ── JSON export for React dashboard ──────────────────────────────
    void exportToJSON(
        const vector<SCCRiskResult>& results,
        const vector<Edge>& edges,
        const vector<int>& nodeLabels,
        int totalNodes,
        int totalEdgesCount,
        int totalSCCsCount,
        double algorithmTimeMs,
        int sizeDistribution[4]   // size1, size2to3, size4to7, size8plus
    ) {
        // Compute confusion matrix
        unordered_set<int> flaggedNodes;
        for (const auto& r : results) {
            if (r.riskLabel == "HIGH") {
                for (int node : r.nodes) flaggedNodes.insert(node);
            }
        }
        int TP=0,FP=0,FN=0,TN=0;
        for (int i=0;i<totalNodes;i++){
            bool predicted = flaggedNodes.count(i) > 0;
            bool actual    = nodeLabels[i] == 1;
            if( predicted &&  actual) TP++;
            if( predicted && !actual) FP++;
            if(!predicted &&  actual) FN++;
            if(!predicted && !actual) TN++;
        }

        // Risk distribution
        int highCount=0, medCount=0, lowCount2=0;
        for (const auto& r : results) {
            if      (r.riskLabel=="HIGH")   highCount++;
            else if (r.riskLabel=="MEDIUM") medCount++;
            else                            lowCount2++;
        }

        // Ground truth
        int groundTruth = 0;
        for (int l : nodeLabels) if (l==1) groundTruth++;

        // Sort results by score descending
        vector<SCCRiskResult> sorted = results;
        sort(sorted.begin(), sorted.end(), [](const SCCRiskResult& a, const SCCRiskResult& b){
            return a.totalScore > b.totalScore;
        });

        // Take top 15 non-LOW SCCs
        vector<SCCRiskResult> topSCCs;
        for (const auto& r : sorted) {
            if (r.riskLabel == "LOW") break;
            topSCCs.push_back(r);
            if ((int)topSCCs.size() >= 15) break;
        }

        // Build edges-per-SCC for network data
        // For each top SCC, find internal edges
        unordered_map<int, int> nodeToSCC;
        for (int i = 0; i < (int)topSCCs.size(); i++) {
            for (int node : topSCCs[i].nodes) {
                nodeToSCC[node] = i;
            }
        }

        // Write JSON
        ofstream out("./aml-dashboard/public/dashboard_data.json");
        if (!out.is_open()) {
            // Try creating directory
            ofstream out2("./dashboard_data.json");
            if (!out2.is_open()) {
                cerr << "Could not write JSON file!\n";
                return;
            }
            out2.close();
            out.open("./dashboard_data.json");
        }

        out << "{\n";
        out << "  \"totalNodes\": " << totalNodes << ",\n";
        out << "  \"totalEdges\": " << totalEdgesCount << ",\n";
        out << "  \"totalSCCs\": " << totalSCCsCount << ",\n";
        out << "  \"algorithmTime\": " << fixed << setprecision(2) << algorithmTimeMs << ",\n";
        out << "  \"groundTruthLaundering\": " << groundTruth << ",\n";

        out << "  \"confusion\": {\n";
        out << "    \"TP\": " << TP << ", \"FP\": " << FP << ",\n";
        out << "    \"FN\": " << FN << ", \"TN\": " << TN << "\n  },\n";

        out << "  \"riskDistribution\": {\n";
        out << "    \"high\": " << highCount << ", \"medium\": " << medCount << ", \"low\": " << lowCount2 << "\n  },\n";

        out << "  \"sizeDistribution\": {\n";
        out << "    \"size1\": " << sizeDistribution[0] << ", \"size2to3\": " << sizeDistribution[1];
        out << ", \"size4to7\": " << sizeDistribution[2] << ", \"size8plus\": " << sizeDistribution[3] << "\n  },\n";

        // Precision, recall, etc
        double precision = (TP+FP>0) ? (double)TP/(TP+FP) : 0.0;
        double recall    = (TP+FN>0) ? (double)TP/(TP+FN) : 0.0;
        double f1        = (precision+recall>0) ? 2.0*precision*recall/(precision+recall) : 0.0;
        double accuracy  = (double)(TP+TN)/totalNodes;
        out << fixed << setprecision(4);
        out << "  \"metrics\": {\n";
        out << "    \"precision\": " << precision << ", \"recall\": " << recall;
        out << ", \"f1\": " << f1 << ", \"accuracy\": " << accuracy << "\n  },\n";

        // Top SCCs
        out << "  \"topSCCs\": [\n";
        for (int i = 0; i < (int)topSCCs.size(); i++) {
            const auto& r = topSCCs[i];
            out << "    {\n";
            out << "      \"sccId\": " << r.sccId << ",\n";
            out << "      \"size\": " << r.size << ",\n";
            out << "      \"risk\": \"" << r.riskLabel << "\",\n";
            out << "      \"score\": " << r.totalScore << ",\n";
            out << fixed << setprecision(2);
            out << "      \"totalAmount\": " << r.totalAmount << ",\n";
            out << "      \"structuring\": " << r.structuringCount << ",\n";
            out << "      \"banksCount\": " << r.banks.size() << ",\n";
            out << "      \"truePositives\": " << r.truePositiveNodes << ",\n";
            out << "      \"falsePositives\": " << r.falsePositiveNodes << ",\n";
            out << "      \"s1\": " << r.r1_sizeScore << ", \"s2\": " << r.r2_currencyScore;
            out << ", \"s3\": " << r.r3_structuringScore << ", \"s4\": " << r.r4_crossBankScore;
            out << ", \"s5\": " << r.r5_amountScore << ",\n";

            // Currencies array
            out << "      \"currencies\": [";
            int ci = 0;
            for (const auto& c : r.currencies) {
                if (ci > 0) out << ", ";
                out << "\"" << c << "\"";
                ci++;
            }
            out << "],\n";

            // Node IDs array (limited to first 50 for network view)
            out << "      \"nodes\": [";
            int limit = min((int)r.nodes.size(), 50);
            for (int j = 0; j < limit; j++) {
                if (j > 0) out << ", ";
                out << r.nodes[j];
            }
            out << "]\n";

            out << "    }" << (i < (int)topSCCs.size()-1 ? "," : "") << "\n";
        }
        out << "  ],\n";

        // Network edges (internal edges for top SCCs, limited)
        out << "  \"networkEdges\": [\n";
        int edgeCount = 0;
        for (const auto& e : edges) {
            if (nodeToSCC.count(e.from) && nodeToSCC.count(e.to) &&
                nodeToSCC[e.from] == nodeToSCC[e.to]) {
                if (edgeCount > 0) out << ",\n";
                out << "    {\"from\": " << e.from << ", \"to\": " << e.to;
                out << fixed << setprecision(2);
                out << ", \"amount\": " << e.amount << ", \"currency\": \"" << e.currency << "\"}";
                edgeCount++;
                if (edgeCount >= 500) break;
            }
        }
        out << "\n  ],\n";

        // Node bank mapping for top SCC nodes
        out << "  \"nodeBanks\": {\n";
        int nbCount = 0;
        for (const auto& p : nodeToSCC) {
             int node = p.first;
             int sccIdx = p.second;
            if (nbCount > 0) out << ",\n";
            // We need the bank info — search in edges
            string bank = "Unknown";
            for (const auto& e : edges) {
                if (e.from == node) { bank = e.fromBank; break; }
                if (e.to == node)   { bank = e.toBank;   break; }
            }
            out << "    \"" << node << "\": \"" << bank << "\"";
            nbCount++;
        }
        out << "\n  }\n";

        out << "}\n";
        out.close();
        cout << "  Exported dashboard data to JSON (" << topSCCs.size() << " top SCCs, " << edgeCount << " edges)\n";
    }
};