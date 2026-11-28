# Практическая работа № 3. Вариант 20

Ассемблер и интерпретатор учебной стековой виртуальной машины на C++17.

## Язык ассемблера

Исходная программа записывается в UTF-8 CSV без заголовка. У каждой команды два поля: имя и операнд.
Пустые строки пропускаются. Поля записываются без кавычек, пробелы по их краям допускаются.
Команды чувствительны к регистру. Операнд, если он нужен, записывается десятичным целым.

| Команда | A | B | Действие |
| --- | ---: | --- | --- |
| `push` | 44 | 0–2047 | Положить константу на стек |
| `load` | 107 | Пустое поле | Снять адрес со стека и положить на стек прочитанное значение |
| `store` | 163 | Пустое поле | Снять значение, затем адрес и записать значение по этому адресу |
| `bswap` | 182 | 0–127 | Снять значение, затем базу. Записать значение с обратным порядком байтов по адресу база + B |

Поле A всегда занимает первый байт команды. Поле B занимает 11 бит у `push` и 7 бит у `bswap`.
Байты B идут от младшего к старшему. Свободные биты заполняются нулями.

## Сборка и проверка

В Windows требуется Visual Studio или Build Tools с компонентом «Разработка классических приложений на C++».
Из корня проекта выполните следующие команды в PowerShell.

```powershell
.\build.bat
.\run.bat assemble tests\encoding.csv build\encoding.bin --test-fields
.\run.bat assemble tests\encoding.csv build\encoding.bin --test
.\run.bat assemble tests\copy.csv build\copy.bin
.\run.bat interpret build\copy.bin build\copy.xml 30 32
.\run.bat assemble tests\bswap.csv build\bswap.bin
.\run.bat interpret build\bswap.bin build\bswap.xml 43 45
powershell -NoProfile -ExecutionPolicy Bypass -File .\tests\run.ps1
```

Команда `assemble` записывает двоичный файл и сообщает его размер в байтах. Режим `--test-fields` выводит
также поля A и B, режим `--test` выводит байты каждой команды. `--help` выводит справку.

Эталоны полей и байтов для `encoding.csv` проверяют функции `Test-InstructionFields` и `Test-MachineCode`.
[Тесты](tests/run.ps1)

## Выполнение и дамп памяти

Команда `interpret` читает команды из двоичного файла, выполняет их и формирует XML-дамп.
Стек и память данных находятся отдельно от потока команд. Элементы стека, значения и адреса в памяти
представлены беззнаковыми 32-битными числами. При запуске стек пуст, а все ячейки содержат ноль.
Адреса диапазона задаются десятичными числами от 0 до 4 294 967 295. Обе границы входят в дамп.

При ошибке программа выводит сообщение в стандартный поток ошибок и возвращает код 1.
Ошибки интерпретации содержат смещение команды в байтах. Дамп формируется после успешного выполнения.

Программа [copy.csv](tests/copy.csv) копирует значения из ячеек 20–22 в ячейки 30–32.

```xml
<?xml version="1.0" encoding="UTF-8"?>
<memory>
  <cell address="30">7</cell>
  <cell address="31">930</cell>
  <cell address="32">2047</cell>
</memory>
```

## Операция bswap

Для значений УВМ выбрана разрядность 32 бита. `bswap` меняет порядок всех четырёх байтов слова.
Например, 930 (`0x000003A2`) становится 2 718 105 600
(`0xA2030000`). Перед командой положите на стек базовый адрес, затем значение. Команда снимет оба и запишет
результат в ячейку с адресом `база + B`. Сумма должна помещаться в диапазон адресов.

Программа [bswap.csv](tests/bswap.csv) записывает `bswap(930)` по адресу `40 + 3`, читает его и вторым обменом
возвращает 930 в ячейку 44. Также она использует `bswap(1)` как базовый адрес и проверяет максимальное смещение 127.

## Поэлементное преобразование вектора

Каждая программа записывает десять исходных элементов в ячейки 100–109. При обработке элемента с индексом `i`
программа кладёт на стек базу 100 и значение, прочитанное из ячейки `100 + i`. Затем `bswap,i` записывает
результат в ту же ячейку. Тесты сверяют все десять значений и проверяют соседние ячейки 99 и 110.

