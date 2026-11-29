import { authed, json, canEdit, User } from '@/lib/server'
export const dynamic = 'force-dynamic'
export const GET = authed(async (req, ctx, { user, dev }) => {
  const owner = await User.findById(dev.owner)
  const out = { name: user.name, email: user.email, role: user.role, patientName: owner.name, canEdit: canEdit(user) }
  if (user.role === 'patient') {
    out.inviteCode = dev.inviteCode
    out.caregivers = (await User.find({ device: dev._id })).map(c => c.name)
  }
  return json(out)
})
