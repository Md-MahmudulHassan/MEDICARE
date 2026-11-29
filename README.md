# PillCare: Smart Pill Dispenser (Next.js + MongoDB + ESP32)

One Next.js project holds the website, the API and the live alerts. Two roles:
**Patient** (gets the "time to take medicine" alert, schedule and history) and
**Caregiver** (sees the timetable and gets a live alert when the patient presses the pill box button, or misses a dose).

Pages: Login/Register, Dashboard (stats, today, 7-day chart, activity), Schedule (weekly timetable + edit), History (filters), Settings (profile, notifications, invite code, device key). A navbar with a notification bell is on every page.

## Setup
```
npm install
cp .env.example .env         # set MONGODB_URI and JWT_SECRET
npm run build && npm start   # open http://localhost:3000
```
For development with hot reload use `npm run dev`.

- **JWT_SECRET:** any long random string, kept only in this server's `.env`. Make one with
  `node -e "console.log(require('crypto').randomBytes(32).toString('hex'))"`
- **MONGODB_URI:** local `mongodb://127.0.0.1:27017/pilldispenser`, or your MongoDB Atlas connection string. Collections are created automatically.
- **COOKIE_SECURE:** leave `false` for local HTTP; set `true` once the site is served over HTTPS.
- **PATIENT_CAN_EDIT:** set `false` so only caregivers can change the schedule.

## How it works
1. The patient registers. Settings shows a **device key** (for the ESP32) and a **caregiver invite code**.
2. The caregiver registers as Caregiver and enters the invite code.
3. Doses are added on the Schedule page. The ESP32 downloads them every 30 s, dispenses at the set time, blinks the LED and beeps the buzzer.
4. When the patient presses the button, the ESP32 posts "taken". The server pushes it live (Server-Sent Events) to the caregiver's bell and a toast, plus a browser notification if allowed. "Missed" (30 min without a press) alerts both.

## ESP32
Open `firmware/pill_dispenser/pill_dispenser.ino`, set WIFI_SSID, WIFI_PASS, SERVER (e.g. `http://192.168.0.10:3000`, or your cloud URL) and API_KEY, install AccelStepper, LiquidCrystal_I2C and ArduinoJson v7, then upload. Calibrate `STEPS_PER_DOSE` to the Instructables mechanism.

| Part | ESP32 pin |
|---|---|
| LCD I2C SDA / SCL | GPIO 21 / 22 |
| ULN2003 IN1..IN4 | GPIO 26 / 25 / 33 / 32 (motor on external 5V, common GND) |
| Button | GPIO 14 to GND |
| Alert LED | GPIO 27 (+220 ohm) |
| Status LED | GPIO 4 (+220 ohm) |
| Buzzer | GPIO 13 (transistor if it draws over 20 mA) |

## Deployment notes
- Live alerts use an in-memory connection list, so run it on a host that keeps one Node server running (`npm start` on Render, Railway, a VPS, a Raspberry Pi or your laptop). It will not push live on serverless hosts such as Vercel; there the pages still refresh every 15 s.
- Alerts only reach people who have the site open in a browser. Phone push, SMS or email would need an extra service.
- The firmware uses `setInsecure()` for HTTPS during testing. Add the server's root certificate before real use.
- Prototype for learning, not a certified medical device. Keep a backup reminder.
