'use client'
import { useApp } from '@/components/AppProvider'
import DoseForm from '@/components/DoseForm'
import { api, DAYS } from '@/lib/client'

export default function Schedule() {
  const { me, doses, load } = useApp()
  const act = async fn => { await fn(); load() }
  const times = [...new Set(doses.filter(d => d.active).map(d => d.time))].sort()
  return (<>
    <h1 className="title">{me.role === 'patient' ? 'My schedule' : 'Medicine timetable'}</h1>
    <section className="card"><h2>Weekly timetable</h2>
      {times.length ? <div className="scroll"><table className="grid"><thead><tr><th>Time</th>{DAYS.map(d => <th key={d}>{d}</th>)}</tr></thead><tbody>
        {times.map(t => <tr key={t}><th>{t}</th>{DAYS.map((_, i) => <td key={i}>{doses.filter(d => d.active && d.time === t && d.days.includes(i)).map(d => <span key={d._id} className="pc">{d.name}</span>)}</td>)}</tr>)}
      </tbody></table></div> : <p className="muted">No doses yet.{me.canEdit ? ' Add the first one below.' : ''}</p>}</section>
    {me.canEdit && <DoseForm onSaved={load} />}
    <section className="card"><h2>All doses</h2>
      {doses.length ? <div className="scroll"><table><thead><tr><th>Time</th><th>Medicine</th><th>Days</th>{me.canEdit && <th />}</tr></thead><tbody>
        {doses.map(d => <tr key={d._id}><td>{d.time}</td><td>{d.name}{!d.active && <span className="muted"> (paused)</span>}</td>
          <td>{d.days.length === 7 ? 'Every day' : d.days.map(i => DAYS[i]).join(', ')}</td>
          {me.canEdit && <td className="act"><button className="link" onClick={() => act(() => api('doses/' + d._id, { method: 'PUT', body: { active: !d.active } }))}>{d.active ? 'Pause' : 'Resume'}</button>
            <button className="link" onClick={() => confirm('Delete this dose?') && act(() => api('doses/' + d._id, { method: 'DELETE' }))}>Delete</button></td>}</tr>)}
      </tbody></table></div> : <p className="muted">Nothing here yet.</p>}</section></>)
}
