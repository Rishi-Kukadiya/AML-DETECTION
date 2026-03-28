const fs       = require("fs");
const path     = require("path");
const readline = require("readline");


const DATA_DIR   = path.join(__dirname, "..", "data");
const OUTPUT_DIR = path.join(__dirname, "..", "output");
if (!fs.existsSync(OUTPUT_DIR)) fs.mkdirSync(OUTPUT_DIR, { recursive: true });


function findFile(dir, keyword) {
  const files = fs.readdirSync(dir);
  const match = files.find(f => f.toLowerCase().includes(keyword.toLowerCase()));
  if (!match) {
    console.error(`    No file containing "${keyword}" found in ${dir}`);
    console.error(`    Files present: ${files.join(", ")}`);
    process.exit(1);
  }
  console.log(`      "${keyword}" → ${match}`);
  return path.join(dir, match);
}

console.log("\n  Detecting filenames …");
const TRANS_FILE    = findFile(DATA_DIR, "Trans");
const PATTERNS_FILE = findFile(DATA_DIR, "Pattern");


function normaliseTs(raw) {
  raw = (raw || "").trim();
  const dmy = raw.match(/^(\d{2})-(\d{2})-(\d{4})\s+(\d{2}:\d{2})/);
  if (dmy) return `${dmy[3]}-${dmy[2]}-${dmy[1]} ${dmy[4]}`;
  const ymd = raw.match(/^(\d{4})\/(\d{2})\/(\d{2})\s+(\d{2}:\d{2})/);
  if (ymd) return `${ymd[1]}-${ymd[2]}-${ymd[3]} ${ymd[4]}`;
  return raw;
}

function txKey(ts, fromBank, fromAcc, toBank, toAcc, amount, currency) {
  return `${normaliseTs(ts)}|${fromBank.trim()}|${fromAcc.trim()}|${toBank.trim()}|${toAcc.trim()}|${parseFloat(amount).toFixed(2)}|${currency.trim()}`;
}


console.log("\  Reading Pattern file …");
const launderingKeys = new Set();
let   patternCount   = 0;

const patternLines = fs.readFileSync(PATTERNS_FILE, "utf8").split("\n");

for (const raw of patternLines) {
  const line = raw.trim();
  if (!line) continue;
  if (line.startsWith("BEGIN LAUNDERING ATTEMPT")) { patternCount++; continue; }
  if (line.startsWith("END LAUNDERING ATTEMPT"))   continue;

  const p = line.split(",");
  if (p.length < 11) continue;

  const [ts, fromBank, fromAcc, toBank, toAcc, , , amtPaid, payCurr] = p;
  launderingKeys.add(txKey(ts, fromBank, fromAcc, toBank, toAcc, amtPaid, payCurr));
}

console.log(`  ${patternCount} laundering patterns → ${launderingKeys.size} flagged tx keys`);

console.log("\n  Streaming Transactions CSV line by line …");
console.log("    This will take 1–3 minutes. Progress shown every 100k rows.\n");

const nodeIndex      = new Map();
const nodes          = [];
const adjacency      = [];
const launderingTxns = [];

let totalTx = 0, launderingTx = 0, normalTx = 0;
const currencies = {}, paymentFormats = {};


let SEP = "\t";
const COL = {};
let toAccCol = -1;

function getOrCreateNode(bank, acc) {
  const key = `${bank.trim()}_${acc.trim()}`;
  if (!nodeIndex.has(key)) {
    const id = nodes.length;
    nodeIndex.set(key, id);
    nodes.push({ id, bank: bank.trim(), acc: acc.trim(), isLaunderingNode: false });
    adjacency.push([]);
  }
  return nodeIndex.get(key);
}

