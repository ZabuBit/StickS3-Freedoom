# StickS3 Freedoom · M5StickS3 / M5 Stick S3

[![Freedoom на M5Stack StickS3](demo.gif)](https://github.com/ZabuBit/StickS3-Freedoom/releases/download/v0.2.0/StickS3-Freedoom-demo.mp4)

[Полное видео с устройства · MP4 · 1:31](https://github.com/ZabuBit/StickS3-Freedoom/releases/download/v0.2.0/StickS3-Freedoom-demo.mp4)

[Скачать прошивку](https://github.com/ZabuBit/StickS3-Freedoom/releases/latest/download/StickS3-Freedoom.bin) · [Сборка](https://github.com/ZabuBit/StickS3-Freedoom/actions/workflows/build.yml) · [Карта E1M1](E1M1.png)

[Damir’s portfolio](https://github.com/ZabuBit) · [Watch the full demo](https://github.com/ZabuBit/StickS3-Freedoom/releases/download/v0.2.0/StickS3-Freedoom-demo.mp4)

## Quick start

1. Check your board. This build targets the M5Stack StickS3 K150 with 8 MB flash and 8 MB OPI PSRAM. It includes all nine Episode 1 maps from Freedoom: Phase 1. No microSD or extra WAD is needed.
2. Connect it with a USB data cable. Close any serial monitor. Install Python 3 and run `python -m pip install "esptool>=5,<6"`. Run `python -m serial.tools.list_ports -v` and identify the StickS3 port. Replace COM27 below with that port.
3. Download [StickS3-Freedoom.bin](https://github.com/ZabuBit/StickS3-Freedoom/releases/download/v0.2.0/StickS3-Freedoom.bin). Check it against [SHA256SUMS](https://github.com/ZabuBit/StickS3-Freedoom/releases/download/v0.2.0/SHA256SUMS). The full image replaces the existing application, partitions and flash data. Back up your board first. From the download directory run

    ```sh
    python -m esptool --chip esp32s3 --port COM27 --no-stub read-flash 0 0x800000 stick-backup.bin
    ```

4. Once the backup finishes, flash the full image at address 0. Leave USB connected until verification and reset finish.

    ```sh
    python -m esptool --chip esp32s3 --port COM27 --no-stub --after watchdog-reset write-flash -z 0x0 StickS3-Freedoom.bin
    ```

5. Hold the screen in landscape at a comfortable angle and tap A to start. Tilt to turn, hold B to walk, tap B to use a switch or door, and press A to fire. Four quick B taps open the menu. In the menu, hold B and press A to recenter.

This beta has no sound or saves. The first map was tested on hardware. A full playthrough is still unverified. For a source build see [the build workflow](.github/workflows/build.yml) and [the packer](pack.py).

## О проекте
По нашим данным, это первый автономный порт Freedoom для M5Stack StickS3 со всеми девятью картами первого эпизода. Все карты помещаются во встроенной памяти. Если вы знаете более ранний проект с такой же функциональностью, пришлите ссылку в Issues.

Играйте без microSD и внешнего контроллера. Поворачивайте устройство для прицеливания, удерживайте B для ходьбы и нажимайте A для стрельбы.

**Бета 0.2.0** · Исправлен порядок байтов RGB565. Четыре коротких нажатия B открывают меню. На устройстве проверены запуск первой карты и отрисовка кадров. Прохождение всех карт пока не проверено.
Экспериментальный порт для ESP32-S3-PICO-1, 8 МБ flash и 8 МБ OPI PSRAM.
Включает эпизод 1 Freedoom 0.13.0, карты E1M1–E1M9. Звук и сохранения не поддерживаются.
Карта microSD не требуется. Содержимого коммерческой игры Doom в образе нет.

## Установка

Сохраните резервную копию устройства. Запись полного образа заменяет таблицу разделов,
прежнее приложение и данные во встроенной памяти. Адрес записи 0x0.
Пример для esptool 5 с подстановкой своего порта вместо COM27

    esptool --chip esp32s3 --port COM27 --no-stub --after watchdog-reset write-flash -z 0x0 StickS3-Freedoom.bin

## Управление

Держите устройство горизонтально, экраном к себе под небольшим углом. Нажмите и отпустите A для старта.
Наклон в стороны поворачивает игрока. Удерживайте B для движения вперёд, отпустите для остановки.
A стреляет, в том числе во время движения. Короткое нажатие B открывает дверь или активирует переключатель.
Четыре быстрых нажатия B открывают главное меню. Нажимайте короче 180 мс с паузами до 330 мс.
Одиночное действие срабатывает после паузы, чтобы при вызове меню не открывалась дверь.
В меню выбирайте пункт наклоном, подтверждайте кнопкой A, возвращайтесь кнопкой B.
Для калибровки в меню зажмите B и, удерживая её, нажмите A. Отпустите обе кнопки.
На начальном экране цветные полоски идут слева направо в порядке красный, зелёный, синий.
При перезагрузке игра начинается заново.

## Сборка

Исходный движок взят из https://github.com/vs4vijay/M5Doom/tree/fc601639494e089702a1ada082eb51aaafc03722
на основе doomgeneric. Изменения для StickS3 от 19 декабря 2026 года включают
вывод 240×135, кнопки, акселерометр, выделение PSRAM, распаковку из flash,
запуск первого уровня и отключение демонстраций. Код движка и порта распространяется под GPL v2.
Сохраняйте исходники, лицензии и уведомления об авторстве вместе с бинарным файлом.

Установите Arduino CLI, ядро esp32:esp32 3.3.12 и библиотеки M5Unified 0.3.1, M5GFX 0.3.1.
Распакуйте freedoom1.wad из https://github.com/freedoom/freedoom/releases/download/v0.13.0/freedoom-0.13.0.zip в текущую папку.
Выполните из каталога с pack.py

    arduino-cli compile --fqbn esp32:esp32:esp32s3:FlashSize=8M,PartitionScheme=default_8MB,USBMode=hwcdc,CDCOnBoot=cdc,PSRAM=opi --build-path build StickS3Doom
    python pack.py freedoom1.wad build/StickS3Doom.ino.merged.bin

Используйте итоговый StickS3-Freedoom.bin. Промежуточный merged.bin не содержит игровых данных.
Скрипт проверяет контрольную сумму исходного WAD, оставляет первый эпизод, удаляет аудио,
демонстрации и часть неиспользуемой графики, сжимает ресурсы по отдельности и сверяет распаковку.
Freedoom распространяется по условиям Freedoom-LICENSE.txt. Авторы перечислены в Freedoom-CREDITS.txt.





