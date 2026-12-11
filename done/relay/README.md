<img width="3840" height="2160" alt="2026-12-04" src="https://github.com/user-attachments/assets/2f2aea60-533d-4804-bd87-b1928f9e2a9b" />

Youtube-запись от `2026-12-04`: https://youtu.be/CTVaq-rcJ-s
# Через UART и HTTP заходим в кишочки Интернета вещей

<img width="4032" height="3024" alt="IMG_4566" src="https://github.com/user-attachments/assets/55eecdd7-d292-4b9a-accc-bd9c96365f55" />


## Зайдём через служебный вход
###### Обнаружим сам переходник USB-UART

Список интересующих нас устройств:
```bash
ls /dev/cu.*
```
Сначала до, а потом после.

- [ ] Скрипт, сообщающий, какое устройство появилось

###### Проверим, что переходник работает

Подключаем `RX` и `TX` друг к другу. После этого входим в терминал и набираем что угодно:
```bash
screen /dev/cu.usbserial-A50285BI 115200
```
Символы должны появляться. Не появляются — что-то не так.

> [!tip]
> Любимое упражнение — выход из утилиты. \
> `Ctrl + A` → `K` → `y`


###### Увидим, как устройство стартует

Подключим реле физически.
1. Перемычка на переходнике — на 3,3 Вольта. **Проверить трижды!**
2. В разрыв питания — физический переключатель (ой, пригодится).
3. Контакты соединяем по правилу **r**eceiver ← → **t**ransmitter: `RX`—`TX` & `TX`—`RX`

Выключим подачу питания к реле. Войдём терминалом. Включим. И посмотрим, что происходит.
```bash
minicom -D /dev/cu.usbserial-A50285BI -b 115200
```

**Ой.** Но что-то определённо происходит. Хорошо.

> [!tip]
> И снова надо бы выйти. \
> `Esc + Z` → `Q`

###### Очевидно, нужна другая скорость

`screen` и `minicom` тут не молодцы. А вот Python справится.

Ставим `pyserial`:
```bash
python3 -m venv ~/.venvs/serial
source ~/.venvs/serial/bin/activate
pip install pyserial
```

> [!caution]
> Дальше живём в виртуальном окружении `serial`. \

И запускаем:
```bash
python -m serial.tools.miniterm /dev/cu.usbserial-A50285BI 74880
```

> [!tip]
> А тут уже по-другому выходим. \
> `Ctrl + ]`

Кажется, прошивка переключила UART на другую скорость. Ну что ж.

###### Узнаем что-нибудь про микроконтроллер

Переходим в режим программирования.
1. Выкл.
2. Зажали кнопку.
3. Вкл.
4. Отжали кнопку.
5. Отправили команду.

```bash
esptool --port /dev/cu.usbserial-A50285BI chip-id
```

Буквы уже относительно знакомые:
```txt
esptool v5.7.0
Connected to ESP8266 on /dev/cu.usbserial-A50285BI:
Chip type:          ESP8285N08
Features:           Wi-Fi, 160MHz, Embedded Flash
Crystal frequency:  26MHz
MAC:                4c:eb:d6:b9:4d:2e

Stub flasher running.

Chip ID: 0x00b94d2e

Hard resetting via RTS pin...
```

###### Заберём прошивку, нам нужнее

Снова переходим в режим программирования.

После этого:
```bash
esptool --port /dev/cu.usbserial-A50285BI \
  --before no-reset \
  --after no-reset \
  read-flash 0x0 0x100000 sonoff-original.bin
```

Какое-то время уйдёт.

Проверим, сколько получили:
```bash
wc -c sonoff-original.bin
```
Должен получиться мегабайт. То есть 1024 x 1024 = 1048576 байта. Потому что Flash-память у нас на мегабайт.

###### Что там в бинарнике интересного?

Раз команда:
```bash
hexdump -C sonoff-original.bin | less
```
Покажет адреса и то, что в них.

Два команда:
```bash
strings -n 6 sonoff-original.bin | less
```
Покажет строки. Можно по ним что-нибудь попредполагать.

Например, AT-команды — это всегда интересно:
```bash
strings -n 6 sonoff-original.bin | grep AT+
```
Появляются признаки чего-то осмысленного.

- [ ] Войти в режим, в котором можно пользоваться AT-командами

Три команда:
```bash
binwalk sonoff-original.bin
```
Покажет «известные штуки» (популярные структуры и их признаки) — он про них знает, а мы нет.
Сегодня показал только следы криптографии. Готовимся.

Четыре команда:
```bash
esptool --chip esp8266 image-info sonoff-original.bin
```
Покажет, что там вообще есть в этом образе, какие куски.

###### Разберём основную программу

Сначала вытащим, начиная с адреса 0x1000:
```bash
dd if=sonoff-original.bin of=user1.bin bs=4096 skip=1 count=127
```

Потом посмотрим уже на неё пристально:
```bash
esptool --chip esp8266 image-info user1.bin
```

Ну это так, подготовка к [Ghidra](https://github.com/nationalsecurityagency/ghidra). Но мы туда не пойдём сегодня.

## А если хочется пойти?

<img width="511" height="720" alt="Pasted image 20261204191057" src="https://github.com/user-attachments/assets/101ea574-b225-442b-86ab-5aaff83cad73" />

### «[Реверс-инжиниринг встраиваемых систем](https://olgpv.me/to/reversen)», Алексей Усанов, 2023 год
- Ещё пойди купи, всё время исчезает из продажи
- «Недорогое устройство» — это примерно 500$ :-)
- Очень крутая кривая нарастания сложности
- Скорее для перечитывания, чем одноразка
  
