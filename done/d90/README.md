![Обложка стрима](./cover.png)

Youtube-запись от `2026-12-11`: https://youtu.be/8D3M6dVKJH0

# Управляем фотоаппаратом из терминала, Linux и кода на C

![Фотоаппарат](./IMG_4583.jpeg)
## Ну здравствуй, [фотик из 2008](https://ru.wikipedia.org/wiki/Nikon_D60)

### Первое привет-привет

> Нам очень пригодится утилита [gphoto2](http://gphoto.org) над библиотекой [libgphoto2](http://gphoto.org/proj/libgphoto2/)

Найдём фотоаппарат:
```bash
gphoto2 --auto-detect
```

Узнаем, какие у него есть настройки:
```bash
sudo gphoto2 --list-config | grep -v "main/other"
```

> [!WARNING]
> **Почему `sudo`?**  
> Конфликт с глубоко зашитой в macOS системой.  
> Можно биться.  
> Можно перейти на Linux.  
> Можно жить с `sudo` и дальше.  
> Можно написать bash-функцию.

Что-то многовато. Посмотрим на парочку.

Зона автофокуса:
```bash
sudo gphoto2 --get-config autofocusarea
```
В принципе читаемо-ожидаемо.

Заряд батареи:
```bash
sudo gphoto2 --get-config batterylevel
```

> [!CAUTION]
> **Ой, русский язык**  
> Ответы читаемые, но какие-то странненькие.

А в более читаемом виде?
```bash
sudo gphoto2 --summary
```

> **Как связан «более читаемый вид» и реальные настройки?**  
> Задачка. Решать не будем.

И да, можно устанавливать значения:
```bash
sudo gphoto2 --get-config capturemode
sudo gphoto2 --set-config capturemode="Quick Response Remote"
sudo gphoto2 --get-config capturemode
```
Ура, можем снимать с инфракрасного пульта.

### Добираемся до фотографий

Посмотреть, сколько файлов со снимками на карточке:
```bash
sudo gphoto2 --folder /store_00010001/DCIM/100NCD90 --num-files
```

Скачать все файлы с карточки:
```bash
sudo gphoto2 --folder /store_00010001/DCIM/100NCD90 --get-all-files --skip-existing
```

Удалить все файлы с карточки:
```bash
sudo gphoto2 --folder /store_00010001/DCIM/100NCD90 --delete-all-files
```

### Shell-оболочка фотоаппарата
Надо же нам куда-то отправлять команды `cd` и `ls`.

```bash
sudo gphoto2 --shell
```

И всё, ходим как у себя дома.

`help` — все команды. И даже на русском, вот чудеса.

Только `TAB` работает странно, надо удалять лишние символы. **Первый звоночек.**

## Давайте поснимаем

### Один снимок из командной строки прямо сейчас

Сделать снимок и узнать, где он лежит:
```bash
sudo gphoto2 --capture-image
```

Сделать снимок и забрать его:
```bash
sudo gphoto2 --capture-image-and-download --keep
```

Молча сделать снимок:
```bash
sudo gphoto2 --trigger-capture
```

### Ждать и скачивать, пока не надоест
```
sudo gphoto2 --wait-event-and-download --keep
```

### Сообщать о снимках, но не скачивать
```
sudo gphoto2 --wait-event
```

Не срабатывает пульт? Перезагрузимся:
```
sudo gphoto2 --reset
```

### А теперь сигналы!
Мы можем отправить сигнал процессу `gphoto2`. И он воспримет этот сигнал как команду. Для этого USR1 и USR2 обычно и используются.

> [!TIP]
> **Вы не знаете, что такое сигнал?**  
> Не страшно. Отправить-то всё равно сможете.

Сначала узнаем номер процесса:
```bash
pgrep -x gphoto2
```

Ну а теперь просим снимать:
```bash
sudo kill -USR1 [номер процесса]
```

> [!WARNING]
> **Да-да, `kill` отправляет сигналы**  
> Поудивляемся, но уж так уж устроено. И давно.

И остановим, когда нам надоест:

```bash
sudo kill -USR2 [номер процесса]
```

> [!CAUTION]
> **Кажется, мы морально готовы к программированию**


## Чем тут кодят?
### Bash-скрипты при каждом удобном случае

Давайте посмотрим на события и аргументы:
```bash
#!/bin/sh

echo "\033[33mACTION:" $ACTION "\tARGUMENT:" $ARGUMENT "\033[0m"
```

> [!WARNING]
> **Переменная `ARGUMENT` что-то содержит только при событии `download`**

На обработку событий — вообще всех событий, не избранных — можно повесить bash-скрипт:
```bash
sudo gphoto2 --capture-image-and-download --hook-script="/Users/op/dev/olgapavlova/stream/done/d90/init.sh"
```

И даже прибить его гвоздями в конфигах:
```txt
gphoto2=model=Nikon DSC D90 (PTP mode)
gphoto2=port=usb:000,004
ptp2=capturetarget=card
ptp2=autofocus=on
```

Адрес для Mac: `$HOME/Library/Application Support/gphoto/settings`

Тут видно, что настройки программы — это не то же самое, что настройки фотокамеры по протоколу [PTP](https://en.wikipedia.org/wiki/Picture_Transfer_Protocol).

### Прямо вот C-код, да? Ну можно

- Библиотека [libgphoto2](https://github.com/gphoto/libgphoto2) — обычная библиотека, можно подключать и работать:
  ```c
  #include <gphoto2/gphoto2.h>
  ```
  Флаги компиляции:
  ```bash
  pkg-config --cflags --libs libgphoto2
  ```
- Есть и для других языков, если вам C не мил.
- Баги **есть**. Но их придётся поискать.




## Извлекаем пользу

### Загружаем готовый набор настроек

Таблица самых полезных настроек:

|Параметр|Имя в gphoto2|
|---|---|
|ISO|`iso`|
|Выдержка|`shutterspeed`|
|Диафрагма|`f-number`|
|Режим экспозиции — P, S, A, M, Auto|`expprogram`|
|Экспокоррекция|`exposurecompensation`|
|Режим экспозамера — матричный, центрально-взвешенный, точечный|`exposuremetermode`|
|Баланс белого|`whitebalance`|
|Режим фокусировки|`focusmode`, `focusmode2`|
|Режим спуска — одиночный, серия, таймер, ИК-пульт|`capturemode`|
|Формат и качество — JPEG, NEF, NEF+JPEG|`imagequality`|
|Размер изображения|`imagesize`|
|Режим вспышки|`flashmode`|
|Брекетинг|`bracketing`|

### Пробегаем по диапазону параметров

Например, по выдержке (код готов и лежит в папочке).  
Компилируем:
```bash
gcc d90-shutter-series.c -o d90-shutter-series $(pkg-config --cflags --libs libgphoto2)
sudo ./d90-shutter-series
```

Или по диафрагме (код тоже готов).  
Компилируем:
```bash
gcc d90-aperture-series.c -o d90-aperture-series $(pkg-config --cflags --libs libgphoto2)
sudo ./d90-aperture-series
```
