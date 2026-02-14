## LOKI89/91 — Windows-friendly build and CLI utilities

Этот репозиторий содержит оригинальные исходники LOKI (варианты 1989 и 1991 годов) из книги Брюса Шнайера, а также:
- простые CLI-утилиты для шифрования/дешифрования: `loki89.exe` и `loki91.exe` (ECB + PKCS#7);
- скрипт сборки под Windows PowerShell: `build.ps1`;
- утилиту сертификации `cert89.exe`/`cert91.exe` для проверки тест-векторов.

Оригинальные файлы и авторские права сохранены в исходниках (`LOKI89.C`, `LOKI91.C`, `LOKICERT.C`, `LOKI.H`, `LOKI.I`).

### Содержимое
- `LOKI89.C` — реализация LOKI89
- `LOKI91.C` — реализация LOKI91
- `LOKICERT.C` — программа сертификации (чтение триплетов K/P/C)
- `LOKI.H`, `LOKI.I` — заголовок и таблицы S/P-боксов
- `LOKI89CLI.C`, `LOKI91CLI.C` — простые CLI-обёртки (ECB, PKCS#7)
- `SINGLE89`, `SINGLE91` — одиночные тестовые триплеты
- `TRIPLE89`, `TRIPLE91` — наборы тестовых триплетов
- `BUILD.PS1` — скрипт сборки под Windows (MSVC cl или MinGW gcc)
- `README-WIN.md` — краткая заметка по сборке и использованию в Windows

## Сборка на Windows

Требования (одно из):
- MSVC (cl) из Visual Studio/Build Tools; или
- MinGW gcc (MSYS2/MinGW).

Сборка через PowerShell:
```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\build.ps1
```

Скрипт автоматически выберет `cl`, если он в PATH, иначе попробует `gcc`.

Замечания по gcc/MinGW:
- Исходники имеют расширение `.C`, которое gcc трактует как C++.
- В скрипте для gcc явно указывается язык C флагом `-x c`.

Прямые команды gcc (альтернатива скрипту):
```powershell
gcc -O2 -DLITTLE_ENDIAN -x c LOKI89.C LOKICERT.C -o cert89.exe
gcc -O2 -DLITTLE_ENDIAN -x c LOKI91.C LOKICERT.C -o cert91.exe
gcc -O2 -DLITTLE_ENDIAN -x c LOKI89.C LOKI89CLI.C -o loki89.exe
gcc -O2 -DLITTLE_ENDIAN -x c LOKI91.C LOKI91CLI.C -o loki91.exe
```

Опция `-DLITTLE_ENDIAN` включает перестановку байт для little-endian машин (Windows/x86_64).

## Использование CLI (ECB + PKCS#7)

Обе утилиты имеют одинаковый интерфейс:
```powershell
./loki89.exe -e|-d -k <16hex> [-i infile] [-o outfile]
./loki91.exe -e|-d -k <16hex> [-i infile] [-o outfile]
```

- `-e`/`-d` — режим шифрования/дешифрования.
- `-k` — ключ из 8 байт в виде 16 шестнадцатеричных символов (например, `0011223344556677`).
- `-i`/`-o` — вход/выход; если не указаны, используются `stdin`/`stdout`.
- Режим блочный ECB, выравнивание PKCS#7. Это учебный/демо режим; для реальных данных используйте режимы с IV (например, CBC) с аутентификацией.

Примеры:
```powershell
./loki89.exe -e -k 0011223344556677 -i in.bin -o enc89.bin
./loki89.exe -d -k 0011223344556677 -i enc89.bin -o dec89.bin

./loki91.exe -e -k 0011223344556677 -i in.bin -o enc91.bin
./loki91.exe -d -k 0011223344556677 -i enc91.bin -o dec91.bin
```

Проверка совпадения с исходником (cmd):
```cmd
fc /b in.bin dec89.bin
fc /b in.bin dec91.bin
```

## Сертификация (тест-векторы)

Сборка создаёт `cert89.exe` и `cert91.exe`. Они читают строки с тремя полями (K P C) в hex и проверяют, совпадает ли шифртекст.

Примеры запуска (cmd):
```cmd
type TRIPLE89 | .\cert89.exe
type TRIPLE91 | .\cert91.exe
```

Логи примеров с трассировкой см. в `SINGLE89.LOG`, `SINGLE91.LOG` (для них нужна сборка с `-DTRACE=2`).

## Создание тестового бинарного файла

Создать 16-байтовый файл из hex (cmd + certutil):
```cmd
echo 000102030405060708090A0B0C0D0E0F>hex.txt && certutil -f -decodehex hex.txt in.bin >NUL
```

## Предупреждения и ограничения

- Режим ECB без IV и аутентификации не предназначен для реальных данных.
- Ключ строго 8 байт (64 бита) — указывать как 16 hex-символов.
- Выравнивание PKCS#7 при шифровании всегда добавляет как минимум один блок паддинга.
- Для файлов, длина которых не кратна 8, паддинг снимается при расшифровании; при повреждении данных будет ошибка «bad padding or input length».

## Трассировка и отладка

Можно пересобрать исходные реализации с `-DTRACE=n` (1..3) для вывода промежуточных значений (см. комментарии в исходниках). В PowerShell-скрипте можно добавить флаг в переменную `$defs`.

## Благодарности и лицензирование

Оригинальные авторы: Lawrence Brown, Matthew Kwan (см. заголовки в файлах исходников). Авторские права и условия — согласно комментариям в файлах.


