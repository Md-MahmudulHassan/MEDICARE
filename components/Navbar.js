'use client'
import Link from 'next/link'
import { usePathname } from 'next/navigation'
import { useState } from 'react'
import { useApp } from './AppProvider'
import { Bell, Menu, Pill } from './Icons'
import { describe, fmt } from '@/lib/client'

const LINKS = [['/dashboard', 'Dashboard'], ['/schedule', 'Schedule'], ['/history', 'History'], ['/settings', 'Settings']]

export default function Navbar() {
  const path = usePathname(), { me, status, events, unread, markSeen, signOut } = useApp()
  const [open, setOpen] = useState(false), [bell, setBell] = useState(false)
  const initials = me.name.split(' ').map(w => w[0]).join('').slice(0, 2).toUpperCase()
  return (
    <header className="nav">
      <div className="nav-in">
        <Link href="/dashboard" className="brand"><Pill /> PillCare</Link>
        <button className="icon menu" aria-label="Menu" aria-expanded={open} onClick={() => setOpen(!open)}><Menu /></button>
        <nav className={'links' + (open ? ' open' : '')} aria-label="Main">
          {LINKS.map(([href, label]) => <Link key={href} href={href} onClick={() => setOpen(false)} className={path === href ? 'active' : ''} aria-current={path === href ? 'page' : undefined}>{label}</Link>)}
        </nav>
        <div className="right">
          <span className={'chip' + (status.online ? ' on' : '')} title={status.lastSeen ? 'Last seen ' + fmt(status.lastSeen) : 'Never connected'}><span className="dot" />{status.online ? 'Pill box online' : 'Pill box offline'}</span>
          <div className="pop">
            <button className="icon" aria-label={`Notifications, ${unread} new`} onClick={() => { setBell(!bell); if (bell) markSeen() }}><Bell />{unread > 0 && <span className="badge">{unread > 9 ? '9+' : unread}</span>}</button>
            {bell && <div className="menu-card" role="dialog" aria-label="Notifications">
              <div className="mc-head"><b>Notifications</b><button className="link" onClick={() => { markSeen(); setBell(false) }}>Mark all read</button></div>
              {events.slice(0, 8).map(e => <div key={e._id} className="note"><span className={'tag ' + e.status}>●</span><div>{describe(me, e)}<small>{fmt(e.at)}</small></div></div>)}
              {!events.length && <p className="muted pad">Nothing yet.</p>}
            </div>}
          </div>
          <div className="pop"><span className="avatar" title={`${me.name} (${me.role})`}>{initials}</span></div>
          <button className="link" onClick={signOut}>Sign out</button>
        </div>
      </div>
    </header>)
}
