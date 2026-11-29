# 500 IoT Projects, Day by Day

Source code for the ESP32 series on **The 60 Second Engineer**: one small IoT project a day, each with a short video.

- Channel: https://www.youtube.com/@60secondengineer
- Playlist (all days in order): https://www.youtube.com/playlist?list=PLLe3QC_SKahA

| Day | Project | Code |
|---|---|---|
| 1 | Control a light from your phone | [day-001/phone-light](day-001/phone-light) |
| 2 | Read room temperature on your phone | [day-002/room-temp](day-002/room-temp) |
| 3 | A heat alarm that decides itself | [day-003/heat-alert](day-003/heat-alert) |
| 4 | Wi-Fi doorbell with debounce | [day-004/wifi-doorbell](day-004/wifi-doorbell) |
| 5 | One button, two jobs (tap or hold) | [day-005/tap-or-hold](day-005/tap-or-hold) |

## How to use

1. Install the Arduino IDE and **esp32 by Espressif Systems** in Boards Manager.
2. Download this repo (Code → Download ZIP) and open the `.ino` of the day you want. Keep `secrets.h` in the same folder.
3. In `secrets.h`, replace `YOUR_WIFI_NAME` and `YOUR_WIFI_PASSWORD` with your 2.4 GHz Wi-Fi details.
4. Board: **ESP32 Dev Module**. Upload, then open the Serial Monitor at 115200 baud.

**Never commit or share your filled-in `secrets.h`.** The copies here only hold placeholders.

The wiring, parts and the idea behind each project are in its video.
# 500IOTProject

- [Day 47 — Why did it reset?](day-047/why-reset) — reset reason + uptime black box
