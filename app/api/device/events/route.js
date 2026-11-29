import mongoose from 'mongoose'
import { deviceAuth, json, err, broadcast, Dose, Event, STATUSES } from '@/lib/server'
export const dynamic = 'force-dynamic'
export const POST = deviceAuth(async (req, ctx, dev) => {
  const { doseId, status, at } = await req.json()
  if (!STATUSES.includes(status)) return err('Bad status')
  const dose = mongoose.isValidObjectId(doseId) ? await Dose.findById(doseId) : null
  const ev = await Event.create({ device: dev._id, dose: dose && dose._id, name: dose ? dose.name : 'Unknown', status,
    at: at > 1e9 ? new Date(at * 1000) : new Date() })
  broadcast(dev._id, { type: 'event', event: ev })       // patient and caregivers are notified instantly
  return json({ ok: true }, 201)
})
