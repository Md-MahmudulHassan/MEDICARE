import { authed, json, err, newKey, sha, Device } from '@/lib/server'
export const POST = authed(async (req, ctx, { user, dev }) => {
  if (user.role !== 'patient') return err('Only the patient can do this', 403)
  const apiKey = newKey(); await Device.updateOne({ _id: dev._id }, { keyHash: sha(apiKey) })
  return json({ apiKey })
})
