# ДЗ 4 — бонусы

Глеб, M3107. [Отчёт по бонусам B и C](bonusy-b-c.pdf).

- B. [Резолвер зависимостей](bonus-b-resolver/README.md) с тремя примерами входных данных.
- C. [Декодер RISC-V](bonus-c-decoder/README.md) с проверкой сигналов для восьми команд.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Для тестов резолвера нужен Python 3. Примеры запуска из корня проекта при сборке в один вариант: `./build/resolver bonus-b-resolver/examples/station.txt` и `./build/decoder 0x00832283`.
