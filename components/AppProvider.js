'use client'
import { createContext, useContext, useState, useEffect, useCallback } from 'react'
import { useRouter } from 'next/navigation'
import { api, describe } from '@/lib/client'

const Ctx = createContext(null)
export const useApp = () => useContext(Ctx)

export default function AppProvider({ children }) {
  const router = useRouter()
  const [me, setMe] = useState(null), [status, setStatus] = useState({}), [doses, setDoses] = useState([]), [events, setEvents] = useState([])
  const [toasts, setToasts] = useState([]), [seen, setSeen] = useState(0)

  const load = useCallback(async () => {
    try {
      const [s, d, e] = await Promise.all([api('status'), api('doses'), api('events')])
      setStatus(s); setDoses(d); setEvents(e)
    } catch (x) { if (x.status === 401) router.replace('/login') }
  }, [router])

  useEffect(() => {
    api('me').then(setMe).catch(() => router.replace('/login'))
    if (!localStorage.seen) localStorage.seen = Date.now()
    setSeen(+localStorage.seen)
  }, [router])
  useEffect(() => { if (me) { load(); const t = setInterval(load, 15000); return () => clearInterval(t) } }, [me, load])

  useEffect(() => {                                   // live alerts from the pill box
    if (!me) return
    const es = new EventSource('/api/stream')
    es.onmessage = m => {
      const { type, event: ev } = JSON.parse(m.data); if (type !== 'event') return
      const text = describe(me, ev), id = Date.now() + Math.random()
      setToasts(t => [...t, { id, text, status: ev.status }]); setTimeout(() => setToasts(t => t.filter(x => x.id !== id)), 9000)
      if ('Notification' in window && Notification.permission === 'granted') new Notification('Pill dispenser', { body: text })
      load()
    }
    return () => es.close()
  }, [me, load])

  const markSeen = () => { localStorage.seen = Date.now(); setSeen(+localStorage.seen) }
  const signOut = async () => { await api('auth/logout', { method: 'POST' }); router.replace('/login') }
  if (!me) return <p className="boot">Loading…</p>
  const unread = events.filter(e => new Date(e.at).getTime() > seen).length
  return (
    <Ctx.Provider value={{ me, status, doses, events, load, signOut, unread, markSeen }}>
      {children}
      <div className="toasts" role="status" aria-live="polite">{toasts.map(t => <div key={t.id} className={'toast ' + t.status}>{t.text}</div>)}</div>
    </Ctx.Provider>)
}
