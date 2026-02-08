import cv2
import serial
import time
import google.generativeai as genai
from PIL import Image

# ==========================================
# AYARLAR (Buraları doldur)
# ==========================================
API_KEY = "YOUR_API_KEY_HERE"         # <-- PASTE YOUR API KEY HERE
ARDUINO_PORT = "COM5"                  # <--ENTER YOUR ARDUINO PORT
ARANAN_NESNE = "kutu,oyuncak,meyve"                  # <--TARGET OBJECT (What to find?)
# ==========================================

genai.configure(api_key=API_KEY)

# Senin listende çıkan İSMİN AYNISINI kullanıyoruz.
# Başındaki 'models/' kısmı önemli olabilir.
model = genai.GenerativeModel('models/gemini-2.5-flash-lite')

# Arduino Bağlantısı
try:
    arduino = serial.Serial(ARDUINO_PORT, 9600, timeout=1)
    time.sleep(2) 
    arduino.reset_input_buffer()
    print("✅ Arduino Bağlandı!")
except:
    print("❌ HATA: Arduino bulunamadı! Portu kontrol et.")
    # Program hemen kapanmasın diye bekleme ekledik:
    time.sleep(10)
    exit()

cap = cv2.VideoCapture(0)
time.sleep(2)

print(f"🤖 SİSTEM HAZIR! Model: Gemini 2.5 Flash Lite")
print(f"Hedef: {ARANAN_NESNE}")

while True:
    ret, frame = cap.read()
    if not ret: break
    
    cv2.putText(frame, "GUVENLIK MODU AKTIF", (10, 30), cv2.FONT_HERSHEY_SIMPLEX, 0.7, (0, 0, 255), 2)
    cv2.imshow("Robot Gozu", frame)

    if arduino.in_waiting > 0:
        try:
            gelen = arduino.readline().decode('utf-8', errors='ignore').strip()
            
            if gelen == "GORDU":
                print("\n📡 SENSÖR GÖRDÜ! Analiz ediliyor...")
                
                img_rgb = cv2.cvtColor(frame, cv2.COLOR_BGR2RGB)
                pil_image = Image.fromarray(img_rgb)
                
                try:
                    soru = (
                        f"Bu resme bak. İki kural var:\n"
                        f"1. Resimde insan eli, yüzü veya parmağı varsa SAKIN çalışma.\n"
                        f"2. Resimde sadece {ARANAN_NESNE} varsa çalış.\n"
                        f"Cevap olarak:\n"
                        f"- İnsan varsa 'DUR' yaz.\n"
                        f"- İnsan yoksa ve {ARANAN_NESNE} varsa 'CALIS' yaz.\n"
                        f"- Hiçbiri yoksa 'HAYIR' yaz."
                    )
                    
                    response = model.generate_content([soru, pil_image])
                    
                    if response.text:
                        cevap = response.text.strip().upper()
                        print(f"🤖 YZ Kararı: {cevap}")

                        if "DUR" in cevap:
                            print("⚠️ TEHLİKE: İnsan algılandı! Robot kilitlendi.")
                        elif "CALIS" in cevap:
                            print("✅ GÜVENLİ: İnsan yok, nesne bulundu. Çalışıyor...")
                            arduino.write(b'1')
                        else:
                            print("❌ Nesne bulunamadı.")

                    print("🧹 Temizleniyor...")
                    time.sleep(5) 
                    arduino.reset_input_buffer() 
                    print("✅ Hazır.")

                except Exception as e:
                    print(f"⚠️ HATA: {e}")
                    time.sleep(5)
                    arduino.reset_input_buffer()

        except:
            pass

    if cv2.waitKey(1) & 0xFF == ord('q'):
        break

cap.release()
cv2.destroyAllWindows()
arduino.close()