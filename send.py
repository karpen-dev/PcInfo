import requests
import serial
import psutil
import wmi
import time

# Настройки
ARDUINO_PORT = 'COM8'  # Замените на ваш порт
WEATHER_API = "https://karpen.dev/api/weather?city=Novator"
UPDATE_INTERVAL = 10  # Обновление погоды каждые 10 сек

w = wmi.WMI(namespace="root\\wmi")
ser = serial.Serial(ARDUINO_PORT, 9600)

def get_cpu_temp():
    try:
        return (w.MSAcpi_ThermalZoneTemperature()[0].CurrentTemperature / 10) - 273.15
    except:
        return 0.0

def get_weather():
    try:
        response = requests.get(WEATHER_API)
        data = response.json()
        description = data["weather"][0]["description"].title()  # <- Вот это изменение!
        return {
            "temp": data["main"]["temp"],
            "humidity": data["main"]["humidity"],
            "description": description,  # Теперь с заглавной буквы
            "wind_speed": data["wind"]["speed"]
        }
    except:
        return {"temp": 0, "humidity": 0, "description": "N/A", "wind_speed": 0}
    
last_weather_update = 0
weather_data = {"temp": 0, "description": "N/A"}

while True:
    # Получаем данные CPU
    cpu_temp = get_cpu_temp()
    cpu_load = psutil.cpu_percent(interval=1)

    # Обновляем погоду раз в UPDATE_INTERVAL секунд
    if time.time() - last_weather_update > UPDATE_INTERVAL:
        weather_data = get_weather()
        last_weather_update = time.time()

    # Формируем строку для Arduino: "режим;данные"
    # Режимы: 0 = CPU, 1 = Погода (температура), 2 = Облачность/Ветер
    mode = int((time.time() % 9) / 3)  # Чередуем режимы каждые 3 сек
    if mode == 0:
        data_str = f"0;{cpu_temp:.1f};{cpu_load:.1f}\n"
    elif mode == 1:
        data_str = f"1;{weather_data['temp']:.1f};{weather_data['humidity']:.1f}\n"
    else:
        data_str = f"2;{weather_data['description']};{weather_data['wind_speed']:.1f}\n"

    ser.write(data_str.encode('utf-8'))
    time.sleep(1)