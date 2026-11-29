import { authed, json, Event } from '@/lib/server'
export const dynamic = 'force-dynamic'
export const GET = authed(async (req, ctx, { dev }) => json(await Event.find({ device: dev._id }).sort('-at').limit(200)))
