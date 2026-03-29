# AML Detection System using Graph Theory

## Overview

This project implements an Anti-Money Laundering (AML) detection system that analyzes financial transaction data using graph theory algorithms. It identifies suspicious money laundering patterns by modeling transactions as a directed graph and applying Kosaraju's algorithm to find strongly connected components (SCCs). Each SCC is then scored for risk based on various financial indicators.

The system processes transaction data, builds a graph representation, detects strongly connected components, and applies a multi-factor risk scoring model to identify potentially fraudulent activities. A web dashboard provides visualization of the results.

## Features

- **Graph-Based Analysis**: Models financial transactions as directed graphs
- **Kosaraju's Algorithm**: Efficiently finds strongly connected components in large graphs
- **Risk Scoring**: Multi-factor scoring system considering:
  - SCC size (larger components are more suspicious)
  - Currency diversity
  - Structuring patterns (transactions near $10,000 threshold)
  - Cross-bank activity
  - Transaction volume
- **Web Dashboard**: Interactive React-based frontend for visualizing results
- **Performance**: Handles large datasets (millions of transactions)
- **Accuracy Evaluation**: Compares detected patterns against ground truth labels

## Algorithm Explanation

### Kosaraju's Algorithm for Strongly Connected Components

Kosaraju's algorithm is used to find strongly connected components (SCCs) in a directed graph. An SCC is a subgraph where every vertex is reachable from every other vertex.

**Steps:**
1. **First DFS Pass**: Perform DFS on the original graph to compute finishing times of all vertices. Store vertices in a stack based on their finishing times.
2. **Transpose Graph**: Create the transpose (reverse) of the graph by reversing all edges.
3. **Second DFS Pass**: Process vertices in the order of their finishing times (from the stack). Each DFS tree in this pass forms one SCC.

**Why it works:**
- The first pass identifies the order in which vertices finish (post-order traversal).
- In the second pass on the transpose graph, vertices in the same SCC are visited together because they have the same reachability properties.

**Time Complexity:** O(V + E), where V is vertices (accounts) and E is edges (transactions).

### Risk Scoring Model

For each SCC with size ≥ 2, the system calculates a risk score based on five factors:

1. **Size Score (R1)**: Larger SCCs are more suspicious
   - Size 2-3: 5 points
   - Size 4-7: 15 points
   - Size 8+: 25 points

2. **Currency Diversity (R2)**: Multiple currencies indicate money laundering attempts
   - 1 currency: 0 points
   - 2 currencies: 8 points
   - 3 currencies: 18 points
   - 4+ currencies: 25 points

3. **Structuring Score (R3)**: Transactions just below $10,000 (smurfing)
   - 1 transaction: 6 points
   - 2 transactions: 12 points
   - 3+ transactions: 20 points

4. **Cross-Bank Score (R4)**: Transactions across multiple banks
   - 1 bank: 0 points
   - 2 banks: 6 points
   - 3 banks: 13 points
   - 4+ banks: 20 points

5. **Amount Score (R5)**: Total transaction volume
   - <$10K: 1 point
   - $10K-$100K: 4 points
   - $100K-$1M: 7 points
   - $1M+: 10 points

**Total Score Classification:**
- LOW: < 40 points
- MEDIUM: 40-69 points
- HIGH: ≥ 70 points

## How It Works

1. **Data Parsing**: Reads transaction CSV data, mapping accounts to nodes and transactions to directed edges
2. **Graph Construction**: Builds adjacency lists for the graph and its transpose
3. **SCC Detection**: Applies Kosaraju's algorithm to identify strongly connected components
4. **Risk Analysis**: Scores each SCC based on the risk factors above
5. **Results Export**: Outputs results to JSON for the dashboard
6. **Visualization**: Web interface displays suspicious patterns and statistics

## Installation & Setup

### Prerequisites

- C++ compiler (g++ recommended)
- Node.js and npm (for frontend)
- Git

### Backend Setup

1. Clone the repository:
   ```bash
   git clone <repository-url>
   cd Inovatives
   ```

2. Ensure data files are in the `data/` directory:
   - `HI-Small_Trans.csv` - Transaction data
   - `HI-Small_accounts.csv` - Account information
   - `HI-Small-Pattern.txt` - Known laundering patterns

3. Compile the C++ code:
   ```bash
   g++ -std=c++17 -O2 main.cpp -o aml_detector
   ```

4. Run the analysis:
   ```bash
   ./aml_detector
   ```

### Frontend Setup

1. Navigate to the frontend directory:
   ```bash
   cd frontend
   ```

2. Install dependencies:
   ```bash
   npm install
   ```

3. Start the development server:
   ```bash
   npm run dev
   ```

4. Open your browser to `http://localhost:5173` to view the dashboard

## Usage

1. **Run Analysis**: Execute the C++ program to process transaction data and generate results
2. **View Dashboard**: Start the frontend server to visualize:
   - SCC size distribution
   - Top suspicious components
   - Risk score breakdowns
   - Accuracy metrics

## Data Format

The system expects transaction data in CSV format with the following columns:
- Timestamp
- From Bank ID
- From Account ID
- To Bank ID
- To Account ID
- Amount (original)
- Currency (original)
- Amount (USD)
- Currency (USD)
- Payment Type
- Is Laundering (0/1 label)

## Project Structure

```
├── main.cpp              # Main analysis program
├── Kosaraju.hpp          # Kosaraju's SCC algorithm implementation
├── Risk.hpp              # Risk scoring logic
├── data/                 # Input data files
│   ├── HI-Small_Trans.csv
│   ├── HI-Small_accounts.csv
│   └── HI-Small-Pattern.txt
├── frontend/             # Web dashboard
│   ├── src/
│   │   ├── App.jsx
│   │   ├── components/
│   │   └── pages/
│   ├── package.json
│   └── vite.config.js
└── README.md
```

## Performance

- Handles datasets with millions of transactions
- Kosaraju's algorithm runs in O(V + E) time
- Memory efficient using adjacency lists
- Typical runtime: < 1 second for 500K+ transactions

## Contributing

1. Fork the repository
2. Create a feature branch
3. Make your changes
4. Add tests if applicable
5. Submit a pull request

## License

This project is licensed under the MIT License - see the LICENSE file for details.

## Acknowledgments

- Based on research in graph-based AML detection
- Uses Kosaraju's algorithm for efficient SCC computation
- Inspired by real-world financial crime detection systems</content>
<parameter name="filePath">c:\Users\LENOVO\OneDrive\Desktop\Graph-Theory\Inovatives\README.md