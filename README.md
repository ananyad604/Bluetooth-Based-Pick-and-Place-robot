# ESP32 Robot Controller — Web App

A **simple, beginner-friendly web app** to control your ESP32 robot arm + wheels from your phone. No APK installation needed — works directly in Chrome on Android.

---

## 📁 Files in This Project

| File | What it does |
|---|---|
| `index.html` | The main web page (UI layout) |
| `style.css` | All the styling (colors, layout, buttons) |
| `app.js` | Bluetooth connection + sending commands |
| `esp32_ble_robot.ino` | **New ESP32 code** — upload this to your ESP32 |

---

## 🔧 Step 1: Flash the New ESP32 Code

Your original code uses Classic Bluetooth, but phones' web browsers only support **BLE (Bluetooth Low Energy)**. The new code does the exact same thing — just over BLE.

1. Open **Arduino IDE**
2. Open `esp32_ble_robot.ino`
3. Make sure you have the **ESP32Servo** library installed (you already do)
4. Select your ESP32 board and COM port
5. Click **Upload** ⬆️

> **Your wiring stays exactly the same.** No hardware changes needed.

---

## 🌐 Step 2: Host the Web App

The web app needs to be served over **HTTPS** for Bluetooth to work. Easiest free option:

### Option A: GitHub Pages (Recommended)

1. Create a new GitHub repository
2. Upload all 3 web files (`index.html`, `style.css`, `app.js`)
3. Go to **Settings → Pages → Source: main branch**
4. Your app will be live at `https://YOUR-USERNAME.github.io/YOUR-REPO/`

### Option B: Local Testing (for development)

```bash
cd esp32-robot-controller
python3 -m http.server 8080
```
Then open `http://localhost:8080` in Chrome. (BLE won't work on localhost in some browsers, but the UI will load.)

---

## 📱 Step 3: Open on Your Android Phone

1. Open **Google Chrome** on your Android phone
2. Go to your GitHub Pages URL
3. Tap the **⋮ menu → "Add to Home Screen"**
4. Now it appears as an app icon on your home screen!

---

## 🎮 Step 4: Control Your Robot!

1. Tap **🔗 Connect** → select "ESP32_ROBOT" from the list
2. **Sliders** (left side) → control the arm joints
3. **D-pad buttons** (right side) → hold to move, release to stop
4. **🏠 Home Position** → resets all servos to starting angle

---

## 📋 Command Reference

| Control | Command Sent | What Happens |
|---|---|---|
| Forward button | `F` | Both wheels forward |
| Backward button | `B` | Both wheels backward |
| Left button | `L` | Turn left |
| Right button | `R` | Turn right |
| Stop button | `S` | All wheels stop |
| Base slider | `1 90` | Moves base servo to 90° |
| Shoulder slider | `2 25` | Moves shoulder to 25° |
| Elbow slider | `3 30` | Moves elbow to 30° |
| Gripper slider | `4 60` | Moves gripper to 60° |
| Home button | `H` | All servos to home position |

---

## ❓ Troubleshooting

| Problem | Solution |
|---|---|
| "Bluetooth not supported" | Use **Google Chrome** on **Android**. Not Firefox/Safari. |
| Can't find ESP32_ROBOT | Make sure ESP32 is powered on. Check Serial Monitor for "Waiting for connection…" |
| Sliders don't do anything | Tap **Connect** first. Check the status dot is green. |
| Robot doesn't move | Check wiring. Check motor driver power supply. |
