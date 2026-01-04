# OS32 - 32-bit Operating System

Полноценная 32-битная операционная система с собственным загрузчиком, ядром, драйверами и CLI.

## Сборка

```bash
make          # Собрать систему
make clean    # Очистить
make disk     # Создать тестовый диск 32MB
make run      # Запустить в QEMU
```

## Требования к компилятору

- `nasm` - для ассемблера
- `clang` или `gcc` с поддержкой `-m32`
- `ld.lld` или `ld` с поддержкой elf32-i386
- `qemu-system-i386` - для тестирования

Для кросс-компиляции используйте `i686-elf-gcc` и `i686-elf-ld`.

## Структура проекта

```
os32/
├── boot/           # Загрузчик (stage1 + stage2)
├── kernel/         # Ядро (entry, IDT, память, exec)
├── drivers/        # Драйверы (VGA, ATA, клавиатура)
├── fs/             # Файловые системы (FAT32)
├── shell/          # Командная оболочка
├── lib/            # Библиотечные функции
├── include/        # Заголовочные файлы
└── build/          # Скомпилированные файлы
```

## Функционал

### Загрузчик
- Двухэтапная загрузка (stage1 512B, stage2 8KB)
- Включение A20 line
- Переход в защищённый режим (Protected Mode)
- Загрузка ядра по адресу 0x10000

### Ядро
- IDT с обработкой исключений и IRQ
- Менеджер памяти с защитой от переполнения буферов
- Загрузка и выполнение программ
- Serial + VGA вывод

### Драйверы
- VGA текстовый режим 80x25 с цветами
- ATA PIO для IDE дисков
- PS/2 клавиатура с раскладкой US

### Файловая система FAT32
- Монтирование/размонтирование
- Форматирование дисков
- Создание/удаление файлов и директорий
- Чтение/запись файлов
- LFN не поддерживается (только 8.3)

### Команды Shell

| Команда | Описание |
|---------|----------|
| help | Показать справку |
| clear | Очистить экран |
| disks | Список дисков |
| mount [n] | Монтировать диск |
| format n [label] | Форматировать диск |
| ls [path] | Содержимое директории |
| cd path | Сменить директорию |
| cat file | Показать файл |
| mkdir name | Создать директорию |
| rm file | Удалить файл |
| write file data | Записать в файл |
| dump addr [len] | Дамп памяти |
| peek addr | Прочитать байт |
| poke addr val | Записать байт |
| exec addr | Выполнить код |
| load file | Загрузить программу |
| run [args] | Запустить программу |
| mem | Информация о памяти |
| reboot | Перезагрузка |

## Безопасность

- Валидация указателей перед обращением
- Защита от buffer overflow
- Санитизация путей (защита от directory traversal)
- Проверка границ при работе с памятью
- Проверка прав доступа к диску

## Запуск

```bash
# В QEMU с графикой
qemu-system-i386 -drive file=build/os32.img,format=raw

# В QEMU без графики (serial консоль)
qemu-system-i386 -drive file=build/os32.img,format=raw -nographic

# С дополнительным диском
qemu-system-i386 -drive file=build/os32.img,format=raw \
                 -drive file=build/disk.img,format=raw
```

## Пример работы

```
OS32 Kernel v1.0
Initializing IDT... OK
Initializing memory... OK (4095 KB)
Initializing keyboard... OK
Scanning disks...
ATA0: QEMU HARDDISK (1 MB)
ATA1: QEMU HARDDISK (32 MB)

OS32 Shell. Type 'help' for commands.

/> format 1 MYDATA
Format disk 1? (y/n) y
Formatted successfully
/> mount 1
Mounted disk 1
/> mkdir docs
/> write docs/hello.txt Hello World
/> cat docs/hello.txt
Hello World
/> ls
  [docs]
/> mem
Used: 0 KB
Free: 4095 KB
```

## Лицензия

Public Domain / MIT