function processLine(line, lineNum) {
  if (!line.trim()) return;
  if (lineNum === 1) {
    SEP = line.includes("\t") ? "\t" : ",";
    const headers = line.split(SEP);
    let accountOccurrences = 0;
    headers.forEach((h, i) => {
      const trimmed = h.trim();
      COL[trimmed] = i;
      if (trimmed === "Account") {
        accountOccurrences++;
        if (accountOccurrences === 2) toAccCol = i;
      }
    });
    const fromAccCol = COL["Account"];
    console.log(`    Separator   : ${SEP === "\t" ? "TAB" : "COMMA"}`);
    console.log(`    fromAcc col : ${fromAccCol}  toAcc col : ${toAccCol}  label col : ${COL["Is Laundering"]}`);
    return;
  }

  if (toAccCol === -1) return;

  const parts = line.split(SEP);
  if (parts.length < 10) return;

  const ts       = parts[COL["Timestamp"]]         || "";
  const fromBank = parts[COL["From Bank"]]          || "";
  const fromAcc  = parts[COL["Account"]]            || "";
  const toBank   = parts[COL["To Bank"]]            || "";
  const toAcc    = parts[toAccCol]                  || "";
  const amtPaid  = parts[COL["Amount Paid"]]        || "0";
  const payCurr  = parts[COL["Payment Currency"]]   || "";
  const payFmt   = parts[COL["Payment Format"]]     || "";
  const csvLabel = parseInt(parts[COL["Is Laundering"]] || "0", 10);

  const key = txKey(ts, fromBank, fromAcc, toBank, toAcc, amtPaid, payCurr);
  const isLaundering = (csvLabel === 1 || launderingKeys.has(key)) ? 1 : 0;

  totalTx++;
  if (isLaundering === 1) launderingTx++; else normalTx++;
  currencies[payCurr]      = (currencies[payCurr]      || 0) + 1;
  paymentFormats[payFmt]   = (paymentFormats[payFmt]   || 0) + 1;

  const fromId = getOrCreateNode(fromBank, fromAcc);
  const toId   = getOrCreateNode(toBank,   toAcc);

  if (isLaundering === 1) {
    nodes[fromId].isLaunderingNode = true;
    nodes[toId].isLaunderingNode   = true;
    launderingTxns.push({
      timestamp    : normaliseTs(ts),
      fromBank     : fromBank.trim(),
      fromAcc      : fromAcc.trim(),
      toBank       : toBank.trim(),
      toAcc        : toAcc.trim(),
      amountPaid   : parseFloat(amtPaid) || 0,
      currency     : payCurr,
      paymentFormat: payFmt,
      fromNodeId   : fromId,
      toNodeId     : toId,
    });
  }

  adjacency[fromId].push({
    to          : toId,
    amount      : parseFloat(amtPaid) || 0,
    currency    : payCurr,
    isLaundering,
  });

  if (totalTx % 100000 === 0) {
    process.stdout.write(`      ${totalTx.toLocaleString()} rows processed …\r`);
  }
}

async function streamCSV() {
  return new Promise((resolve, reject) => {
    const rl = readline.createInterface({
      input      : fs.createReadStream(TRANS_FILE, { encoding: "utf8" }),
      crlfDelay  : Infinity,
    });
    let lineNum = 0;
    rl.on("line",  line => processLine(line, ++lineNum));
    rl.on("close", ()   => resolve(lineNum));
    rl.on("error", reject);
  });
}


async function writeOutputs() {
  console.log("\n\n  Writing output files …");

  const edgeCount = adjacency.reduce((s, a) => s + a.length, 0);
  const graph = { nodeCount: nodes.length, edgeCount, nodes, adjacency };
  fs.writeFileSync(path.join(OUTPUT_DIR, "graph.json"), JSON.stringify(graph));
  console.log(`      graph.json        (${nodes.length} nodes, ${edgeCount} edges)`);

  fs.writeFileSync(
    path.join(OUTPUT_DIR, "laundering_txns.json"),
    JSON.stringify(launderingTxns, null, 2)
  );
  console.log(`     laundering_txns.json  (${launderingTxns.length} flagged txns)`);
  const stats = {
    totalTransactions : totalTx,
    launderingTx,
    normalTx,
    launderingRatio   : ((launderingTx / totalTx) * 100).toFixed(3) + "%",
    totalNodes        : nodes.length,
    launderingNodes   : nodes.filter(n => n.isLaunderingNode).length,
    totalEdges        : edgeCount,
    currencies,
    paymentFormats,
  };
  fs.writeFileSync(path.join(OUTPUT_DIR, "stats.json"), JSON.stringify(stats, null, 2));
  console.log(`     stats.json`);

  console.log("\n  Parsing complete!");
  console.log("═══════════════════════════════════════════");
  console.log(`   Total transactions : ${totalTx.toLocaleString()}`);
  console.log(`   Laundering txns    : ${launderingTx.toLocaleString()} (${stats.launderingRatio})`);
  console.log(`   Normal txns        : ${normalTx.toLocaleString()}`);
  console.log(`   Graph nodes        : ${nodes.length.toLocaleString()} accounts`);
  console.log(`   Graph edges        : ${edgeCount.toLocaleString()} transactions`);
  console.log(`   Laundering nodes   : ${stats.launderingNodes.toLocaleString()} accounts`);
  console.log("═══════════════════════════════════════════");
  console.log("   Next → run the C++ SCC engine on output/graph.json");
}


(async () => {
  try {
    const totalLines = await streamCSV();
    console.log(`\n      Stream complete — ${totalLines.toLocaleString()} lines read`);
    await writeOutputs();
  } catch (err) {
    console.error("\n  Fatal error:", err.message);
    process.exit(1);
  }
})();