#include <iostream>
#include <fstream>
#include <chrono>
#include <vector>
#include <string>
#include "json.hpp"
#include "Graph.hpp"
#include "Tarjan.hpp"
#include "Kosaraju.hpp"

using json = nlohmann::json;
using namespace std::chrono;


class GraphParser : public nlohmann::json_sax<json> {
public:
    FinancialGraph* graph;
    int edge_count = 0;

    struct TempEdge {
        int from, to;
        double amt;
        std::string curr;
    } temp;
    int element_index = 0;
    bool binary(json::binary_t& val) override { return true; }
    bool number_float(number_float_t val, const std::string& s) override { 
        if (element_index == 2) temp.amt = val;
        element_index++;
        return true; 
    }

    bool number_integer(number_integer_t val) override { 
        if (element_index == 0) temp.from = (int)val;
        else if (element_index == 1) temp.to = (int)val;
        else if (element_index == 2) temp.amt = (double)val;
        element_index++;
        return true; 
    }

    bool number_unsigned(number_unsigned_t val) override { 
        if (element_index == 0) temp.from = (int)val;
        else if (element_index == 1) temp.to = (int)val;
        element_index++;
        return true; 
    }

    bool string(std::string& val) override { 
        if (element_index == 3) temp.curr = val;
        element_index++;
        return true; 
    }

    bool boolean(bool val) override { 
        graph->addEdge(temp.from, temp.to, temp.amt, temp.curr, val);
        element_index = 0; 
        if (++edge_count % 1000000 == 0) std::cout << "  ... " << edge_count << " edges loaded" << std::endl;
        return true; 
    }

    
    bool key(std::string& val) override { return true; }
    bool null() override { return true; }
    bool start_object(std::size_t elements) override { return true; }
    bool end_object() override { return true; }
    bool start_array(std::size_t elements) override { return true; }
    bool end_array() override { return true; }


    bool parse_error(std::size_t position, const std::string& last_token, const json::exception& ex) override {
        std::cerr << "Parse error at " << position << ": " << ex.what() << std::endl;
        return false;
    }
};

int main() {
    int numNodes = 1035553; 
    FinancialGraph graph(numNodes);

    std::cout << "Stream-loading graph.json (Memory Efficient)..." << std::endl;
    std::ifstream file("../output/graph.json");
    if (!file.is_open()) {
        std::cerr << "Could not open graph.json!" << std::endl;
        return 1;
    }
    
    GraphParser handler;
    handler.graph = &graph;
    
    json::sax_parse(file, &handler);
    file.close();

    std::cout << "Graph loaded successfully with " << handler.edge_count << " edges." << std::endl;


    std::cout << "Running Tarjan's..." << std::endl;
    TarjanSCC tarjan;
    auto startT = high_resolution_clock::now();
    auto sccsT = tarjan.findSCCs(graph);
    auto endT = high_resolution_clock::now();
    std::cout << "Tarjan: " << duration_cast<milliseconds>(endT - startT).count() << "ms | SCCs: " << sccsT.size() << std::endl;

    
    std::cout << "Running Kosaraju's..." << std::endl;
    KosarajuSCC kosaraju;
    auto startK = high_resolution_clock::now();
    auto sccsK = kosaraju.findSCCs(graph);
    auto endK = high_resolution_clock::now();
    std::cout << "Kosaraju: " << duration_cast<milliseconds>(endK - startK).count() << "ms | SCCs: " << sccsK.size() << std::endl;

    return 0;
}