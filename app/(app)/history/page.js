'use client'
import { useState } from 'react'
import { useApp } from '@/components/AppProvider'
import { LABEL, fmt } from '@/lib/client'

export default function History() {
  const { me, events } = useApp(), [f, setF] = useState('all')
  const rows = events.filter(e => f === 'all' || e.status === f)
  return (<>
    <h1 className="title">{me.role === 'patient' ? 'History' : 'Activity'}</h1>
    <section className="card">
      <div className="filters" role="group" aria-label="Filter">{['all', 'taken', 'missed', 'dispensed'].map(k =>
        <button key={k} className={'fbtn' + (f === k ? ' sel' : '')} aria-pressed={f === k} onClick={() => setF(k)}>{k === 'all' ? 'All' : LABEL[k]}</button>)}</div>
      {rows.length ? <div className="scroll"><table><thead><tr><th>When</th><th>Medicine</th><th>Result</th></tr></thead><tbody>
        {rows.map(e => <tr key={e._id}><td>{fmt(e.at)}</td><td>{e.name}</td><td className={'tag ' + e.status}>{LABEL[e.status]}</td></tr>)}</tbody></table></div>
        : <p className="muted">No records.</p>}</section></>)
}
