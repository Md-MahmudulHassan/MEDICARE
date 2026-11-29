import { authed, json, err, canEdit, clean, valid, Dose, Device } from '@/lib/server'
export const dynamic = 'force-dynamic'
export const PUT = authed(async (req, { params }, { user, dev }) => {
  if (!canEdit(user)) return err('Only a caregiver can change the schedule', 403)
  const d = clean(await req.json()); if (!valid(d)) return err('Invalid dose')
  const dose = await Dose.findOneAndUpdate({ _id: params.id, device: dev._id }, d, { new: true })
  if (!dose) return err('Dose not found', 404)
  await Device.updateOne({ _id: dev._id }, { $inc: { version: 1 } })
  return json(dose)
})
export const DELETE = authed(async (req, { params }, { user, dev }) => {
  if (!canEdit(user)) return err('Only a caregiver can change the schedule', 403)
  await Dose.deleteOne({ _id: params.id, device: dev._id })
  await Device.updateOne({ _id: dev._id }, { $inc: { version: 1 } })
  return new Response(null, { status: 204 })
})
