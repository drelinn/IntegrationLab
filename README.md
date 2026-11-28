# IntegrationLab — лабораторна робота №7, варіант 1: чисельне інтегрування
Модернізація статичної бібліотеки чисельного інтегрування: обробка винятків,
гарантії безпеки щодо винятків, RAII, модульні тести Google Test.
## Структура проєкту
| Каталог / файл | Призначення |
|---|---|
| `include/IntegrationExceptions.h` | ієрархія власних винятків |
| `include/Integration.h`, `src/Integration.cpp` | методи прямокутників, трапецій, Сімпсона + перевірки |
| `include/IntegrationTask.h`, `src/IntegrationTask.cpp` | клас `IntegrationTask` зі станом та інваріантами |
| `include/ScopeLogger.h` | RAII-клас для дослідження розкручування стека |
| `demo/main.cpp` | демонстраційна програма `IntegrationDemo` |
| `antipattern/main.cpp` | демонстрація некоректних підходів `AntipatternDemo` |
| `tests/IntegrationTests.cpp` | модульні тести Google Test (`IntegrationTests`) |
## Збирання та запуск
Visual Studio 2026 + CMake + vcpkg (manifest-режим):
1. Відкрити каталог проєкту (File → Open → Folder).
2. У `CMakePresets.json` перевірити шлях до `vcpkg.cmake` (за потреби змінити на свій).
3. У терміналі каталогу проєкту виконати: `vcpkg x-update-baseline --add-initial-baseline`
   (додасть `builtin-baseline` до `vcpkg.json`).
4. Вибрати пресет `x64-debug`, зібрати проєкт.
5. Запуск: `IntegrationDemo.exe`, `AntipatternDemo.exe`, `IntegrationTests.exe`
   або `ctest` у каталозі збирання / Test Explorer.
Негативний самоконтроль (вимкнений тест виявляє навмисну помилку):
    IntegrationTests.exe --gtest_also_run_disabled_tests --gtest_filter=*Unsafe*
## Інваріанти класу `IntegrationTask`
1. Підінтегральна функція не порожня.
2. `lower`, `upper` скінченні, `lower < upper`, довжина `upper - lower` скінченна.
3. Кількість розбиттів `partitions > 0`.
4. Точність `precision` скінченна і `> 0`.
5. Збережені результати завжди відповідають якомусь успішному обчисленню
   (разом із параметрами, для яких вони отримані: `isUpToDate()`).
Конструктора без параметрів немає — некоректний стан недоступний через публічний інтерфейс.
## Ієрархія винятків
```
std::runtime_error
 └─ IntegrationException
     ├─ InvalidIntervalException   (lower(), upper())
     ├─ NonFiniteValueException    (parameter(), value())
     ├─ PartitionCountException    (partitions())
     └─ ResultOverflowException    (method())
```
| № | Операція | Умова помилки | Виняток |
|---|---|---|---|
| 1 | конструктор, `setInterval`, `integrate*` | `a >= b` | `InvalidIntervalException` |
| 2 | те саме; обчислення | NaN/Inf у межах, точності або значенні `f(x)` | `NonFiniteValueException` |
| 3 | конструктор, `setPartitions`, `integrate*` | `n == 0` | `PartitionCountException` |
| 4 | `integrateSimpson`, `computeAll` | непарне `n` для Сімпсона | `PartitionCountException` |
| 5 | `integrate*`, `computeAll` | результат не скінченний (переповнення) | `ResultOverflowException` |
| 6 | конструктор, `setPrecision` | `precision <= 0` | `std::invalid_argument` |
| 7 | конструктор, `setFunction`, `integrate*` | порожня `std::function` | `std::invalid_argument` |
| 8 | `validateInterval` | `b - a` не скінченне | `std::overflow_error` |
| 9 | `results()`, `meetsPrecision()` | результатів ще немає | `std::logic_error` |
## Гарантії безпеки щодо винятків
| Метод | Гарантія |
|---|---|
| конструктор | strong (при винятку об'єкт не створюється) |
| `setInterval`, `setPartitions`, `setPrecision`, `setFunction` | **strong** (спочатку перевірка, потім noexcept-фіксація; `setFunction` — через `swap`) |
| `computeAll` | **strong** — prepare-then-commit: три методи й оцінка похибки рахуються у локальному `IntegrationResults tmp`, лише після успіху всіх розрахунків `results_ = tmp` |
| `results`, `meetsPrecision` | strong (не змінюють стан) |
| `lower`, `upper`, `partitions`, `precision`, `hasResults`, `isUpToDate` | **no-throw** (`noexcept`) |
| деструктори (`IntegrationTask`, `ScopeLogger`) | no-throw |
`computeAllUnsafe()` — навмисно некоректна версія (для негативного самоконтролю):
записує результати по одному, тому після винятку від Сімпсона `rectangle` і `trapezoid`
уже змінені — сильна гарантія порушена (базова зберігається).
## Дослідження розкручування стека
Ланцюжок: `main → level1 → level2 → level3`. У `level3` створюється `IntegrationTask`
з `lower = 10`, `upper = 5` → `InvalidIntervalException`. У `level2` виняток
перехоплюється за `const&`, виводиться діагностика, виконується `throw;`.
**Очікувана послідовність (записана до запуску):**
```
[ENTER] level1
[ENTER] level2
[ENTER] level3
Creating invalid task...
[EXIT ] level3
[LOG] level2 caught: <повідомлення>
[EXIT ] level2
[EXIT ] level1
[MAIN] ... <повідомлення>
Program continues normally.
```
Обґрунтування: деструктор `ScopeLogger` викликається під час виходу з кожної області
видимості у зворотному порядку створення; `level3` знищується ще до того, як керування
потрапить у `catch` у `level2`; `level2` знищується під час повторного поширення
(`throw;`), потім `level1`.

**Фактичний результат** (`IntegrationDemo`, частина C):
```
[ENTER] level1
[ENTER] level2
[ENTER] level3
Creating invalid task...
[EXIT ] level3
[LOG] level2 caught: Invalid integration interval: lower bound must be less than upper bound
[EXIT ] level2
[EXIT ] level1
[MAIN] InvalidIntervalException preserved: Invalid integration interval: lower bound must be less than upper bound
Program continues normally.
```
Фактичний результат збігся з очікуваним. Завдяки `throw;` у `main` виняток перехоплено
саме як `InvalidIntervalException` (тип збережено).
## Некоректні підходи до винятків (`AntipatternDemo`)
Винятки типів `int` і `std::string` **не** перехоплюються `catch (const std::exception&)`,
їх ловить лише `catch (...)`, який не дає ні типу, ні `what()`. Вираз `throw ex;`
призводить до object slicing (втрата типу `std::invalid_argument`), `throw;` — ні.
**Висновок.** Стандартні й користувацькі класи, похідні від `std::exception`, краще за
примітивні типи: єдиний інтерфейс `what()`, можливість централізованої обробки через
базовий клас, структуровані діагностичні дані (`parameter()`, `value()`, …), побудова
ієрархії та точний вибір обробника за типом. Примітивні типи не несуть інформації про
помилку, потребують окремого обробника для кожного типу і ускладнюють підтримку коду.
## Модульні тести
35 активних тестів + 1 вимкнений (негативний самоконтроль). Покривають: правильні
результати (`EXPECT_NEAR`), граничні значення, кожен сценарій помилки з перевіркою типу
винятку (`EXPECT_THROW`), діагностичні дані винятків, інваріанти, `noexcept`,
сильну гарантію (збереження всіх полів результатів після невдалої операції).
