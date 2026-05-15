# MediaScanner

Утилита на C++ под Linux, которая периодически обходит указанный каталог и
формирует JSON-список найденных мультимедийных файлов (аудио, видео,
изображения).

Результат можно получать одним из двух способов:

1. **Файл** `~/.media_files` (поведение по умолчанию)
2. **HTTP** — `GET http://localhost:1234/media_files` (опциональный режим)

## Формат вывода

```json
{
  "audio": [
    "111.mp3",
    "222.wav"
  ],
  "video": [
    "333.mpg"
  ],
  "images": [
    "444.jpeg",
    "555.png"
  ]
}
```

## Поддерживаемые форматы

- **audio**: mp3, wav, flac, ogg, aac, m4a, wma
- **video**: mp4, avi, mkv, mov, wmv, flv, mpg, mpeg, webm
- **images**: jpg, jpeg, png, gif, bmp, tiff, tif, webp, svg

## Сборка

```bash
git clone <repo-url>
cd media_scanner
mkdir build && cd build
cmake ..
make
```

После сборки в каталоге `build/` появится исполняемый файл `media_scanner`.

## Запуск

### Базовый режим (запись в файл `~/.media_files`)

```bash
./media_scanner
```

По умолчанию обходится домашний каталог `$HOME` раз в 10 секунд.

### С настройкой пути и периодичности

```bash
./media_scanner --path /home/user/Documents --interval 30
```

### HTTP-режим (без записи на диск)

```bash
./media_scanner --http --port 1234
```

В отдельном терминале:

```bash
curl http://localhost:1234/media_files
```

### Все опции

```
Usage: ./media_scanner [OPTIONS]

Options:
  -p, --path PATH         Directory to scan (default: $HOME)
  -i, --interval SECONDS  Scan interval in seconds (default: 10)
  -H, --http              Serve JSON via HTTP instead of writing
                          to ~/.media_files
      --port PORT         HTTP port (default: 1234)
```

## Остановка

`Ctrl+C` — программа корректно обработает SIGINT/SIGTERM и завершится.
