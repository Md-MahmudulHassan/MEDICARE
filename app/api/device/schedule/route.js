import { deviceAuth, json, Dose } from '@/lib/server'
export const dynamic = 'force-dynamic'
export const GET = deviceAuth(async (req, ctx, dev) => {
  if (parseInt(new URL(req.url).searchParams.get('version')) === dev.version) return new Response(null, { status: 304 })
  const doses = await Dose.find({ device: dev._id, active: true }).sort('time')
  return json({ version: dev.version, doses: doses.map(d => ({ id: String(d._id), name: d.name, slot: d.slot || 0, time: d.time,
    days: d.days.reduce((m, x) => m | (1 << x), 0) })) })
})
