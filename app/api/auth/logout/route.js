import { json } from '@/lib/server'
export async function POST() { const r = json({ ok: true }); r.cookies.set('token', '', { path: '/', maxAge: 0 }); return r }
