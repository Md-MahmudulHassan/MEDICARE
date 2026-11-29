'use client'
import { useState } from 'react'
import Link from 'next/link'
import { useRouter } from 'next/navigation'
import { api } from '@/lib/client'
import { Pill } from './Icons'

export default function AuthForm({ mode }) {
  const reg = mode === 'register', router = useRouter()
  const [role, setRole] = useState('patient'), [f, setF] = useState({}), [err, setErr] = useState(''), [busy, setBusy] = useState(false)
  const set = k => e => setF({ ...f, [k]: e.target.value })
  const submit = async e => {
    e.preventDefault(); setErr(''); setBusy(true)
    try {
      const d = await api('auth/' + mode, { method: 'POST', body: { ...f, role } })
      if (d.apiKey) sessionStorage.newKey = d.apiKey
      router.replace('/dashboard')
    } catch (x) { setErr(x.message); setBusy(false) }
  }
  return (
    <div className="auth">
      <aside className="hero"><div className="brand big"><Pill /> PillCare</div>
        <h1>Medicine on time, peace of mind for everyone.</h1>
        <p>A smart pill box that reminds the patient, and tells caregivers the moment a dose is taken.</p></aside>
      <form className="auth-card" onSubmit={submit}>
        <h2>{reg ? 'Create your account' : 'Welcome back'}</h2>
        {reg && <div className="roles" role="radiogroup" aria-label="I am a">
          {[['patient', 'Patient', 'I take the medicine and use the pill box'], ['caregiver', 'Caregiver', 'I look after a patient']].map(([r, t, s]) =>
            <button type="button" key={r} role="radio" aria-checked={role === r} className={'role' + (role === r ? ' sel' : '')} onClick={() => setRole(r)}>{t}<span>{s}</span></button>)}
        </div>}
        {reg && <label>Your name<input required value={f.name || ''} onChange={set('name')} /></label>}
        <label>Email<input type="email" required autoComplete="username" value={f.email || ''} onChange={set('email')} /></label>
        <label>Password<input type="password" required minLength={6} autoComplete={reg ? 'new-password' : 'current-password'} value={f.password || ''} onChange={set('password')} /></label>
        {reg && role === 'caregiver' && <label>Patient's invite code<input required placeholder="e.g. A1B2C3" value={f.inviteCode || ''} onChange={set('inviteCode')} /></label>}
        <button className="btn main wide" disabled={busy}>{busy ? 'Please wait…' : reg ? 'Create account' : 'Sign in'}</button>
        <p className="err" role="alert">{err}</p>
        <p className="muted">{reg ? 'Already registered?' : 'New here?'} <Link href={reg ? '/login' : '/register'}>{reg ? 'Sign in' : 'Create an account'}</Link></p>
      </form>
    </div>)
}
