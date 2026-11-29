import mongoose from 'mongoose'
import crypto from 'crypto'
import jwt from 'jsonwebtoken'
import { cookies } from 'next/headers'
import { NextResponse } from 'next/server'
const { Schema } = mongoose

// ---- database ----
const cache = global._mongo || (global._mongo = { conn: null, p: null })
export async function db() {
  if (cache.conn) return cache.conn
  cache.p = cache.p || mongoose.connect(process.env.MONGODB_URI)
  return (cache.conn = await cache.p)
}
const m = (n, s) => mongoose.models[n] || mongoose.model(n, s)
export const User = m('User', new Schema({ name: String, email: { type: String, unique: true }, hash: String,
  role: { type: String, enum: ['patient', 'caregiver'] }, device: Schema.Types.ObjectId }))   // caregiver -> linked device
export const Device = m('Device', new Schema({ owner: Schema.Types.ObjectId, keyHash: String,
  inviteCode: { type: String, unique: true }, version: { type: Number, default: 1 }, lastSeen: Date }))
export const Dose = m('Dose', new Schema({ device: Schema.Types.ObjectId, name: String, slot: Number, time: String,
  days: { type: [Number], default: [0, 1, 2, 3, 4, 5, 6] }, active: { type: Boolean, default: true } }))
export const STATUSES = ['dispensed', 'taken', 'missed']
export const Event = m('Event', new Schema({ device: Schema.Types.ObjectId, dose: Schema.Types.ObjectId, name: String,
  status: { type: String, enum: STATUSES }, at: Date }))

// ---- helpers ----
export const sha = s => crypto.createHash('sha256').update(s).digest('hex')
export const newKey = () => crypto.randomBytes(16).toString('hex')
export const json = (d, status = 200) => NextResponse.json(d, { status })
export const err = (msg, status = 400) => json({ error: msg }, status)
export const canEdit = u => u.role === 'caregiver' || process.env.PATIENT_CAN_EDIT !== 'false'
export const h = fn => async (req, ctx) => {
  try { await db(); return await fn(req, ctx) } catch (e) { console.error(e); return err('Server error', 500) }
}

// ---- login session (httpOnly cookie) ----
export const signIn = (res, user) => {
  const token = jwt.sign({ id: user._id }, process.env.JWT_SECRET, { expiresIn: '7d' })
  res.cookies.set('token', token, { httpOnly: true, sameSite: 'lax', path: '/', maxAge: 604800, secure: process.env.COOKIE_SECURE === 'true' })
  return res
}
export async function session() {
  const t = cookies().get('token')?.value
  if (!t) return null
  try {
    const { id } = jwt.verify(t, process.env.JWT_SECRET)
    const user = await User.findById(id); if (!user) return null
    const dev = user.role === 'patient' ? await Device.findOne({ owner: user._id }) : await Device.findById(user.device)
    return dev ? { user, dev } : null
  } catch { return null }
}
export const authed = fn => h(async (req, ctx) => {
  const s = await session(); if (!s) return err('Please sign in', 401)
  return fn(req, ctx, s)
})
export const deviceAuth = fn => h(async (req, ctx) => {
  const dev = await Device.findOne({ keyHash: sha(req.headers.get('x-api-key') || '') })
  if (!dev) return err('Bad API key', 401)
  dev.lastSeen = new Date(); await dev.save()
  return fn(req, ctx, dev)
})

// ---- live notifications (Server-Sent Events). Needs one long-running Node server. ----
export const hub = global._hub || (global._hub = new Map())
export function broadcast(devId, data) {
  const msg = new TextEncoder().encode(`data: ${JSON.stringify(data)}\n\n`)
  for (const c of hub.get(String(devId)) || []) { try { c.enqueue(msg) } catch {} }
}

// ---- dose input cleaning ----
export const clean = b => {
  const d = {}
  if (b.name !== undefined) d.name = String(b.name).trim().slice(0, 19)
  if (b.time !== undefined) d.time = b.time
  if (b.slot !== undefined) d.slot = parseInt(b.slot) || 0
  if (Array.isArray(b.days)) d.days = b.days.map(Number).filter(x => x >= 0 && x <= 6)
  if (b.active !== undefined) d.active = !!b.active
  return d
}
export const valid = d => (d.time === undefined || /^([01]\d|2[0-3]):[0-5]\d$/.test(d.time)) && (d.name === undefined || d.name)