> [!tip]
> В общем, мне нравится — там, где понятно. \
> А понятно сильно не везде. \
> https://olgpv.me/to/reversen


## Давайте ближе к программированию

###### Поищем то, что должно быть в Интернете вещей:
```bash
strings sonoff-original.bin | grep -iE 'http|mqtt|wifi|relay|gpio'
```

Есть смысл копнуть. Копнём же.


###### Подключим к WiFi

Сначала подключимся к точке доступа устройства и узнаем, что оно имеет нам сказать:
```bash
curl -i http://10.10.7.1/device
```

Запишем, пригодится:
```txt
HTTP/1.1 200 OK
Content-Type: application/json
Connection: keep-alive
Content-Length: 109

{"deviceid":"10016612e0","apikey":"42d62f4d-cd8e-4684-90a5-e3c13e927513","accept":"post","chipid":"00B94D2E"}%
```

Теперь подключаемся к основному WiFi:
```bash
curl -i http://10.10.7.1/ap \
  -H 'Content-Type: application/json' \
  -d '{
    "version": 4,
    "ssid": "ИМЯ_СЕТИ",
    "password": "ПАРОЛЬ",
    "serverName": "eu-disp.coolkit.cc",
    "port": 8080
  }'
```

Показывать не буду, уже сделано, уже сработало. И хорошо.

Ответ, кстати, стильный:
```json
{"error":0}
```

###### Найдём устройство в сети

Протокол mDNS — наш новый знакомый:
```bash
dns-sd -B _ewelink._tcp local.
```

Добыли:
```txt
19:26:36.670  Add        2  11 local.               _ewelink._tcp.       eWeLink_10016612e0
```

Узнаем, кстати, IP нашего реле — пригодится: 
```bash
timeout 5 dns-sd -G v4 eWeLink_10016612e0.local
```

Видим 192.168.1.233

Копаем дальше:
```bash
dns-sd -L eWeLink_10016612e0 _ewelink._tcp local.
```
Нажмём кнопку — увидим новый сигнал.
Что-то такое сообщает, но явно зашифрованное.





###### Немного магии авторства [AlexxIT](https://sprut.ai/blog/upravlenie-ustroystvami-sonoff-na-proshivke-ewelink-iz-home-assistant-sonofflan-2-0)


Вычисляем ключ шифрования:
```bash
KEY=$(printf '%s' '42d62f4d-cd8e-4684-90a5-e3c13e927513' | md5 -q)
```

Обзаводимся вектором инициализации:
```bash
IV=$(printf '%s' 'Mzg4Mjc1OTA5MjA2MzEyNQ==' \
  | base64 -D | xxd -p)
```

Расшифровываем что там у нас:
```bash
printf '%s' '87NOrInLAT0R+yNRr8t47OZj0kHZDWDMVJ0W2QKysb+s2c3pZKhmVt+CAMqTilDGDvDObKDOxYCbd6/m91B6klCR+cX3U8D4pjRBZyB9+U0HBDJYyNpY/7Eeqp45/qNv4xdxVQbi//FcpUAjCy0IK9G2Zet8yUSaOiC2QriwAEg=' \
  | base64 -D \
  | openssl enc -d -aes-128-cbc -K "$KEY" -iv "$IV"
```

Ну надо же! А теперь в обратную сторону.

Сначала пустой запрос:

```bash
IV=$(openssl rand -hex 16)

DATA=$(printf '%s' '{}' \
  | openssl enc -aes-128-cbc -K "$KEY" -iv "$IV" \
  | base64 | tr -d '\n')

IV64=$(printf '%s' "$IV" | xxd -r -p | base64)

curl -v --max-time 10 \
  http://192.168.1.233:8081/zeroconf/getState \
  -H 'Content-Type: application/json' \
  -H 'Connection: close' \
  -d "{\"sequence\":\"$(date +%s)000\",\"deviceid\":\"10016612e0\",\"selfApikey\":\"123\",\"data\":\"$DATA\",\"encrypt\":true,\"iv\":\"$IV64\"}"
```

Отвечает.

И последнее — пусть отвечает содержательно.

```bash
IV=$(openssl rand -hex 16)

DATA=$(printf '%s' '{"switch":"on"}' \
  | openssl enc -aes-128-cbc -K "$KEY" -iv "$IV" \
  | base64 | tr -d '\n')

IV64=$(printf '%s' "$IV" | xxd -r -p | base64)

curl -i --max-time 10 \
  http://192.168.1.233:8081/zeroconf/switch \
  -H 'Content-Type: application/json' \
  -H 'Connection: close' \
  -d "{\"sequence\":\"$(date +%s)000\",\"deviceid\":\"10016612e0\",\"selfApikey\":\"123\",\"data\":\"$DATA\",\"encrypt\":true,\"iv\":\"$IV64\"}"

```

Светодиод стал красным, а JSON — безошибочным.

Ура, мы умеем программировать эту штуку!

Уф.

P.S. Уходя, гасите свет:
```bash
IV=$(openssl rand -hex 16)

DATA=$(printf '%s' '{"switch":"off"}' \
  | openssl enc -aes-128-cbc -K "$KEY" -iv "$IV" \
  | base64 | tr -d '\n')

IV64=$(printf '%s' "$IV" | xxd -r -p | base64)

curl -i --max-time 10 \
  http://192.168.1.233:8081/zeroconf/switch \
  -H 'Content-Type: application/json' \
  -H 'Connection: close' \
  -d "{\"sequence\":\"$(date +%s)000\",\"deviceid\":\"10016612e0\",\"selfApikey\":\"123\",\"data\":\"$DATA\",\"encrypt\":true,\"iv\":\"$IV64\"}"

```