| Программа | Исходный вектор |
| --- | --- |
| [Малые числа](tests/vector-small.csv) | `[0, 1, 2, 3, 4, 5, 6, 7, 8, 9]` |
| [Границы байтов](tests/vector-mixed.csv) | `[255, 256, 257, 258, 511, 512, 513, 930, 1024, 2047]` |
| [Повторы и битовые шаблоны](tests/vector-patterns.csv) | `[0, 0, 1, 2047, 1, 2047, 1023, 1024, 1365, 1706]` |

```powershell
.\run.bat assemble tests\vector-mixed.csv build\vector-mixed.bin
.\run.bat interpret build\vector-mixed.bin build\vector-mixed.xml 100 109
Get-Content build\vector-mixed.xml
```

```xml
<?xml version="1.0" encoding="UTF-8"?>
<memory>
  <cell address="100">4278190080</cell>
  <cell address="101">65536</cell>
  <cell address="102">16842752</cell>
  <cell address="103">33619968</cell>
  <cell address="104">4278255616</cell>
  <cell address="105">131072</cell>
  <cell address="106">16908288</cell>
  <cell address="107">2718105600</cell>
  <cell address="108">262144</cell>
  <cell address="109">4278648832</cell>
</memory>
```

## Где реализованы этапы

### Этап 1. Перевод программы в промежуточное представление

- [`read_assembly`](src/assembler.cpp#L53) читает CSV, а [`parse_instruction`](src/assembler.cpp#L38)
  и [`parse_operand`](src/assembler.cpp#L19) проверяют поля и формируют команды.
- [`Instruction`](src/instruction.h#L32) хранит описание команды и операнд.
  [`write_fields`](src/assembler.cpp#L86) печатает поля для режима `--test-fields`.
- [`Test-InstructionFields`](tests/run.ps1#L54) сравнивает поля команд из [encoding.csv](tests/encoding.csv)
  с эталоном методички.

### Этап 2. Формирование машинного кода

- [`encode`](src/machine_code.cpp#L15) кодирует поля команды.
  [`write_machine_code`](src/machine_code.cpp#L38) записывает байты в файл и возвращает их число.
  [`assemble`](src/main.cpp#L23) выводит размер файла и включает показ байтов по флагу `--test`.
- [`Test-MachineCode`](tests/run.ps1#L61) сравнивает байты в выводе и файле с эталоном для
  [encoding.csv](tests/encoding.csv), а также проверяет размер.

### Этап 3. Интерпретатор и операции с памятью

- [`read_instruction`](src/machine_code.cpp#L61) декодирует очередную команду.
  [`execute_program`](src/interpreter.cpp#L75) ведёт цикл исполнения, а [`execute`](src/interpreter.cpp#L50)
  выполняет `push`, `load` и `store`.
- [`interpret` в CLI](src/main.cpp#L50) принимает пути и границы диапазона.
  [`write_dump`](src/interpreter.cpp#L89) записывает итоговое состояние в XML.
- [`Test-MemoryCopy`](tests/run.ps1#L71) проверяет исходный массив и копию после запуска [copy.csv](tests/copy.csv).
  [`Test-InvalidInput`](tests/run.ps1#L93) проверяет диагностику ошибок.

### Этап 4. Реализация операции bswap

- [`swap_bytes`](src/interpreter.cpp#L38) переставляет четыре байта, а [`indexed_address`](src/interpreter.cpp#L43)
  проверяет сумму базы и смещения. [Ветка `Opcode::bswap`](src/interpreter.cpp#L66) записывает результат в память.
- [`Test-ByteSwap`](tests/run.ps1#L75) запускает [bswap.csv](tests/bswap.csv) и проверяет обмен байтов,
  двойное преобразование и запись с максимальным смещением.

### Этап 5. Выполнение тестовой задачи

- Поэлементное преобразование реализовано в программах [vector-small.csv](tests/vector-small.csv#L32),
  [vector-mixed.csv](tests/vector-mixed.csv#L32) и [vector-patterns.csv](tests/vector-patterns.csv#L32).
- [`Test-Vectors`](tests/run.ps1#L81) задаёт три эталонных результата.
  [`Test-Memory`](tests/run.ps1#L31) собирает и исполняет каждую программу и сверяет её XML-дамп.
