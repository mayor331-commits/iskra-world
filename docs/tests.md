# Контрольный прогон / Reproduction log

**2027-01-01 · Linux · C++17 · Python 3.12 · `make test`**

| Набор / Suite | Результат / Result |
| --- | --- |
| [Drive](../bench/test/sim.cpp) | 11 / 11 · две виртуальные оси / two virtual axles |
| [Invariants](../bench/test/check.cpp) | 1 442 401 пар входов / input pairs · предел и симметрия / cap and symmetry |
| [Hall](../hall/tests/test.cpp) | 32 последовательности / sequences + glitch, jump, invalid input |
| [Walk](../experiments/test_walk.py) | 7 / 7 · текстовая комната / text room |

## Реверс / Reverse

![Смоделированные задания скорости для бортов / Simulated side setpoints](reversal.svg)

Мы запросили задний ход на 4,10 с. Модель сначала вывела оба борта в ноль. При нулевых заданиях и малых скоростях всех четырёх виртуальных колёс прошли 230 мс. Отрицательное задание появилось на 5,34 с. Для повторения смотрите столбцы `time_ms`, `target_L`, `target_R` файла `build/trip.csv` после `make bench`.

We requested reverse at 4.10 s. The model ramped both sides down to zero and recorded 230 ms with zero setpoints and all four virtual wheels near rest. The first negative setpoint appeared at 5.34 s. Reproduce the plot from `time_ms`, `target_L` and `target_R` in `build/trip.csv` after `make bench`.

## Отказы / Fault injection

Отдельные модельные прогоны начинаются с исправного движения. Событие вводится в 2000 мс, последний корректный пакет перед потерей связи пришёл в 1990 мс. В таблице дано абсолютное время блокировки с начала каждого сценария.

Each simulated run starts with a working system. We introduce a fault at 2000 ms. For lost streams the last good packet arrived at 1990 ms. Lock times below are absolute timestamps from the start of each run.

| Сценарий / Scenario | Блокировка / Locked at |
| --- | --- |
| STOP, PLUG, RELEASE | 2000 ms |
| NO_FRONT, NO_REAR, BAD_REAR_XOR | 2090 ms |
| NO_COMMAND, NO_AUTO_RESTART | 2240 ms |
| STUCK_WHEEL | 2350 ms |

В оставшихся двух сценариях DRIVE_TURN_REVERSE и PIVOT блокировки не было. Эти числа описывают реакцию алгоритма. По ним нельзя определить тормозной путь машины.

DRIVE_TURN_REVERSE and PIVOT completed without locking. These numbers describe software behaviour. Physical stopping distance remains unmeasured.

[Схемы и ограничения / Diagrams and limits](hardware.md) · [Experiment 001](../experiments/001.md)
