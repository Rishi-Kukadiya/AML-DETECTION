import { useEffect, useState } from 'react'

function fmt(n) {
  if (n >= 1e12) return '$' + (n / 1e12).toFixed(2) + 'T'
  if (n >= 1e9)  return '$' + (n / 1e9).toFixed(2) + 'B'
  if (n >= 1e6)  return '$' + (n / 1e6).toFixed(2) + 'M'
  return '$' + Number(n).toLocaleString(undefined, { maximumFractionDigits: 0 })
}

function useCounter(target, duration = 800) {
  const [val, setVal] = useState(0)
  useEffect(() => {
    let cur = 0
    const step = target / (duration / 16)
    const t = setInterval(() => {
      cur += step
      if (cur >= target) { setVal(target); clearInterval(t) }
      else setVal(Math.floor(cur))
    }, 16)
    return () => clearInterval(t)
  }, [target, duration])
  return val
}

function Metric({ label, target, sub }) {
  const v = useCounter(target)
  return (
    <div className="metric-card">
      <div className="metric-label">{label}</div>
      <div className="metric-value">{v.toLocaleString()}</div>
      <div className="metric-sub">{sub}</div>
    </div>
  )
}

function RiskBar({ label, count, total, color }) {
  const pct = Math.max(2, Math.round((count / total) * 100))
  return (
    <div className="risk-row">
      <div className="risk-row-header">
        <span className="risk-row-label" style={{ color }}>{label}</span>
        <span className="risk-row-count">{count.toLocaleString()}</span>
      </div>
      <div className="risk-track">
        <div className="risk-fill" style={{ width: pct + '%', background: color }} />
      </div>
    </div>
  )
}

function SCCItem({ scc }) {
  const cls = scc.risk === 'HIGH' ? 'badge-high' : scc.risk === 'MEDIUM' ? 'badge-med' : 'badge-low'
  return (
    <div className="scc-item">
      <div>
        <div className="scc-name">SCC #{scc.sccId}</div>
        <div className="scc-sub">
          {scc.size.toLocaleString()} accounts · {scc.currencies.length} currencies · {fmt(scc.totalAmount)}
        </div>
      </div>
      <div className="scc-right">
        <span className={`badge ${cls}`}>{scc.risk}</span>
        <span className="score-pill">{scc.score}</span>
      </div>
    </div>
  )
}

export default function Dashboard({ data }) {
  const d = data
  const rd = d.riskDistribution
  const totalRisk = rd.high + rd.medium + rd.low
  const c = d.confusion
  const m = d.metrics

  return (
    <>
      <div className="page-title">Overview</div>
      <div className="page-subtitle">
        Kosaraju SCC Engine · HI-Small Dataset · Algorithm completed in {d.algorithmTime.toFixed(0)} ms
      </div>

      <div className="metrics">
        <Metric label="Total Accounts" target={d.totalNodes} sub="graph nodes" />
        <Metric label="Transactions" target={d.totalEdges} sub="directed edges" />
        <Metric label="SCCs Found" target={d.totalSCCs} sub="total cycles" />
        <Metric label="High Risk Cycles" target={rd.high} sub="flagged for review" />
      </div>

      <div className="row2">
        <div className="card">
          <div className="card-title">Risk Distribution</div>
          <RiskBar label="HIGH"   count={rd.high}   total={totalRisk} color="var(--red)" />
          <RiskBar label="MEDIUM" count={rd.medium} total={totalRisk} color="var(--amber)" />
          <RiskBar label="LOW"    count={rd.low}    total={totalRisk} color="var(--green)" />
          <div className="gt-box">
            <div className="gt-label">Ground truth laundering nodes</div>
            <div className="gt-value">{d.groundTruthLaundering.toLocaleString()} accounts</div>
          </div>
        </div>
        <div className="card">
          <div className="card-title">Top Suspicious SCCs</div>
          {d.topSCCs.slice(0, 5).map(scc => (
            <SCCItem key={scc.sccId} scc={scc} />
          ))}
        </div>
      </div>

      <div className="row2">
        <div className="card">
          <div className="card-title">Confusion Matrix</div>
          <div className="matrix-grid">
            <div className="matrix-cell" style={{ background: 'var(--green-bg)' }}>
              <div className="matrix-val" style={{ color: 'var(--green)' }}>{c.TP.toLocaleString()}</div>
              <div className="matrix-lbl" style={{ color: 'var(--green)' }}>True Positives</div>
            </div>
            <div className="matrix-cell" style={{ background: 'var(--red-bg)' }}>
              <div className="matrix-val" style={{ color: 'var(--red)' }}>{c.FP.toLocaleString()}</div>
              <div className="matrix-lbl" style={{ color: 'var(--red)' }}>False Positives</div>
            </div>
            <div className="matrix-cell" style={{ background: 'var(--amber-bg)' }}>
              <div className="matrix-val" style={{ color: 'var(--amber)' }}>{c.FN.toLocaleString()}</div>
              <div className="matrix-lbl" style={{ color: 'var(--amber)' }}>False Negatives</div>
            </div>
            <div className="matrix-cell" style={{ background: 'var(--cream-d)' }}>
              <div className="matrix-val" style={{ color: 'var(--espresso)' }}>{c.TN.toLocaleString()}</div>
              <div className="matrix-lbl" style={{ color: 'var(--text-3)' }}>True Negatives</div>
            </div>
          </div>
        </div>

        <div className="card">
          <div className="card-title">Accuracy Metrics</div>
          <div className="acc-row"><span className="acc-key">Precision</span><span className="acc-val green">{(m.precision * 100).toFixed(2)}%</span></div>
          <div className="acc-row"><span className="acc-key">Recall</span><span className="acc-val amber">{(m.recall * 100).toFixed(2)}%</span></div>
          <div className="acc-row"><span className="acc-key">F1 Score</span><span className="acc-val">{(m.f1 * 100).toFixed(2)}%</span></div>
          <div className="acc-row"><span className="acc-key">Accuracy</span><span className="acc-val green">{(m.accuracy * 100).toFixed(2)}%</span></div>
          <div className="acc-row"><span className="acc-key">Algorithm Time</span><span className="acc-val">{d.algorithmTime.toFixed(0)} ms</span></div>
          <div className="acc-row"><span className="acc-key">Laundering Ratio</span><span className="acc-val">{((d.groundTruthLaundering / d.totalNodes) * 100).toFixed(3)}%</span></div>
        </div>
      </div>

      <div className="card" style={{ marginBottom: 16 }}>
        <div className="card-title">SCC Size Distribution</div>
        <div className="size-grid">
          <div className="size-cell">
            <div className="size-val">{d.sizeDistribution.size1.toLocaleString()}</div>
            <div className="size-lbl">Size 1 (self-loops)</div>
          </div>
          <div className="size-cell">
            <div className="size-val">{d.sizeDistribution.size2to3.toLocaleString()}</div>
            <div className="size-lbl">Size 2–3</div>
          </div>
          <div className="size-cell">
            <div className="size-val">{d.sizeDistribution.size4to7.toLocaleString()}</div>
            <div className="size-lbl">Size 4–7</div>
          </div>
          <div className="size-cell">
            <div className="size-val">{d.sizeDistribution.size8plus.toLocaleString()}</div>
            <div className="size-lbl">Size 8+</div>
          </div>
        </div>
      </div>
    </>
  )
}
