export const DAYS = ['Sun', 'Mon', 'Tue', 'Wed', 'Thu', 'Fri', 'Sat']
export const LABEL = { taken: 'Taken', missed: 'Missed', dispensed: 'Dispensed' }
export const fmt = d => new Date(d).toLocaleString([], { day: 'numeric', month: 'short', hour: '2-digit', minute: '2-digit' })
export const dayStart = (d = new Date()) => new Date(d).setHours(0, 0, 0, 0)

export async function api(path, { method = 'GET', body } = {}) {
  const r = await fetch('/api/' + path, { method, body: body && JSON.stringify(body), headers: { 'Content-Type': 'application/json' } })
  const d = r.status === 204 ? {} : await r.json().catch(() => ({}))
  if (!r.ok) { const e = new Error(d.error || 'Request failed'); e.status = r.status; throw e }
  return d
}
export function describe(me, ev) {
  const p = me.role === 'patient', who = p ? 'You' : me.patientName
  return { dispensed: p ? `Time to take ${ev.name}` : `${ev.name} was dispensed for ${me.patientName}`,
    taken: p ? `Recorded: ${ev.name} taken` : `${who} took ${ev.name}`,
    missed: p ? `You missed ${ev.name}` : `${who} missed ${ev.name}` }[ev.status]
}
export function stateOf(events, doseId, since) {
  const s = events.filter(e => e.dose === doseId && new Date(e.at) >= since).map(e => e.status)
  return s.includes('taken') ? 'taken' : s.includes('missed') ? 'missed' : s.includes('dispensed') ? 'dispensed' : ''
}
export function nextDose(doses) {
  const now = new Date(), hm = now.toTimeString().slice(0, 5)
  for (let off = 0; off < 8; off++) {
    const day = (now.getDay() + off) % 7
    const c = doses.filter(d => d.active && d.days.includes(day) && (off > 0 || d.time > hm)).sort((a, b) => a.time.localeCompare(b.time))[0]
    if (c) return { dose: c, when: off === 0 ? 'Today' : off === 1 ? 'Tomorrow' : DAYS[day] }
  }
  return null
}
