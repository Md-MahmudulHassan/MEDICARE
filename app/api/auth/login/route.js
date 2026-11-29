import bcrypt from 'bcryptjs'
import { h, err, json, signIn, User } from '@/lib/server'
export const POST = h(async req => {
  const { email, password } = await req.json()
  const user = await User.findOne({ email })
  if (!user || !(await bcrypt.compare(password || '', user.hash))) return err('Wrong email or password', 401)
  return signIn(json({ ok: true }), user)
})
