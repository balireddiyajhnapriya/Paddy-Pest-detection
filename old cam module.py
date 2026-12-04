import cv2
import numpy as np
import urllib.request
import requests
import time
from ultralytics import YOLO

# -------------------- ESP32 CAMERA --------------------
ESP32_IP = "10.136.149.65"
STREAM_URL = f"http://{ESP32_IP}/"

print("Connecting to ESP32 MJPEG Stream...")
print("URL:", STREAM_URL)

stream = urllib.request.urlopen(STREAM_URL, timeout=10)
bytes_buffer = b''

print("Connected to ESP32 Stream Successfully")

# -------------------- YOLO MODEL --------------------
model = YOLO("best.pt")

# -------------------- TELEGRAM BOT --------------------
TELEGRAM_BOT_TOKEN = "[TELEGRAM_BOT_TOKEN]"
TELEGRAM_CHAT_ID = "******"

def send_telegram(message):
    try:
        url = f"https://api.telegram.org/bot{TELEGRAM_BOT_TOKEN}/sendMessage"
        data = {
            "chat_id": TELEGRAM_CHAT_ID,
            "text": message
        }
        requests.post(url, data=data, timeout=5)
    except:
        print("Telegram send failed")

# -------------------- THINGSPEAK --------------------
THINGSPEAK_API_KEY = "0AMO0RFXYP08KW1U"
THINGSPEAK_URL = "https://api.thingspeak.com/update"

def send_thingspeak(status):
    try:
        data = {
            "api_key": THINGSPEAK_API_KEY,
            "field1": status
        }
        requests.post(THINGSPEAK_URL, data=data, timeout=5)
    except:
        print("ThingSpeak update failed")

# -------------------- ALERT CONTROL --------------------
last_alert_time = 0
ALERT_INTERVAL = 15

# -------------------- MAIN LOOP --------------------
while True:
    try:
        bytes_buffer += stream.read(2048)

        start = bytes_buffer.find(b'\xff\xd8')
        end = bytes_buffer.find(b'\xff\xd9')

        if start != -1 and end != -1 and end > start:

            jpg = bytes_buffer[start:end+2]
            bytes_buffer = bytes_buffer[end+2:]

            frame = cv2.imdecode(np.frombuffer(jpg, dtype=np.uint8), cv2.IMREAD_COLOR)

            if frame is None:
                continue

            # YOLO Detection
            frame = cv2.resize(frame, (416, 416))
            results = model(frame)

            pest_detected = False
            pest_name = ""

            for r in results:
                frame = r.plot()

                for box in r.boxes:
                    cls = int(box.cls[0])
                    label = model.names[cls]

                    if label.lower() != "healthy":
                        pest_detected = True
                        pest_name = label

            # Alert Logic
            current_time = time.time()

            if pest_detected and (current_time - last_alert_time > ALERT_INTERVAL):

                alert_msg = f"⚠️ Pest Detected!\nClass: {pest_name}\nTime: {time.ctime()}"
                print(alert_msg)

                send_telegram(alert_msg)
                send_thingspeak(1)

                last_alert_time = current_time

            if not pest_detected and (current_time - last_alert_time > ALERT_INTERVAL):
                send_thingspeak(0)

            # Display
            cv2.imshow("ESP32 Pest Detection", frame)

            if cv2.waitKey(1) & 0xFF == ord('q'):
                print("Closing stream")
                break

    except Exception as e:
        print("Stream error:", e)
        break

cv2.destroyAllWindows()
