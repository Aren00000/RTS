# Лабораторная работа №6 — Корутины

## Окружение
- ОС: Windows 11
- IDE: Visual Studio Code (CMake Tools), компилятор MSVC (Visual Studio Build Tools 2022, MSBuild 17.11)
- Терминал: Git Bash (MINGW64)
- Процессор: 8 физических ядер, 16 логических процессоров
- Сборка: CMake, генератор Visual Studio (multi-config), стандарт C++20 (`CMAKE_CXX_STANDARD 20`) — корутины доступны только с C++20

## Сборка и запуск
```bash
cmake -S . -B build
cmake --build build --config Release
./build/Release/task6_1.exe
./build/Release/task6_2.exe
```

## Пункт 1 — пример с cppreference со своим числом
Переписан пример с https://en.cppreference.com/w/cpp/language/coroutines.html. Корутина задана лямбда-функцией с `co_await std::suspend_always{}` в бесконечном цикле; поведение корутины описывает класс `promise`:
- `initial_suspend() = suspend_never` — корутина стартует сразу при вызове `lambda(7)`;
- `final_suspend() = suspend_always` — приостановка перед уничтожением;
- `return_void()`, `unhandled_exception()` — корутина ничего не возвращает, исключений не бросает;
- `get_return_object()` возвращает `std::coroutine_handle<promise>`, которым управляет main.

Специализация `std::coroutine_traits<coroutine_handle<promise>, int>` связывает тип возврата лямбды и тип её аргумента с классом `promise` (объявлена до определения лямбды, чтобы тело корутины нашло её). Своё число — 7: вызов `lambda(7)` сразу печатает 7 и приостанавливается; далее 10 вызовов `handle.resume()` с паузами 100 мс печатают следующие числа; в конце `handle.destroy()`.

![point1](screenshots/lab6_1.png)

Результат вывода:
```
7 8 9 10 11 12 13 14 15 16 17
```

## Пункт 2 — прогресс-бар на корутине, шкала из имени
Обещание `promise_type` хранит `current_value` и принимает этапы через `yield_value(int)`; `initial_suspend` и `final_suspend` — `suspend_always`, поэтому корутина стартует только по первому `resume()` и живёт до явного уничтожения. Тип задачи `task` — обёртка над `std::coroutine_handle<promise_type>` с RAII-удалением в деструкторе и методами `resume()`, `done()`, `get_value()`. Специализация `std::coroutine_traits<task, int>` включает нашу реализацию поведения корутины для функции, возвращающей `task` с одним int-аргументом.

Корутина `coro(steps)` создаёт видимость работы: на каждом этапе спит 100 мс и через `co_yield` возвращает номер пройденного этапа. Main крутит цикл «пока не done»: `resume()` и отрисовка шкалы по `get_value()`.

Свой прогресс-бар: шкала шириной 40 символов; заполненная часть вместо одинаковых `=` выводится символами имени `Aren` по кругу (`ArenArenAren...`), незаполненная — пробелами, справа процент выполнения:

![point2](screenshots/lab6_2.png)

Фрагмент вывода:
```
[Ar                                      ] 5%
[ArenA                                    ] 10%
[ArenAr                                   ] 15%
...
[ArenArenArenArenArenArenArenArenArenAren] 100%
work finished
```

## Зачем нужен promise (по вопросам лабораторной)
1. Promise — объект, управляющий состоянием корутины, её результатом и жизненным циклом: создание (`get_return_object`), старт (`initial_suspend`), завершение (`final_suspend`, `return_void`), исключения (`unhandled_exception`), передача значений (`yield_value`).
2. `get_return_object()` возвращает не сам promise, а объект управления корутиной: в пункте 1 это `coroutine_handle<promise>`, в пункте 2 — обёртка `task` вокруг handle.
3. `initial_suspend() = suspend_always` откладывает старт до первого `resume()` (пункт 2), `suspend_never` запускает сразу (пункт 1). `final_suspend() = suspend_always` оставляет handle валидным после завершения, чтобы внешний код корректно прочитал состояние и вызвал `destroy()`.
4. `yield_value(int)` — точка приостановки с передачей значения наружу: через него корутина сообщает номер этапа, который main превращает в процент прогресс-бара.

## Выводы
1. В C++20 корутины — это не готовая сущность, а набор точек расширения: поведение полностью определяется классом promise и специализацией `coroutine_traits`, что позволяет собирать собственные семантики переключения между подзадачами.
2. Лямбда может быть корутиной, если для её типа возврата и аргументов объявлена специализация `coroutine_traits` с promise.
3. Связка `co_yield` + `suspend_always` даёт управляемый генератор этапов: main дёргает `resume()` и рисует прогресс-бар, не зная внутренностей работы.
4. RAII-обёртка над `coroutine_handle` (деструктор вызывает `destroy()`) защищает от утечки кадра корутины при `final_suspend = suspend_always`.