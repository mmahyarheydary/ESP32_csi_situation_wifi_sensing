import serial
import time
import pandas as pd

# تنظیمات اختصاصی پورت و سرعت
SERIAL_PORT = 'COM9'
BAUD_RATE = 921600

try:
    ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=1)
    print("✅ اتصال به ESP32 روی COM4 با موفقیت برقرار شد!")
except Exception as e:
    print(f"❌ خطا در اتصال به COM4: {e}")
    print("لطفاً مطمئن شوید Serial Monitor در Arduino IDE بسته است.")
    exit()

# گرفتن نام حالت از شما
label = input("\nنام حالت را وارد کنید (مثلاً normal یا hand_up): ").strip()
data_list = []

print(f"\n⏱️ شروع ضبط داده برای حالت '{label}' به مدت 5 ثانیه...")
print("حرکت مورد نظر را جلوی برد اجرا کنید...\n")

start_time = time.time()

try:
    while time.time() - start_time < 5:
        line = ser.readline().decode('utf-8', errors='ignore').strip()
        if line.startswith("CSI_DATA"):
            parts = line.split(',')
            if len(parts) > 3:
                raw_values = [int(x) for x in parts[1:]]
                data_list.append([label] + raw_values)
                print(f"در حال دریافت فریم: {len(data_list)}", end='\r')

except KeyboardInterrupt:
    print("\n⚠️ ضبط توسط کاربر متوقف شد.")

ser.close()

if data_list:
    df = pd.DataFrame(data_list)
    filename = f"csi_{label}.csv"
    df.to_csv(filename, index=False)
    print(f"\n\n🎉 با موفقیت {len(data_list)} فریم در فایل '{filename}' ذخیره شد!")
else:
    print("\n❌ هیچ دیتایی دریافت نشد! کد C++ روی برد را بررسی کنید.")
