# 🐾 Desktop Pet Bot — Animated OLED Eyes

A tiny animated desk companion built with an **Arduino UNO**, a **0.96" OLED (SSD1306)**,
a **TTP223 touch sensor**, a **passive buzzer** and a **red LED**. Two big spring-physics
eyes blink, glance around, breathe and react to your touch — happy when you pet them,
angry when you overdo it, sad and sleepy when you ignore them. Hold the touch pad for a
fingerprint-style **mood scan** with lights and sound.

[![Build — close-up of the OLED eyes, touch sensor, buzzer and LED](images/build_closeup.jpg)](images/build_closeup.jpg)

* * *

## ✨ Features

- **Ultra-pro animated eyes** — spring-damped physics on eye position, size and pupils,
  with random saccades, natural blinking and a subtle breathing motion
- **8 moods** — NORMAL, HAPPY, SURPRISED, ANGRY, SAD, EXCITED, LOVE, SLEEPY — each with
  its own eye shape, eyelid style and on-screen icon (♥ / Zzz / anger marks)
- **Real petting** — short taps: 1–2 taps = happy, 3 taps = love, 4+ taps = angry (it gets
  annoyed!); a tap also wakes it up from sleep
- **Hold-to-scan mood scanner** — hold the touch pad ~0.45 s to run a fingerprint-style
  scan animation with a moving laser bar, rising pitch and LED pulse, ending in a random
  mood verdict (HAPPY / LOVELY / GENIUS / STRESSED / SLEEPY / SHOCKED); release early to
  cancel the scan
- **Sound effects** — boot jingle and a unique tone sequence per mood on the passive buzzer
- **LED mood feedback** — the red LED pulses (love), blinks fast (angry), glows (happy) or
  burns solid (excited/surprised)
- **Idle behaviour** — calms down after 10 s, gets sad after 20 s and falls asleep (Zzz)
  after 35 s of no touch
- **Boot animation** — circle reveal + "MaksDev Studio" splash screen with a jingle

* * *

## 🧰 Hardware

| Item | Qty |
| --- | --- |
| Arduino UNO | 1 |
| OLED 0.96" I2C (SSD1306) | 1 |
| Touch sensor (Red / TTP223) | 1 |
| Passive buzzer | 1 |
| Red LED | 1 |
| 220 Ω resistor | 1 |
| Breadboard + jumper wires | 1 set |

### Circuit Connections (Wiring)

| Component | Pin | Arduino UNO Pin | Note |
| --- | --- | --- | --- |
| **OLED 0.96" (I2C)** | VCC / GND | 5V / GND | — |
| | SDA / SCL | **A4** / **A5** | Uno's fixed I2C pins |
| **Touch Sensor (Red/TTP223)** | VCC / GND | 5V / GND | — |
| | I/O (SIG) | **D2** | — |
| **Passive Buzzer** | (+) / (−) | **D8** / GND | Sound & mood tones |
| **Red LED** | (+) Anode | **D6** | Connect a **220 Ω resistor** in series |
| | (−) Cathode | GND | — |

### Build photos

|  |  |
| :-: | :-: |
| [![Build — close-up of the eyes](images/build_closeup.jpg)](images/build_closeup.jpg) | [![Build — red LED mood glow](images/build_led_glow.jpg)](images/build_led_glow.jpg) |
| [![Build — full setup with Arduino UNO](images/build_overview.jpg)](images/build_overview.jpg) | [![Build — powered over USB, happy eyes](images/build_usb_happy.jpg)](images/build_usb_happy.jpg) |
| _Close-up — OLED eyes, touch sensor, buzzer & LED_ | _Red LED mood glow lighting the board_ |
| _Full breadboard setup with Arduino UNO_ | _Powered over USB — happy eyes after petting_ |

* * *

## 💻 Software Setup

### 1. Install the libraries

In the Arduino IDE (**Sketch → Include Library → Manage Libraries**), install:

- **Adafruit GFX Library**
- **Adafruit SSD1306**

### 2. Flash the Arduino

1. Open [`mini-eye-touch.ino`](mini-eye-touch.ino) in the Arduino IDE
   (if prompted, let the IDE move it into a `mini-eye-touch` sketch folder).
2. Select your board (Arduino UNO) and port, then upload.
3. The boot animation plays with a jingle, then the eyes appear and start watching.

* * *

## 🎮 How to Play

| Action | Result |
| --- | --- |
| Short tap (1–2×) | Pet it — **happy** |
| Short tap (3×) | **Love** — pulsing LED + heart icon |
| Short tap (4×+) | **Angry** — it gets annoyed (don't overdo it!) |
| Hold ~0.45 s | **Mood scan** — release early to cancel |
| Leave it alone 10 s / 20 s / 35 s | Calms down / gets **sad** / falls **asleep** |
| Tap while asleep | Wakes up **surprised** |

* * *

## 🧠 How the Eye Animation Works

1. **Spring physics** — each eye (and its pupil) eases toward a target position and size
   with velocity and damping, so every movement is smooth and organic.
2. **Saccades** — every 0.5–2.6 s the pupils jump to a new random gaze direction
   (slower when sleepy); the eye boxes drift slightly with the gaze.
3. **Blinking** — both eyes snap shut for 120 ms at random 2–6 s intervals.
4. **Mood shaping** — each mood sets its own target eye width/height and an eyelid mask
   (angry/sad slanted lids, happy curved lids, sleepy half-closed lids).
5. **State machine** — moods are driven by touch counting (with a 4.5 s petting reset) and
   the idle timers; every mood change plays its own buzzer tone and LED pattern.

* * *

## 🗂 Project Structure

```
Desktop Pet Bot/
├── images/              # Build photos
├── mini-eye-touch.ino   # Firmware: eye physics, moods, touch, buzzer, LED
└── README.md
```

* * *

## 🛠 Troubleshooting

| Symptom | Fix |
| --- | --- |
| OLED blank, LED blinks fast forever | Display init failed — check SDA→**A4**, SCL→**A5**, VCC→5V; the sketch expects I2C address `0x3C` |
| Touch not detected | Check the TTP223 **SIG → D2** and VCC → 5V; some boards ship in toggle mode — set the jumper to momentary |
| No sound | Use a **passive** buzzer on **D8** (an active buzzer only clicks with `tone()`); check the (−) leg to GND |
| LED never lights | Anode (long leg) → **D6** through a **220 Ω** resistor, cathode (short leg) → GND |
| Scan keeps cancelling | Keep your finger on the pad for the full scan — lifting early cancels it |
| Eyes look jittery | Normal spring motion; if it shakes non-stop, power the OLED from a stable 5V supply |

* * *

## 📄 License

MIT — see [LICENSE](../LICENSE).
