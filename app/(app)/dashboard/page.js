'use client'
import { useApp } from '@/components/AppProvider'
import { LABEL, DAYS, dayStart, stateOf, nextDose, fmt, describe } from '@/lib/client'

export default function Dashboard() {
  const { me, doses, events } = useApp(), isP = me.role === 'patient'
  const t0 = dayStart(), day = new Date().getDay()
  const today = doses.filter(d => d.active && d.days.includes(day)).sort((a, b) => a.time.localeCompare(b.time))
  const st = d => stateOf(events, d._id, t0), pending = today.filter(d => st(d) === 'dispensed')
  const week = [...Array(7)].map((_, i) => {
    const s = dayStart(new Date(Date.now() - (6 - i) * 864e5)), e = s + 864e5
    const ev = events.filter(x => { const t = new Date(x.at).getTime(); return t >= s && t < e })
    return { label: DAYS[new Date(s).getDay()], taken: ev.filter(x => x.status === 'taken').length, missed: ev.filter(x => x.status === 'missed').length }
  })
  const tk = week.reduce((a, d) => a + d.taken, 0), ms = week.reduce((a, d) => a + d.missed, 0)
  const adh = tk + ms ? Math.round(100 * tk / (tk + ms)) : null, peak = Math.max(1, ...week.map(d => d.taken + d.missed))
  const nx = nextDose(doses)
  return (<>
    <h1 className="title">{isP ? `Hello, ${me.name.split(' ')[0]}` : `Caring for ${me.patientName}`}</h1>
    {isP && pending.length > 0 && <div className="banner" role="alert">Time to take {pending.map(d => d.name).join(', ')}. Press the button on the pill box once you have taken it.</div>}
    <div className="stats">
      <div className="stat"><small>Today</small><b>{today.filter(d => st(d) === 'taken').length}/{today.length}</b><span>doses taken</span></div>
      <div className="stat"><small>Next dose</small><b>{nx ? nx.dose.time : '—'}</b><span>{nx ? `${nx.when} · ${nx.dose.name}` : 'Nothing scheduled'}</span></div>
      <div className="stat"><small>7-day adherence</small><b>{adh === null ? '—' : adh + '%'}</b><span>{tk} taken, {ms} missed</span></div>
    </div>
    <section className="card"><h2>Today</h2><div className="strip">{today.length ? today.map(d => { const s = st(d)
      return <div key={d._id} className={'slot ' + s}><div className="pillc">{d.time}</div><b>{d.name}</b><small>{s ? LABEL[s] : 'Upcoming'}</small></div> }) : <p className="muted">No doses today.</p>}</div></section>
    <div className="two">
      <section className="card"><h2>Last 7 days</h2><div className="chart" role="img" aria-label={`Doses taken and missed over the last 7 days. Adherence ${adh ?? 'unknown'} percent.`}>
        {week.map((d, i) => <div key={i} className="bar"><div className="stack">
          <i className="m" style={{ height: d.missed / peak * 100 + '%' }} /><i className="t" style={{ height: d.taken / peak * 100 + '%' }} /></div><small>{d.label}</small></div>)}</div>
        <p className="legend"><span className="k t" /> Taken <span className="k m" /> Missed</p></section>
      <section className="card"><h2>Recent activity</h2>
        {events.slice(0, 6).map(e => <div key={e._id} className="note"><span className={'tag ' + e.status}>●</span><div>{describe(me, e)}<small>{fmt(e.at)}</small></div></div>)}
        {!events.length && <p className="muted">Nothing recorded yet.</p>}</section>
    </div></>)
}
