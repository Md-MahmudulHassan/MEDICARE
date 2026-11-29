import { authed, json, err, canEdit, clean, valid, Dose, Device } from '@/lib/server'
export const dynamic = 'force-dynamic'
export const GET = authed(async (req, ctx, { dev }) => json(await Dose.find({ device: dev._id }).sort('time')))
export const POST = authed(async (req, ctx, { user, dev }) => {
  if (!canEdit(user)) return err('Only a caregiver can change the schedule', 403)
  const d = clean(await req.json())
  if (!d.name || !d.time || !valid(d)) return err('Enter a medicine name and a time like 08:00')
  const dose = await Dose.create({ ...d, device: dev._id })
  await Device.updateOne({ _id: dev._id }, { $inc: { version: 1 } })
  return json(dose, 201)
})
