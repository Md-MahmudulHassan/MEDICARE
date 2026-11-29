import { authed, json } from '@/lib/server'
export const dynamic = 'force-dynamic'
export const GET = authed(async (req, ctx, { dev }) => json({ lastSeen: dev.lastSeen, online: !!dev.lastSeen && Date.now() - dev.lastSeen < 120000 }))
