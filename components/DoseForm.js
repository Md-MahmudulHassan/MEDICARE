'use client'
import { useState } from 'react'
import { api, DAYS } from '@/lib/client'
export default function DoseForm({ onSaved }) {
  const [f, setF] = useState({ name: '', time: '', slot: 1 }), [days, setDays] = useState([0, 1, 2, 3, 4, 5, 6]), [err, setErr] = useState('')
  const submit = async e => {
    e.preventDefault(); setErr('')
    try { await api('doses', { method: 'POST', body: { ...f, days } }); setF({ ...f, name: '' }); onSaved() } catch (x) { setErr(x.message) }
  }
  return (
    <form className="card" onSubmit={submit}><h2>Add a dose</h2>
      <div className="row">
        <label>Medicine<input required maxLength={19} value={f.name} onChange={e => setF({ ...f, name: e.target.value })} /></label>
        <label>Time<input type="time" required value={f.time} onChange={e => setF({ ...f, time: e.target.value })} /></label>
        <label>Slot<input type="number" min="1" max="8" style={{ width: 80 }} value={f.slot} onChange={e => setF({ ...f, slot: e.target.value })} /></label>
      </div>
      <div className="days">{DAYS.map((d, i) => <label key={d}><input type="checkbox" checked={days.includes(i)} onChange={() => setDays(days.includes(i) ? days.filter(x => x !== i) : [...days, i])} />{d}</label>)}</div>
      <button className="btn main">Save dose</button><p className="err" role="alert">{err}</p>
    </form>)
}
