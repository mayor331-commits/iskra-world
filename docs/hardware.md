# Iskra 4×4 · От донора до стенда / From donor to bench

[Русский](../README.md) · [English](../README.en.md) · [История / Field notes](field-notes.md)

| Разобранный донор / Donor chassis | Литая половина / Cast half |
| --- | --- |
| ![Шасси с мотор-колёсами / Chassis and hub motors](donor.webp) | ![Половина корпуса / Half of the housing](casting.webp) |

Два кадра из разборки в декабре 2026 года. Фотографии показывают детали, которые разбирали и измеряли. Синие крылья на обложке пока существуют в эскизе.

These December 2026 photos show the parts we took apart and measured. The blue fenders on the cover belong to the design study.

## Компоновка / Layout

![Продольная ось качания переднего моста / Longitudinal pivot on front axle](axle.svg)

Предлагаем оставить задний мост неподвижным относительно рамы, а переднему дать качаться вокруг продольного пальца. На виде спереди одно колесо стоит выше. Колея 500 мм и угол 7° иллюстрируют принцип. На обложке показан отдельный вариант кузова с базой 520 мм. До изготовления нужно проверить зазоры при крайних положениях. По этим эскизам металл резать рано.

The rear axle would stay fixed to the frame. A longitudinal pivot would let the front axle rock as one wheel rises. The 500 mm track and 7° angle illustrate the motion. The cover shows a separate body concept with a 520 mm wheelbase. Check clearances through the full range of motion before producing fabrication drawings.

| Узел / Part | Состояние / Status |
| --- | --- |
| Polaris PVCR Wave 15, Honor 20, Tapo C216 | Первая платформа, телефон и внешний обзор / First platform, onboard phone and external view |
| 2 гироскутера / 2 hoverboards | Четыре мотор-колеса для второй платформы / Donors for four hub motors |
| Сталь / Steel | Лонжероны 20 × 40 мм, поперечины 20 × 20 мм / Rails 20 × 40 mm, crossmembers 20 × 20 mm |
| ESP32-S3-DevKitC-1, N16R8 | Стенд и наблюдатель Холла / Bench and Hall observer |
| TPK3.0 | Видели маркировку на платах. Протокол привода не подтверждён / Board marking observed. Motor protocol unverified |
| Mini PC, D500 lidar, cameras, range sensors | План интеграции / Planned integration |

## Поток данных / Data flow

Так мы хотим разделить выбор маршрута и разрешение движения. Стрелки описывают информацию. Это проект интерфейсов, силовой разводки здесь нет.

The proposal separates route selection from permission to move. Arrows represent information. Motor wiring remains unverified.

```mermaid
flowchart TD
  cam["Камера / Camera"] --> frame["Кадр и время / Frame + time"]
  frame --> ai["ИИ / AI"]
  ai -->|Intent| gate{"Локальная проверка / Local gate"}
  frame -->|Age| gate
  sensors["Дальномеры / Range sensors"] --> gate
  gate -->|Allow| drive["Один шаг / One step"]
  gate -->|Deny| hold["Стоп / Hold"]
  drive --> check["Подтвердить остановку / Verify rest"]
  check -->|Fresh view| frame
  human["Оператор / Operator"] --> cut["Независимый стоп / Independent stop"]
  cut --> hold
  check -->|Unconfirmed| hold
```

Что ещё предстоит испытать на машине — пропажу свежих кадров и команд, выход из разрешённой зоны, задержку остановки и отказ перезапуска без участия оператора. Программный ноль на выходе модели сам по себе не подтверждает физическую остановку.

Outstanding hardware tests include loss of fresh frames and commands, boundary violations, stopping latency and prevention of automatic restarts. A zero software setpoint alone cannot confirm a physical stop.

## Датчики Холла / Hall inputs

Логическая схема чтения в [исходниках](../hall/src/main.cpp). Назначение физических проводов конкретного колеса ещё нужно подтвердить. Здесь нет указаний подключать их напрямую.

This diagram describes the [observer source](../hall/src/main.cpp). The donor connector pinout is still unverified. No direct connection to an unknown harness is implied.

```mermaid
flowchart LR
  a["GPIO 4 · bit 0"] --> state["Код / Code 0…7"]
  b["GPIO 5 · bit 1"] --> state
  c["GPIO 6 · bit 2"] --> state
  state --> good{"250 µs?"}
  good -->|Stable| trace["first64 · steps · jumps"]
  good -->|Pending| wait["Ждать / Wait"]
  trace --> usb["USB · JSON"]
```

В декабре на ESP32-S3 без подключённого колеса проверили команды по USB. В режиме HAND с внутренними подтяжками получили `pins=7`, `steps=0`, `jumps=0`. Это исходное состояние пустых входов. Следующий результат, которого ждём, — воспроизводимая последовательность при ручном вращении в обе стороны с проверенным интерфейсом.

In December we exercised USB commands on a bare ESP32-S3. With internal pull-ups HAND returned `pins=7`, `steps=0`, `jumps=0`. This is the unconnected baseline. The next milestone is a repeatable trace during slow hand rotation in both directions with a verified interface.

| USB · 115200 · LF | Поведение программы / Program behaviour |
| --- | --- |
| STATUS | Состояние в JSON / JSON snapshot |
| HAND | Слабые подтяжки, запись до 60 с / Weak internal pull-ups, up to 60 s |
| CAPTURE | Запись без подтяжек до 60 с / Capture without pull-ups for up to 60 s |
| STOP | Конец записи, снять подтяжки / End capture and release pull-ups |

STOP прекращает сбор данных. Этот наблюдатель не управляет мотором.  
STOP ends data capture. This observer has no motor control.

## Модель привода / Drive simulation

В [модели](../bench/IskraBench/Drive.h) к скорости левого борта прибавляется поправка поворота, у правого она вычитается. При насыщении обе команды уменьшаются пропорционально. Выходы идут в [два виртуальных моста](../bench/IskraBench/Bench.h). Эмуляция пакетов в памяти не подтверждает совместимость со штатными контроллерами.

The drive model adds a turn offset to the left side and subtracts it from the right. Both outputs scale together at saturation. Two virtual axles respond with lag and rounded RPM. In-memory packet simulation does not establish compatibility with the donor boards.

| Проверка / Check | Модель / Simulation |
| --- | --- |
| Шаг / Tick | 10 ms |
| Предел задания / Setpoint cap | 600 mm/s |
| Потеря команды / Command timeout | 250 ms |
| Потеря телеметрии / Feedback timeout | 100 ms |
| Выдержка перед реверсом / Neutral dwell | ≥ 200 ms |
| Сценарий разворота скорости / Reversal trace | Запрос / Request 4.10 s → первое отрицательное задание / first negative setpoint 5.34 s |

Это параметры симуляции, в ней нет модели сцепления, тока, уклона или тормозного пути.  
These values belong to the simulation. It does not model traction, motor current, slopes or braking distance.

## Повторить / Reproduce

В корне проекта / From the repository root

```sh
make bench
make hall
```

C++17, GNU Make. Первая цель создаёт `build/trip.csv` с 881 отсчётом. Вторая запускает синтетические последовательности Холла. Обе работают на компьютере. Для отдельной сборки под ESP32-S3 в PlatformIO предусмотрены `pio run -d bench` и `pio run -d hall`. Это разные программы. Для симуляций плата не нужна.

The first target writes 881 samples to `build/trip.csv`. The second runs synthetic Hall sequences. Both run on a host computer. Optional separate PlatformIO builds for the ESP32-S3 use `pio run -d bench` and `pio run -d hall`. No board is required for either host test.
