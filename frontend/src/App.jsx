import { useState, useEffect } from 'react'
import TopNav from './components/TopNav'
import Dashboard from './pages/Dashboard'

export default function App() {
  const [data, setData] = useState(null)
  const [loading, setLoading] = useState(true)

  useEffect(() => {
    fetch('/dashboard_data.json')
      .then(res => {
        if (!res.ok) throw new Error('No data file found')
        return res.json()
      })
      .then(d => { setData(d); setLoading(false) })
      .catch(() => setLoading(false))
  }, [])

  return (
    <div className="app">
      <TopNav />

      {loading ? (
        <div className="page active">
          <div className="loading-wrap">
            <div className="loading-spinner" />
            <div className="loading-text">Loading algorithm results...</div>
          </div>
        </div>
      ) : !data ? (
        <div className="page active">
          <div className="loading-wrap">
            <div style={{ fontSize: 14, color: 'var(--walnut)', textAlign: 'center', maxWidth: 420, lineHeight: 1.7 }}>
              <strong>No data found.</strong><br />
              Run the C++ algorithm first to generate <code>dashboard_data.json</code>:<br />
              <code style={{ display: 'inline-block', marginTop: 8, padding: '6px 12px', background: 'var(--cream-d)', borderRadius: 6 }}>
                g++ temp.cpp -o a.exe && a.exe
              </code>
            </div>
          </div>
        </div>
      ) : (
        <div className="page active">
          <Dashboard data={data} />
        </div>
      )}
    </div>
  )
}
