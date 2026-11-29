'use client'
import { useState, useEffect } from 'react'
import { useApp } from '@/components/AppProvider'
import { api, fmt } from '@/lib/client'

export default function Settings() {
  const { me, status } = useApp(), isP = me.role === 'patient'
  const [key, setKey] = useState(''), [copied, setCopied] = useState(false), [perm, setPerm] = useState('')
  useEffect(() => { setKey(sessionStorage.newKey || ''); setPerm('Notification' in window ? Notification.permission : 'unsupported') }, [])
  const copy = t => { navigator.clipboard?.writeText(t); setCopied(true); setTimeout(() => setCopied(false), 1500) }
  const newKey = async () => { if (confirm('Make a new device key? The old one stops working.')) { const d = await api('device/rotate-key', { method: 'POST' }); sessionStorage.newKey = d.apiKey; setKey(d.apiKey) } }
  return (<>
    <h1 className="title">Settings</h1>
    <section className="card"><h2>Profile</h2><p><b>{me.name}</b><br /><span className="muted">{me.email} · {isP ? 'Patient' : 'Caregiver'}</span></p>
      {!isP && <p>Linked patient: <b>{me.patientName}</b></p>}</section>
    <section className="card"><h2>Notifications</h2>
      <p className="muted">Alerts appear in the bell while this site is open. Browser notifications also work when the tab is in the background.</p>
      {perm === 'default' && <button className="btn main" onClick={async () => setPerm(await Notification.requestPermission())}>Turn on browser notifications</button>}
      {perm === 'granted' && <p><b>Browser notifications are on.</b></p>}
      {perm === 'denied' && <p>Notifications are blocked. Allow them in your browser's site settings.</p>}
      {perm === 'unsupported' && <p>This browser does not support notifications.</p>}</section>
    {isP && <section className="card"><h2>Pill box and caregivers</h2>
      <p>Pill box: <b>{status.online ? 'online' : 'offline'}</b>{status.lastSeen && <span className="muted"> · last seen {fmt(status.lastSeen)}</span>}</p>
      <p>Caregiver invite code</p><p><span className="code">{me.inviteCode}</span> <button className="link" onClick={() => copy(me.inviteCode)}>{copied ? 'Copied' : 'Copy'}</button></p>
      <p className="muted">Linked caregivers: {me.caregivers?.length ? me.caregivers.join(', ') : 'none yet'}</p>
      <hr />
      <p>Device key for the ESP32 (<code>API_KEY</code> in the firmware)</p>
      {key ? <><div className="key">{key}</div><p className="muted">Copy it now. After you leave this browser session it cannot be shown again.</p></> : <p className="muted">Hidden for security.</p>}
      <button className="link" onClick={newKey}>Generate a new device key</button></section>}</>)
}
