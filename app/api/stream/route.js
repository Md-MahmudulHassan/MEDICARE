import { authed, hub } from '@/lib/server'
export const dynamic = 'force-dynamic'
export const runtime = 'nodejs'
export const GET = authed(async (req, ctx, { dev }) => {
  const id = String(dev._id), enc = new TextEncoder(); let ctl, ping
  const done = () => { clearInterval(ping); hub.get(id)?.delete(ctl) }
  const stream = new ReadableStream({
    start(c) {
      ctl = c; if (!hub.has(id)) hub.set(id, new Set()); hub.get(id).add(c)
      c.enqueue(enc.encode(': connected\n\n'))
      ping = setInterval(() => { try { c.enqueue(enc.encode(': ping\n\n')) } catch { done() } }, 25000)
      req.signal.addEventListener('abort', done)
    },
    cancel: done })
  return new Response(stream, { headers: { 'Content-Type': 'text/event-stream', 'Cache-Control': 'no-cache, no-transform',
    Connection: 'keep-alive', 'X-Accel-Buffering': 'no' } })
})
