import bcrypt from 'bcryptjs'
import crypto from 'crypto'
import { h, err, json, signIn, newKey, sha, User, Device } from '@/lib/server'
export const POST = h(async req => {
  const { name, email, password, role, inviteCode } = await req.json()
  if (!name || !email || !password || password.length < 6) return err('Enter your name, email and a password of 6+ characters')
  if (!['patient', 'caregiver'].includes(role)) return err('Choose patient or caregiver')
  if (await User.findOne({ email })) return err('That email is already registered')
  const hash = await bcrypt.hash(password, 10)
  if (role === 'caregiver') {
    const dev = await Device.findOne({ inviteCode: String(inviteCode || '').trim().toUpperCase() })
    if (!dev) return err('Invite code not found. Ask the patient for it.')
    const user = await User.create({ name, email, hash, role, device: dev._id })
    return signIn(json({ ok: true }, 201), user)
  }
  const user = await User.create({ name, email, hash, role })
  const apiKey = newKey()
  await Device.create({ owner: user._id, keyHash: sha(apiKey), inviteCode: crypto.randomBytes(3).toString('hex').toUpperCase() })
  return signIn(json({ ok: true, apiKey }, 201), user)
})
