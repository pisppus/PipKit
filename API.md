# PipKit 2.0.0 - API Reference

Embedded GUI-библиотека для ESP-IDF поверх ядра PipCore: экраны и навигация, виджеты, текст с SDF-шрифтами и иконками, фигуры, градиенты, blur и glow, статус-бар, уведомления, скриншоты, Wi-Fi и OTA. Рисует в полный буфер экрана или, если памяти мало, тайлами.

## Содержание

- [1. Установка](#1-установка)
- [2. Конфигурация (Kconfig)](#2-конфигурация-kconfig)
- [3. Быстрый старт](#3-быстрый-старт)
- [4. Инициализация](#4-инициализация)
- [5. Логотип](#5-логотип)
- [6. Базовые helpers](#6-базовые-helpers)
- [7. Layout](#7-layout)
- [8. Текст, шрифты и иконки](#8-текст-шрифты-и-иконки)
- [9. Фигуры](#9-фигуры)
- [10. Градиенты](#10-градиенты)
- [11. Эффекты](#11-эффекты)
- [12. Экраны и цикл](#12-экраны-и-цикл)
- [13. Статус-бар](#13-статус-бар)
- [14. Виджеты](#14-виджеты)
- [15. Списки и плитки](#15-списки-и-плитки)
- [16. Графики](#16-графики)
- [17. Уведомления, toast и ошибки](#17-уведомления-toast-и-ошибки)
- [18. Скриншоты](#18-скриншоты)
- [19. Wi-Fi](#19-wi-fi)
- [20. OTA обновления прошивки](#20-ota-обновления-прошивки)
- [21. Симулятор](#21-симулятор)

---

## 1. Установка

`PipKit` - компонент ESP-IDF (>= 6.0, C++23 `gnu++2b`). Ядро `pisppus/pipcore` подключается автоматически как зависимость.

**Вариант 1 - из реестра компонентов.** В папке приложения:

```bash
idf.py add-dependency "pisppus/PipKit^2.0.0"
```

Компонент-менеджер сам скачает PipKit, ядро PipCore и их зависимости при первой сборке - вручную ничего ставить не нужно.

**Вариант 2 - как локальный компонент.** Скопируйте (или подключите сабмодулем) папку `PipKit/` в проект и добавьте её в поиск компонентов в корневом `CMakeLists.txt`:

```cmake
set(EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_LIST_DIR}/PipKit")
```

Затем подключите компонент в приложении как обычно:

```cmake
idf_component_register(SRCS "main.cpp" REQUIRES PipKit)
```

**Подготовка проекта.** В `menuconfig` выберите драйвер и настройки панели в `PipCore → Display`, размер и пины - в `PipKit → Display`. Для OTA нужна таблица разделов с двумя OTA-слотами, для галереи скриншотов - раздел хранилища.

Весь публичный API доступен через один заголовок:

```cpp
#include <PipKit.hpp>
```

---

## 2. Конфигурация (Kconfig)

Все опции находятся в меню `PipKit`:

```bash
idf.py menuconfig → PipKit
```

| Опция | Описание | По умолчанию |
|---|---|---|
| `PIPKIT_DISPLAY_WIDTH` / `PIPKIT_DISPLAY_HEIGHT` | Размер панели в родной ориентации (до поворота) | 320 / 480 |
| `PIPKIT_DISPLAY_SPI_HZ` | Частота SPI | 80 МГц |
| `PIPKIT_DISPLAY_PIN_MOSI`, `_SCLK`, `_CS`, `_DC`, `_RST` | Пины дисплея; `-1` для MOSI/SCLK/CS - пины SPI по умолчанию, для RST - не подключён | 6, 5, 7, 8, -1 |
| `PIPKIT_DISPLAY_PIN_BL` | ШИМ подсветки; `-1` - подсветка всегда включена | -1 |
| `PIPKIT_FIRMWARE_TITLE` | Название прошивки на экранах загрузки, обновления и ошибки | `"PipKit"` |
| `PIPKIT_FIRMWARE_VERSION` | Версия прошивки `major.minor.patch`, OTA сравнивает её с версией на сервере | `"2.0.0"` |
| `PIPKIT_STATUS_BAR` | [Статус-бар](#13-статус-бар); выключенный - методы ничего не делают | on |
| `PIPKIT_SCREENSHOTS` | [Скриншоты](#18-скриншоты) | on |
| `PIPKIT_SCREENSHOT_TARGET` | Куда идут кадры: `Serial port` / `Flash gallery` | Flash gallery |
| `PIPKIT_WIFI` | Обслуживание [Wi-Fi](#19-wi-fi) в `ui.loop()` | on (требует WiFi в ядре) |
| `PIPKIT_WIFI_SSID` / `PIPKIT_WIFI_PASSWORD` | Сеть и пароль | `"admin"` / `"123456"` |
| `PIPKIT_OTA` | [OTA-обновления](#20-ota---обновления-прошивки) | on (требует OTA в ядре) |
| `PIPKIT_OTA_PROJECT_URL` | Адрес папки с манифестами обновлений | `"https://example.com/fw/PipKit"` |
| `PIPKIT_OTA_ED25519_PUBKEY_HEX` | Публичный ключ подписи обновлений, 64 hex-символа | нули |
| `PIPKIT_DEBUG_METRICS` | FPS, время кадра и память в статус-баре, лог аллокаций в консоль | off |
| `PIPKIT_DEBUG_DIRTY_RECTS` | Подсветка перерисованных областей | off |
| `PIPKIT_DEBUG_OVERDRAW` | Карта перерисовки | off |
| `PIPKIT_DEBUG_LAYOUT_BOUNDS` | Рамки виджетов и layout | off |

> **Панель настраивается в ядре.** Драйвер, поворот, порядок цветов, инверсия и перестановка байтов задаются в `PipCore → Display`, размер, пины и частота SPI - в `PipKit → Display`.

### Макросы для условной компиляции

| Макрос | Значение |
|---|---|
| `PIPKIT_VERSION` | Версия библиотеки (`"2.0.0"`) |
| `PIPKIT_STATUS_BAR`, `_SCREENSHOTS`, `_WIFI`, `_OTA` | Включена ли соответствующая часть (0/1) |
| `PIPKIT_SCREENSHOT_MODE` | `0` - выключено, `1` - консольный порт, `2` - галерея во flash |
| `PIPKIT_DEBUG_METRICS`, `_DIRTY_RECTS`, `_OVERDRAW`, `_LAYOUT_BOUNDS` | Включён ли отладочный режим (0/1) |
| `PIPKIT_DISPLAY_WIDTH`, `_HEIGHT`, `_SPI_HZ`, `_PIN_*` | Параметры дисплея из `menuconfig` |
| `PIPKIT_FIRMWARE_TITLE`, `PIPKIT_FIRMWARE_VERSION` | Строковые литералы из `menuconfig` |

---

## 3. Быстрый старт

Минимальная программа: экран с текстом и навигация двумя кнопками. Дисплей настроен в `menuconfig` (см. [Установка](#1-установка)).

```cpp
#include <PipKit.hpp>

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

using namespace pipkit;

GUI ui;

SCREEN(ScreenHome, 0)
{
    ui.clear(ui.rgb(8, 12, 16));
    ui.drawText()
        .font(WixMadeForDisplay, 24)
        .text("Hello, PipKit")
        .pos(center, 140)
        .color(ui.rgb(255, 255, 255));
}

extern "C" void app_main()
{
    ui.begin();
    ui.setScreen(ScreenHome);

    Button next(40);
    Button prev(18);
    next.begin();
    prev.begin();

    while (true)
    {
        ui.loopWithInput(next, prev);
        vTaskDelay(1);
    }
}
```

---

## 4. Инициализация

### Запуск GUI

`begin()` запускает дисплей с параметрами из `menuconfig` и создаёт буфер экрана:

```cpp
ui.begin();
ui.begin(1);
ui.begin(1, true);
```

- `rotation` принимает значения `0..3`, по умолчанию - поворот из `PipCore → Display` (`PIPCORE_DISPLAY_ROTATION`).
- `forceTiles = true` сразу включает tiled-mode.

**Tiled-mode.** Обычно экран рисуется целиком в буфер и отправляется на дисплей. Если памяти на такой буфер не хватает, библиотека сама переходит в tiled-mode: экран рисуется по частям (двумя полосами), и памяти нужно вдвое меньше. Когда память освободится, библиотека сама вернётся к обычному режиму, если tiled-mode не был включён через `forceTiles`.

Ограничения tiled-mode:

- анимации перехода между экранами отключены;
- повёрнутый экран при любом изменении перерисовывается целиком.

Проверить текущий режим можно через `ui.tiledMode()`.

#### Runtime-поворот экрана

```cpp
ui.setRotation(0);        // повернуть экран сразу или с анимацией по умолчанию
ui.setRotation(1, 620);   // тот же поворот, но со своей длительностью

ui.screenRotation();              // текущая ориентация 0..3
ui.rotationTransitionActive();    // идёт ли сейчас анимация переворота
```

- `setRotation(...)` меняет ориентацию уже после `begin()`
- сам дисплей не перенастраивается: библиотека поворачивает интерфейс и пересоздаёт буфер экрана под новый размер
- `screenRotation()` возвращает текущий поворот `0..3`
- `rotationTransitionActive()` подсказывает, что анимация поворота ещё идёт

### Подсветка и яркость

Если в `PipKit → Display` задан пин подсветки, `begin()` сам настраивает ШИМ и включает подсветку на максимальную яркость. Вручную подсветка подключается так:

```cpp
ui.setBacklight()
    .pin(48)          // pin
    .channel(0)       // PWM channel
    .freq(5000)       // PWM frequency
    .resolution(12);  // PWM resolution bits
```

Что важно:

- `pin` - обязательный
- `channel`, `frequency` и `resolution` можно не указывать
- после `setBacklight(...)` boot-анимация `LightFade` уже сама управляет яркостью
- если backlight не настроен, `LightFade` управлять нечем

#### Максимальная яркость

```cpp
ui.setMaxBrightness(70);   // ограничить максимум 70%
```

- диапазон `0..100`
- это верхний лимит яркости, библиотека использует этот лимит, когда сама меняет яркость
- на текущей ESP32-платформе значение сохраняется и потом подгружается автоматически

#### Текущая яркость

```cpp
ui.setBrightness(35);
```

- диапазон `0..100`
- новый уровень применяется к подсветке сразу
- значение ограничено сверху `maxBrightness()`, поэтому `setBrightness(90)` при `setMaxBrightness(70)` даст фактические `70`

```cpp
ui.brightness();
```

- возвращает текущую яркость; после перезагрузки она не сохраняется
- сохраняется только предел яркости из `setMaxBrightness(...)`

#### Своё управление подсветкой

```cpp
void myBacklight(uint16_t level) {
    // свой способ применить яркость
}

ui.setBacklightHandler(myBacklight);
```

- `setBacklightHandler(...)` подставляет свою функцию вместо встроенного ШИМ, например для внешнего драйвера подсветки
- `level` - уровень яркости `0..100`, который нужно применить
- если хватает `setBacklight()` или пина из `menuconfig`, этот API не нужен

---

## 5. Логотип

```cpp
ui.showLogo()
    .text("PISPPUS", "Digital Thermometer")
    .anim(FadeIn);
```

`showLogo()` запускает полноэкранную boot-анимацию с логотипом.
Размер текста библиотека подбирает сама под текущее разрешение экрана.

Параметры:

- `text(title, subtitle)` — две строки логотипа;
- `anim(...)` — `None`, `FadeIn`, `LightFade`;

Что делают анимации:

- `None` - просто сразу показывает логотип без анимации
- `FadeIn` - плавно проявляет текст из цвета фона
- `LightFade` - плавно поднимает яркость подсветки; для неё backlight должен быть заранее настроен

---

## 6. Базовые helpers

### Размеры

```cpp
ui.screenWidth();   // ширина вашего экрана
ui.screenHeight();  // высота вашего экрана
```

- `screenWidth()` и `screenHeight()` возвращают уже активный логический размер экрана
- удобно для центровки, адаптивных отступов и расчёта layout без хардкода

### Цвет

```cpp
ui.rgb(255, 255, 255);
0xFFFF;     // RGB565
0xFF6200;   // RGB888
```

- Библиотека поддерживает два практических способа задания цвета:
- `ui.rgb(r, g, b)` - обычный и основной способ. На вход подаётся `RGB888`, на выходе получается `RGB565`.
- прямой hex-литерал - если ты уже знаешь нужное значение заранее
- если метод принимает `uint16_t`, туда нужно передавать `RGB565`
- если метод принимает `uint32_t`, туда нужно передавать `RGB888` в виде `0xRRGGBB`

Для повторно используемых системных accent-цветов есть короткие semantic-токены:

```cpp
Warning; // #FF6200
Error;   // #FF0048
```

- их можно передавать в `color(...)`, `fillColor(...)`, `bgColor(...)` и другие места, где ожидается `RGB565`

### Очистка экрана

```cpp
ui.clear(ui.rgb(0, 0, 0));
```

- очищает весь текущий draw target указанным цветом

### Клип

```cpp
ui.setClip()
    .pos(10, 20)
    .size(120, 80);

// ... рисование только внутри области ...

ui.clearClip();
```

- `setClip()` ограничивает всю последующую отрисовку прямоугольной областью
- удобно для локальных redraw, списков, анимаций и виджетов в карточках
- `clearClip()` возвращает обычную отрисовку без ограничений

### Наследование стиля fluent

У fluent-объектов есть `derive()`. Это позволяет собрать базовый стиль один раз, а потом сделать на его основе несколько вариантов без копирования всей цепочки.

Пример:

```cpp
auto base = ui.drawButton()
    .size(120, 40)
    .baseColor(ui.rgb(0, 120, 255))
    .radius(10);

auto compact = base.derive()
    .size(96, 34);

base
    .label("Main")
    .pos(20, 160);

compact
    .label("Mini")
    .pos(20, 210);
```

После `derive()` исходный fluent становится шаблоном и сам больше не коммитится. Рисуется уже производная цепочка или финальная донастройка исходного объекта.

### Adaptive preview

```cpp
ui.setAdaptivePreview(240, 135, 7200);
ui.clearAdaptivePreview();
```

- это режим отладки: проверяет, как интерфейс выглядит на экранах меньшего размера
- `setAdaptivePreview(minWidth, minHeight, cycleMs)` плавно меняет размер области интерфейса от полного экрана до указанного минимума и обратно
- `screenWidth()` и `screenHeight()` при этом меняются, так что раскладка пересчитывается по-настоящему
- сам дисплей не меняется: уменьшается только область, в которой рисуется интерфейс
- `clearAdaptivePreview()` выключает этот режим и возвращает обычный размер экрана

## 7. Layout

Это layout-слой самого PipKit: им удобно создавать контейнеры, делать gap и раскладывать компоненты без ручного сдвига каждого элемента.

Базовые типы:

```cpp
UiSize   size{120, 40};
UiPoint  point{12, -8};
UiRect   rect{0, 0, 240, 320};
UiInsets insets{10, 10, 10, 10};
UiGap    gap{12, 8};
UiBox    box{ui.screenRect()};
```

### Slicing API

```cpp
UiRect root{0, 0, 240, 320};
UiRect work = inset(root, 10);

UiRect header = takeTop(work, 24, 8);
UiRect footer = takeBottom(work, 28, 8);
UiRect content = work;
```

`UiRect`, `UiFlowRow`, `UiFlowColumn` и `UiBox` это часть layout API PipKit, а не просто внутренние структуры.

Если нужен именно контейнерный fluent-стиль, контейнер создаётся через `ui.box()` или `ui.box(rect)`:

```cpp
UiBox page = ui.box().inset(10);
UiRect header = page.top(24, 8);
UiRect body = page.rest();

UiBox panel = ui.box(ui.area(20, 60, 200, 120)).inset(8);
UiRect title = panel.top(20, 6);
UiRect content = panel.rest();
```

Как это читать:

- `ui.box()` создаёт контейнер по всему экрану
- `ui.box(rect)` создаёт контейнер внутри уже готовой области
- `inset(...)` сужает контейнер изнутри
- `top / bottom / left / right / rest` режут контейнер на части и возвращают `UiRect`
- полученные `UiRect` потом передаются в `.in(rect)` у компонентов

Если нужен прямой low-level доступ, `ui.screenRect()` возвращает текущую экранную область как `UiRect`:

```cpp
UiRect page = inset(ui.screenRect(), 10);
UiRect header = takeTop(page, 24, 8);
UiRect body = page;
```

Доступно:

- `inset(rect, all)`
- `inset(rect, l, t, r, b)`
- `inset(rect, UiInsets{...})`
- `takeTop(...)`
- `takeBottom(...)`
- `takeLeft(...)`
- `takeRight(...)`
- `placeInside(...)`
- `centerIn(...)`

### Flow API

```cpp
UiSize sizes[3] = {{40, 20}, {60, 20}, {40, 20}};
UiRect out[3];

flowRow(area, sizes, out, 3, 10, Center, Center);
flowColumn(area, sizes, out, 3, 8, Center, Center);
```

Для распределения доступны:

- `Start`
- `Center`
- `End`
- `layout::SpaceBetween`
- `layout::SpaceEvenly`

Любой `UiRect` можно использовать как лёгкий контейнер: у `drawText()`, `drawRect()`, `drawCircle()`, `drawEllipse()`, `drawArc()`, `drawTriangle()`, `drawLine()` и `drawSquircleRect()` есть `.in(rect)`, после чего `pos(...)` и локальные координаты считаются уже внутри этой области.

В `pos(...)` для координаты `center` можно быстро поставить объект по центру соответствующей оси. Остальные значения остаются обычными координатами.

Практический паттерн:

```cpp
UiBox page = ui.box().inset(10);
UiRect row = page.top(40, 8);

UiFlowRow<3> flow(row, 10, Start, Center);
UiRect &a = flow.next(40, 20);
UiRect &b = flow.next(60, 20);
UiRect &c = flow.next(40, 20);
flow.finish();

ui.drawRect().in(a).size(40, 20).fill(ui.rgb(0, 120, 255));
ui.drawText().in(b).pos(center, center).text("Hello").align(Center);
ui.drawTriangle().in(c).pos(center, center).size(20, 14).direction(Up);
```

### Cursor-based API

```cpp
UiFlowRow<3> row(area, 10, layout::SpaceEvenly, Center);

row.next(40, 24);
row.next(60, 24);
row.next(40, 24);
row.finish();
```

Аналогично работает `UiFlowColumn<N>`.

Как этим пользоваться правильно:

- `next(w, h)` резервирует следующий slot
- после всех `next(...)` нужно вызвать `finish()`
- итоговые прямоугольники потом берутся через `row[i]` или `column[i]`

Для позиционирования и выравнивания часто используются короткие шорткаты:

- `center` для автоматического центрирования по оси
- `Left`, `Center`, `Right`
- `Top`, `Bottom`

## 8. Текст, шрифты и иконки

### Встроенные шрифты

Текущий шрифт настраивается отдельными методами:

```cpp
ui.setFont(WixMadeForDisplay);   // выбирает семейство шрифта
ui.setFontSize(18);              // задаёт текущий размер в пикселях
```

В библиотеке сейчас есть два встроенных семейства:

- `WixMadeForDisplay`
- `KronaOne`

Для веса можно передавать либо число, либо готовый токен:

```cpp
ui.setFontWeight(450);        // обычно это диапазон `100..900`
ui.setFontWeight(Semibold);
```

- `Thin`
- `Light`
- `Regular`
- `Medium`
- `Semibold`
- `Bold`
- `Black`

Текущее состояние тоже можно читать:

```cpp
ui.fontId();      // текущий FontId
ui.fontSize();    // текущий размер шрифта
ui.fontWeight();  // текущая толщина шрифта
```

### Текстовые стили

```cpp
ui.setTextStyle(H1);
```

`setTextStyle(...)` быстро выставляет готовый пресет под тип текста.

Доступные стили:

- `H1` - крупный заголовок
- `H2` - подзаголовок или вторичный заголовок
- `Body` - основной текст интерфейса
- `Caption` - мелкие подписи и пояснения

### Обычный текст

```cpp
ui.drawText()
    .pos(center, 32)                   // `center` работает и по X, и по Y
    .font(WixMadeForDisplay, 18)       // конкретный шрифт, размер и насыщенность
    .weight(Semibold)                  // вес текста
    .text("Hello")                     // сама строка
    .color(ui.rgb(255, 255, 255))      // цвет текста
    .bgColor(ui.rgb(0, 0, 0))          // фон под текстом
    .align(Center);                    // горизонтальный якорь текста
```

`drawText()` рисует строку сразу в текущий кадр.

Если текст обновляется на одном и том же месте, используйте `updateText()`:

```cpp
ui.updateText()
    .pos(center, 32)
    .text("Updated")
    .color(ui.rgb(255, 255, 255))
    .align(Center);
```

- `drawText()` рисует текст как есть
- `updateText()` сначала очищает прошлую область и потом рисует новое значение на том же месте
- `align(...)` отвечает только за горизонтальный якорь строки, когда `x` задан числом
- `in(rect)` делает `rect` локальным контейнером для текста
- `pos(center, center)` центрирует строку как объект по обеим осям

### Текстовый блок с переносом слов

```cpp
ui.drawTextBox()
    .pos(24, 128)                               // левый верхний угол области
    .size(192, 84)                              // ширина и высота области
    .text("This box wraps words automatically and clips everything outside.")
    .color(ui.rgb(220, 240, 240))
    .bgColor(ui.rgb(0, 46, 46))
    .align(Left);                               // выравнивание каждой строки внутри области
```

`drawTextBox()`:

- переносит слова автоматически по ширине области
- рисует текст только внутри заданного прямоугольника
- поддерживает `.in(rect)`, если область уже получена из layout
- по умолчанию сам ставит нормальный межстрочный интервал
- если нужен свой интервал, его можно переопределить через `.lineGap(...)`
- `.align(Left / Center / Right)` задаёт выравнивание строк внутри области

### Бегущая строка и многоточие

```cpp
ui.drawTextMarquee()
    .pos(20, 80)                                  // точка привязки строки
    .width(140)                                   // ширина области, внутри которой идёт прокрутка
    .font(WixMadeForDisplay, 18)                  // конкретный шрифт и его размер
    .weight(Semibold)                             // насыщенность начертания
    .text("Very long text that does not fit")     // сама строка
    .color(ui.rgb(255, 255, 255))                 // цвет текста
    .speed(30)                                    // скорость движения в пикселях в секунду
    .holdStart(700)                               // пауза перед началом движения
    .phaseStart(0)                                // стартовая фаза, если нужна синхронизация
    .align(Left);                                 // выравнивание строки внутри заданной ширины
```

`drawTextMarquee()` нужен для длинной строки, которая должна прокручиваться внутри ограниченной ширины.

```cpp
ui.drawTextEllipsized()
    .pos(20, 110)                                 // точка привязки строки
    .width(140)                                   // ширина области, в которую текст должен уместиться
    .font(WixMadeForDisplay, 18)                  // конкретный шрифт и его размер
    .weight(Semibold)                             // насыщенность начертания
    .text("Very long text that does not fit")     // сама строка
    .color(ui.rgb(255, 255, 255));                // цвет текста
```

`drawTextEllipsized()` обрезает строку по `width(...)` и добавляет многоточие

### Иконки

#### Обычные иконки берутся из набора `IconId`

```cpp
ui.drawIcon()
    .pos(20, 20)                      // позиция иконки
    .size(18)                         // итоговый размер в пикселях
    .icon(warning)                    // конкретный `IconId`
    .color(ui.rgb(255, 255, 255))     // основной цвет слоя
    .bgColor(ui.rgb(0, 0, 0));        // фон под иконкой
```

Отдельного `updateIcon()` нет. 

Если иконка многослойная, слои можно рисовать отдельно разными цветами:

```cpp
ui.drawIcon()
    .pos(200, 10)
    .size(18)
    .icon(battery_l0)
    .color(ui.rgb(255, 255, 255));

ui.drawIcon()
    .pos(200, 10)
    .size(18)
    .icon(battery_l1)
    .color(ui.rgb(0, 200, 120));
```

Для animated icons используются отдельные runtime-вызовы.

Обычная отрисовка:

```cpp
ui.drawAnimIcon()
    .pos(92, 120)
    .size(56)
    .icon(setting_anim)
    .color(ui.rgb(235, 235, 235));
```

`drawAnimIcon()` рисует анимированную иконку как есть

Локальное обновление поверх известного фона:

```cpp
ui.updateAnimIcon()
    .pos(92, 120)
    .size(56)
    .icon(setting_anim)
    .color(ui.rgb(235, 235, 235))
    .bgColor(ui.rgb(10, 10, 10));
```

`updateAnimIcon()` сначала очищает область через `bgColor`, потом рисует новый кадр

#### Создание иконок из `sources`

Чтобы добавить свою иконку:

1. положить source-файл в `Tools/Icons/Sources/`
2. запустить `python Tools/Prebuild.py --icons` — генератор обновит готовые файлы в `PipKit/Graphics/Text/Icons/`
3. использовать иконку по имени файла

Пример:

- файл `Tools/Icons/Sources/checkmark.svg`
- в коде: `.icon(checkmark)`

Что важно:

- генератор читает и `.svg`, и `.json` рекурсивно
- файлы могут лежать как прямо в корне `sources`, так и в любых подпапках
- имя для C++ генерируется из относительного пути, так что вложенные папки тоже поддерживаются

Что появится в коде:

- для обычной однослойной иконки из `name.svg` появляется alias `name`
- для многослойной иконки появляются alias вида `name_l0`, `name_l1`, `name_l2`
- дополнительно экспортируются и enum-константы `IconName`, `IconNameL0`, `IconNameL1` и т.д.
- для анимированной иконки из `name.json` появляется alias `name_anim`

Если в имени файла есть `-`, пробелы или другие неподходящие символы, генератор сам приводит имя к валидному C++-идентификатору через `_`.

- `.svg` становится обычной иконкой.
- `.json` становится анимированной иконкой.

---

## 9. Фигуры

Что важно:

- `fill(color565)` — задаёт заливку; если не вызывать, фигура остаётся без заливки
- `border(widthPx, color565)` — задаёт контур; если не вызывать, контура не будет
- `fill(...)` и `border(...)` можно использовать вместе или по отдельности

### Линия

```cpp
ui.drawLine()
    .from(20, 20)                      // начало линии
    .to(140, 60)                       // конец линии
    .thickness(2)                      // толщина линии; по умолчанию `1`
    .color(ui.rgb(255, 255, 255))      // цвет линии
```

### Прямоугольник

```cpp
ui.drawRect()
    .pos(20, 40)                          // левый верхний угол прямоугольника
    .size(100, 40)                        // ширина и высота
    .radius(10)                           // один радиус для всех углов
    // .radius(10, 14, 18, 22)            // или отдельные радиусы: tl, tr, br, bl
    .fill(ui.rgb(0, 120, 255))            // цвет заливки
    .border(1, ui.rgb(255, 255, 255))     // толщина и цвет контура
```

### Круг

```cpp
ui.drawCircle()
    .pos(50, 50)                          // центр круга
    .radius(18)                           // радиус
    .fill(ui.rgb(0, 87, 250))             // цвет заливки
    .border(1, ui.rgb(255, 255, 255))     // толщина и цвет контура
```

### Эллипс

```cpp
ui.drawEllipse()
    .pos(120, 50)                         // центр эллипса
    .radiusX(28)                          // горизонтальная полуось
    .radiusY(16)                          // вертикальная полуось
    .fill(ui.rgb(255, 0, 72))             // цвет заливки
    .border(1, ui.rgb(255, 255, 255))     // толщина и цвет контура
```

### Треугольник

```cpp
ui.drawTriangle()
    .pos(70, 100)                          // позиция фигуры
    .size(60, 40)                          // готовый isosceles preset
    .direction(Up)                         // Up / Right / Down / Left
    .radius(8)                             // опционально: скругление углов
    .fill(ui.rgb(0, 200, 120))             // цвет заливки
    .border(1, ui.rgb(255, 255, 255))      // толщина и цвет контура
```

Для произвольной формы точки задаются локально, а `pos(...)` только переносит готовую фигуру:

```cpp
ui.drawTriangle()
    .pos(140, 140)
    .vertices(-30, 12, 30, 12, 0, -26)
    .fill(ui.rgb(255, 128, 0))
    .border(1, ui.rgb(255, 255, 255))
```

Что значат числа в `.vertices(...)`:

- формат: `.vertices(x0, y0, x1, y1, x2, y2)`
- это 3 локальные вершины относительно `pos(...)`
- `0, 0` это локальный origin фигуры
- отрицательные значения уходят влево/вверх, положительные вправо/вниз

Пример:

```cpp
ui.drawTriangle()
    .pos(140, 140)
    .vertices(-30, 12, 30, 12, 0, -26);   // основание внизу, вершина сверху
```

### Дуга

```cpp
ui.drawArc()
    .pos(100, 80)                     // центр дуги
    .radius(28)                       // внешний радиус
    .thickness(6)                     // толщина; по умолчанию 1
    .start(-90.0f)                    // начальный угол в градусах
    .end(90.0f)                       // конечный угол в градусах
    .color(ui.rgb(80, 255, 120))      // цвет дуги
```
У дуги концы всегда скруглённые, а диапазон `0..360` рисует полный круг.

### Сквиркль

```cpp
ui.drawSquircleRect()
    .pos(54, 134)                         // левый верхний угол области
    .size(52, 52)                         // ширина и высота
    .radius(26)                           // один радиус для всех углов
    // .radius(18, 22, 26, 30)            // или отдельные радиусы: tl, tr, br, bl
    .fill(ui.rgb(255, 128, 0))            // цвет заливки
    .border(1, ui.rgb(255, 255, 255))     // толщина и цвет контура
```

## 10. Градиенты

У всех градиентов `pos(...)` и `size(...)` задают прямоугольную область рисования.

### Вертикальный

```cpp
ui.gradientVertical()
    .pos(20, 20)
    .size(120, 40)
    .TColor(ui.rgb(255, 0, 72))
    .BColor(ui.rgb(0, 87, 250))
```

- цвет плавно меняется сверху вниз

### Горизонтальный

```cpp
ui.gradientHorizontal()
    .pos(20, 70)
    .size(120, 40)
    .LColor(ui.rgb(255, 128, 0))
    .RColor(ui.rgb(80, 255, 120))
```

- цвет плавно меняется слева направо

### Диагональный

```cpp
ui.gradientDiagonal()
    .pos(20, 170)
    .size(120, 40)
    .TLColor(ui.rgb(255, 255, 255))
    .BRColor(ui.rgb(30, 30, 30))
```

- плавный переход по диагонали от верхнего левого к нижнему правому углу

### 4 угла

```cpp
ui.gradientCorners()
    .pos(20, 120)
    .size(120, 40)
    .TLColor(ui.rgb(255, 0, 72))
    .TRColor(ui.rgb(0, 87, 250))
    .BLColor(ui.rgb(80, 255, 120))
    .BRColor(ui.rgb(255, 128, 0))
```

- каждая вершина прямоугольника получает свой цвет, внутри идёт двунаправленная интерполяция между четырьмя углами

### Радиальный

```cpp
ui.gradientRadial()
    .pos(20, 220)
    .size(120, 60)
    .center(80, 250)
    .radius(40)
    .innerColor(ui.rgb(255, 255, 255))
    .outerColor(ui.rgb(0, 87, 250))
```

- `center(...)` задаёт центр градиента в координатах экрана
- `radius(...)` задаёт радиус перехода
- `innerColor(...)` и `outerColor(...)` задают цвета в центре и на периферии

## 11. Эффекты

### Blur

```cpp
ui.drawBlur()
    .pos(0, 180)                  // левый верхний угол blur-области
    .size(240, 40)                // ширина и высота области
    .radius(10)                   // сила blur; чем больше, тем мягче и тяжелее эффект
    .direction(TopDown)           // если указать, material пойдёт по этому направлению
    .material(160, -1)            // сила material и его цвет; -1 = цвет фона библиотеки
```

Для обновления части экрана:

```cpp
ui.updateBlur()
    .pos(0, 180)                  // та же область, которую нужно перерисовать
    .size(240, 40)                // тот же размер blur-региона
    .radius(10)                   // тот же blur-радиус
    .direction(TopDown)           // то же направление материала
    .material(160, -1)            // те же параметры material
```
`updateBlur()` нужен для in-place перерисовки той же blur-области без полной перерисовки экрана.

`direction(...)` поддерживает:

- `TopDown` - материал и его усиление идут сверху вниз
- `BottomUp` - материал и его усиление идут снизу вверх
- `LeftRight` - материал и его усиление идут слева направо
- `RightLeft` - материал и его усиление идут справа налево

`material(strength, color)` управляет только верхним tinted-слоем поверх blur:

- чем больше `strength`, тем заметнее tinted-слой поверх blur
- `color = -1` - взять текущий цвет фона библиотеки

То есть blur остаётся тем же, а меняется только то, как поверх него распределяется tinted-слой.

### Glow

Круг:

```cpp
ui.drawGlowCircle()
    .pos(60, 90)                          // центр круга
    .radius(18)                           // радиус фигуры
    .fillColor(ui.rgb(255, 255, 255))     // цвет самой фигуры
    .glowColor(ui.rgb(0, 120, 255))       // цвет свечения вокруг
    .glowSize(16)                         // толщина зоны свечения
    .glowStrength(220)                    // интенсивность свечения
    .anim(Pulse)                          // тип анимации свечения
    .pulseMs(1200)                        // период пульсации в миллисекундах
```

Для in-place обновления есть `updateGlowCircle()`.
Если glow нужно обновлять на месте без грязных хвостов, добавь `bgColor(...)` с цветом фона под фигурой.

`anim(...)` поддерживает:

- `None` - свечение статичное, без анимации
- `Pulse` - свечение плавно пульсирует по силе

---

## 12. Экраны и цикл

### Регистрация экранов

Экраны регистрируются через макрос `SCREEN(name, order)`:

```cpp
SCREEN(ScreenHome, 0)
{
    ui.clear(ui.rgb(0, 0, 0));
}

SCREEN(ScreenSettings, 1)
{
    ui.clear(ui.rgb(8, 8, 8));
}
```

Что создаёт макрос:

- callback-функцию экрана;
- числовой id экрана;
- автоматическую регистрацию экрана в таблице GUI.

Что важно:

- `name` становится константой id, её потом можно передавать в `setScreen(...)`, `updateList(...)`, `updateTile(...)` и другие API
- `order` задаёт порядок регистрации экрана
- `order` должен быть уникальным для каждого экрана
- обычно первый экран делают с `order = 0`

После этого экран можно активировать:

```cpp
ui.setScreen(ScreenHome);
```

### Основной цикл

`ui.loop()` рисует кадр и обслуживает анимации, оверлеи, Wi-Fi и OTA. Он не блокирует, поэтому цикл приложения должен время от времени отдавать управление планировщику:

```cpp
extern "C" void app_main()
{
    ui.begin();
    ui.setScreen(ScreenHome);

    while (true)
    {
        ui.loop();
        vTaskDelay(1);
    }
}
```

С двумя кнопками `Button` (Next/Prev) ввод обрабатывается тем же вызовом:

```cpp
Button next(40);
Button prev(18);

next.begin();
prev.begin();

while (true)
{
    ui.loopWithInput(next, prev);
    vTaskDelay(1);
}
```

Третья кнопка (Select) передаётся так же: `ui.loopWithInput(next, prev, select)`.

`loopWithInput(...)` обновляет объекты `Button`, собирает `InputState`, диспатчит события в built-in overlay/navigation handlers и затем вызывает `ui.loop()`.
`loopWithPolledInput()` делает то же самое, но использует последний `pollInput(...)`.

Экран сам явно выбирает, как трактовать кнопки:

```cpp
(void)ui.listNav();            // привязать built-in list-controller к текущему экрану
(void)ui.tileNav();            // привязать built-in tile-controller к текущему экрану
ui.nav().handler(myHandler);   // привязать свой event-handler
ui.nav().clear();              // снять handler с текущего экрана
```

Сигнатура custom handler:

```cpp
bool myHandler(GUI &ui, const NavEvent &event, void *userData)
{
    return false;
}
```

- вернуть `true` значит "событие обработано"
- вернуть `false` значит "этот handler событие не использовал"
- `userData` передаётся через `ui.nav().handler(myHandler, userData)`

Если `loopWithInput(...)` не используется, вызывайте `btn.update()` сами в начале каждой итерации цикла.
После этого `wasPressed()` и `isDown()` читают уже обновлённое состояние кнопки.

Если нужен готовый snapshot ввода для собственного state-machine:

```cpp
InputState input = ui.pollInput(Next, Prev);
```

или (если есть кнопка выбора):

```cpp
InputState input = ui.pollInput(Next, Prev, Select);
```

`pollInput(...)` сам обновляет кнопки и возвращает готовый снимок их состояния на текущий тик.

Поля `InputState`:

- `nextDown` - кнопка `Next` сейчас удерживается
- `prevDown` - кнопка `Prev` сейчас удерживается
- `nextPressed` - кнопка `Next` была нажата именно в этом тике
- `prevPressed` - кнопка `Prev` была нажата именно в этом тике
- `selectDown` - кнопка `Select` сейчас удерживается (если включен 3-button режим)
- `selectPressed` - кнопка `Select` была нажата именно в этом тике (если включен 3-button режим)
- `comboDown` - обе кнопки сейчас зажаты одновременно
- `hasSelect` - true, если `pollInput/loopWithInput` вызваны в 3-button режиме

Разница простая:

- `Down` - состояние удержания
- `Pressed` - одноразовое событие нажатия

#### NavEvent и готовые handlers

`NavEvent` содержит уже нормализованное событие навигации:

```cpp
event.screenId;     // экран, для которого идёт dispatch
event.button;       // Next / Prev / Select / Combo
event.code;         // Pressed / LongPressed / Repeat / Released
event.nowMs;        // timestamp события
event.heldMs;       // сколько удерживалась кнопка
event.longPress;    // был ли уже long-press для этого release
event.nextDown;
event.prevDown;
event.selectDown;
event.comboDown;
event.hasSelect;
```

Коды событий:

- `Pressed` - первое нажатие кнопки
- `LongPressed` - момент, когда удержание перешло порог long-press
- `Repeat` - повторные тики после long-press
- `Released` - отпускание кнопки

Встроенные handlers:

- `ui.listNav()`:
  - `Next Released` - следующий пункт
  - `Prev Released` - предыдущий пункт
  - `Prev LongPressed` - `backScreen()`
  - `Select Released` в 3-button режиме - открыть `targetScreen`
  - `Next LongPressed` в 2-button режиме - открыть `targetScreen`
  - `Combo Released` - открыть `targetScreen`
- `ui.tileNav()`:
  - та же семантика, что и у `listNav()`, но для tile-menu

Что библиотека продолжает обрабатывать вне screen-nav handler:

- **Скриншоты (built-in shortcut):** удержание `Next + Prev` при включённых screenshots
- **Popup menu:** использует свой built-in handler поверх того же input pipeline
- **Notification overlay:** использует свой built-in handler
- **Error overlay:** использует свой built-in handler
- **Slider / graph-specific helpers:** читают последний `InputState`, если сам виджет это делает

### Управление экранами

Эти методы управляют активным экраном и переходами между экранами.

```cpp
ui.setScreen(ScreenHome);      // сразу переключает на указанный экран
ui.currentScreen();            // возвращает id текущего активного экрана
ui.nextScreen();               // переходит на следующий экран по порядку регистрации
ui.prevScreen();               // переходит на предыдущий экран по порядку регистрации (циклически)
ui.backScreen();               // возвращает назад по navigation-history
ui.screenTransitionActive();   // показывает, что переход между экранами сейчас ещё идёт
```

Что важно:

- библиотека сама ведёт history переходов между экранами (для `backScreen()`)
- если экран меняется через `setScreen(...)`, текущий экран добавляется в history автоматически

### Принудительная перерисовка

```cpp
ui.requestRedraw();
```

Нужно, когда данные экрана изменились вне обычного render-flow, и вы хотите гарантированно перерисовать следующий кадр.

### Анимация переходов

```cpp
ui.setScreenAnim(SlideX, 250);
```

`setScreenAnim(mode, durationMs)` задаёт стиль и длительность перехода между экранами.

Доступные режимы:

- `None` - переход без анимации
- `SlideX` - горизонтальный слайд
- `SlideY` - вертикальный слайд

---

## 13. Статус-бар

### Конфигурация

| Опция | Описание |
|---|---|
| `PIPKIT_STATUS_BAR` | Код статус-бара; выключенный - публичные методы ничего не делают |
| `PIPKIT_DEBUG_METRICS` | FPS, время кадра и память в статус-баре |

См. [Конфигурация](#2-конфигурация-kconfig).

### Включение

```cpp
ui.configStatusBar()
    .height(18)
    .pos(Top)
    .style(Blur);
```

Позиции:

- `Top`
- `Bottom`

Стили:

- `Solid` — обычная непрозрачная полоса; layout резервирует под неё высоту
- `Blur` — блюр-полоса поверх контента; layout не должен откусывать под неё safe area

### Текст

```cpp
ui.setStatusBarText()
    .left("PipKit")
    .center("12:34")
    .right("Wi-Fi");
```

### Батарея

```cpp
ui.setStatusBarBattery(87, Numeric);
ui.setStatusBarBattery(100, Bar);
ui.setStatusBarBattery(-1, Hidden);
```

`BatteryStyle`:

- `Hidden`
- `Numeric`
- `Bar`
- `WarningBar`
- `ErrorBar`

### Кастомная дорисовка

```cpp
void statusBarCustom(GUI &ui, int16_t x, int16_t y, int16_t w, int16_t h)
{
    ui.drawLine()
        .from(x, y + h - 1)
        .to(x + w, y + h - 1)
        .color(ui.rgb(70, 70, 70))
        .draw();
}

ui.setStatusBarCustom(statusBarCustom);
```

Вспомогательные методы:

```cpp
int16_t h = ui.statusBarHeight();
ui.updateStatusBar();
ui.renderStatusBar();
```

Что важно:

- `statusBarHeight()` возвращает ненулевую высоту только для `Solid`
- при `Blur` helper возвращает `0`, потому что layout не должен резервировать fixed-height safe area под blur-панель

### Иконки слотов

Можно повесить отдельную иконку в левый, центральный или правый слот статус-бара:

```cpp
ui.setStatusBarIcon()
    .side(Left)
    .icon(warning);

ui.setStatusBarIcon()
    .side(Center)
    .icon(error)
    .color(ui.rgb(255, 80, 80))
    .size(16);

ui.setStatusBarIcon()
    .side(Right)
    .icon(warning)
    .color(ui.rgb(255, 220, 120))
    .size(14);
```

Параметры:

- первый аргумент - слот: `Left`, `Center` или `Right`
- второй аргумент - `IconId`
- `color` необязателен; если не задан, берётся foreground-цвет статус-бара
- `sizePx` необязателен; если `0`, размер подбирается автоматически от высоты панели

Удаление иконки:

```cpp
ui.clearStatusBarIcon(Left);
ui.clearStatusBarIcon(Center);
ui.clearStatusBarIcon(Right);
```

Поведение:

- иконки появляются и исчезают с короткой fade-анимацией
- левая иконка живёт в одном block-е с левым текстом
- центральная иконка центрируется вместе с центральным текстом как одна группа
- правая иконка живёт в правом block-е вместе с правым текстом

---

## 14. Виджеты

### Scroll dots

```cpp
ui.drawScrollDots()
    .pos(center, 220)
    .count(5)
    .activeIndex(2)
    .activeColor(ui.rgb(0, 87, 250))
    .inactiveColor(ui.rgb(60, 60, 60)) 
    .radius(3)
    .spacing(14);
```

Есть и `updateScrollDots()` с теми же параметрами.

Что задают параметры:

- `count(...)` - общее число страниц/точек
- `activeIndex(...)` - текущая активная страница
- `radius(...)` - базовый радиус точки
- `spacing(...)` - шаг между центрами соседних точек

Поведение:

- при `count > 7` включается оконный режим: показывается компактное окно точек с taper по краям

### Buttons

Обычная отрисовка:

```cpp
ui.drawButton()
    .label("Save")                       // текст внутри кнопки
    .pos(center, 180)                    // центр по X, координата Y
    .size(120, 40)                       // ширина и высота кнопки
    .baseColor(ui.rgb(0, 120, 255))      // основной цвет кнопки
    .radius(10);                         // радиус
```

Обновление с состоянием кнопки:

```cpp
ui.updateButton()
    .label("Save")                       // текст внутри кнопки
    .pos(center, 180)                    // центр по X, координата Y
    .size(120, 40)                       // ширина и высота кнопки
    .baseColor(ui.rgb(0, 120, 255))      // основной цвет кнопки
    .radius(10)                          // радиус
    .icon(warning)                       // иконка внутри кнопки
    .mode(true, false)                   // enabled, loading
    .down(isDown)                        // текущее физическое нажатие для press-анимации
;
```

Кнопка с прогрессом:

```cpp
ui.updateButton()
    .label("Updating 56%")               // текст внутри кнопки
    .pos(center, 180)                    // центр по X, координата Y
    .size(170, 38)                       // ширина и высота кнопки
    .baseColor(ui.rgb(24, 24, 24))       // базовый цвет корпуса кнопки
    .fillColor(ui.rgb(0, 120, 255))      // цвет progress-заливки
    .value(56)                           // значение встроенного progress: 0..100
    .radius(12)                          // радиус
    .icon(battery_l1);                   // иконка внутри кнопки
```

`drawButton()` и `updateButton()` используют один и тот же API. Для обычных статичных экранов достаточно `drawButton()`. Для анимируемой или интерактивной кнопки используй `updateButton()`.

Если заданы и текст, и иконка - иконка рисуется слева от текста как единый центрированный блок. Если текст пустой, иконка рисуется по центру кнопки.
Если задан `value(...)`, кнопка рисует встроенный progress-fill под текстом и иконкой. `loading` и `progress` одновременно не используются: progress-режим приоритетнее.

### Toggle switch

Снаружи нужен только обычный `bool`:

```cpp
bool wifiEnabled = false;
bool changed = false;
```

Отрисовка:

```cpp
ui.updateToggleSwitch()
    .pos(center, 140)
    .size(78, 36)
    .value(wifiEnabled)                   // текущий bool; библиотека сама обновит его при нажатии
    .pressed(btn.wasPressed())            // событие нажатия этого кадра
    .changed(changed)                     // сюда вернется true, если значение переключилось
    .enabled(!wifiBusy)                   // можно временно отключить ввод, пока идет внешняя операция
    .activeColor(ui.rgb(21, 180, 110))    // цвет включенного track
    .inactiveColor(ui.rgb(46, 46, 46))    // цвет выключенного track
    .knobColor(0xFFFF);                   // цвет бегунка
```

`drawToggleSwitch()` и `updateToggleSwitch()` используют один и тот же fluent API. Разница только в режиме вывода:

- `drawToggleSwitch()` - обычная отрисовка
- `updateToggleSwitch()` - локальный dirty-update

Если хочется просто показать состояние без ввода, можно не передавать `pressed(...)` и `changed(...)`:

```cpp
ui.drawToggleSwitch()
    .pos(center, 140)
    .size(78, 36)
    .value(wifiEnabled)
    .activeColor(ui.rgb(21, 180, 110));
```

### Slider

Слайдер подходит для настроек вроде громкости, яркости и подобных значений.

```cpp
ui.updateSlider()
    .pos(center, 114)                     // центр по X, координата Y
    .size(186, 24)                        // ширина и высота трека
    .bind(value)                          // привязка переменной; библиотека обновляет ее сама
    .activeColor(ui.rgb(0, 87, 250))      // цвет заполненной части
    .inactiveColor(ui.rgb(36, 36, 36))    // цвет неактивной части трека
    // .enabled(false)                    // опционально: показать slider без реакции на ввод
    .thumbColor(0xFFFF);                  // цвет бегунка
```

`drawSlider()` и `updateSlider()` используют один и тот же fluent API. Для интерактивного сценария нужен `updateSlider()`.
Ввод `Next/Prev` slider берет сам из последнего `pollInput(...)`.

Поведение:

- удержание кнопки сначала двигает значение обычным шагом, потом ускоряет и частоту, и величину шага;
- по умолчанию бегунок белый, трек темнее активной части.

### Прогресс

```cpp
ui.drawProgress()
    .pos(20, 220)                        // левый верхний угол
    .size(180, 16)                       // ширина и высота
    .value(65)                           // значение progress: 0..100
    .baseColor(ui.rgb(30, 30, 30))       // цвет пустой части
    .fillColor(ui.rgb(0, 120, 255))      // цвет заполненной части
    .radius(8)                           // скругление краев
    .anim(Shimmer);                      // тип анимации progress
```

Для локального обновления без полной перерисовки есть `updateProgress()`:

```cpp
ui.updateProgress()
    .pos(20, 220)                        // та же область, которую нужно обновить
    .size(180, 16)                       // тот же размер
    .value(65)                           // новое значение: 0..100
    .baseColor(ui.rgb(30, 30, 30))       // цвет пустой части
    .fillColor(ui.rgb(0, 120, 255))      // цвет заполненной части
    .radius(8)                           // скругление краев
    .anim(Shimmer);                      // тип анимации progress
```

Текст у линейного прогресса задаётся прямо на самом progress:

```cpp
ui.drawProgress()
    .pos(20, 246)                            // левый верхний угол
    .size(180, 14)                           // ширина и высота
    .value(65)                               // значение progress: 0..100
    .baseColor(ui.rgb(20, 20, 20))           // цвет пустой части
    .fillColor(ui.rgb(0, 120, 255))          // цвет заполненной части
    .label("Downloading", Left)              // текст и его выравнивание
    .labelColor(ui.rgb(255, 255, 255))       // цвет label
    .percent(Right)                          // показать текущее значение как процент и задать выравнивание
    .percentColor(ui.rgb(200, 200, 200));    // цвет процента
```
Текст поддерживается только у линейного progress; у `drawCircleProgress()` его нет.

Для `label(...)` и `percent(...)` доступны:

- `Left` - прижать текст к левому краю progress
- `Center` - выровнять текст по центру progress
- `Right` - прижать текст к правому краю progress

`anim(...)` у progress поддерживает:

- `None` - progress статичный, без анимации
- `Shimmer` - по заполненной части идет мягкий движущийся блик

### Круговой прогресс

```cpp
ui.drawCircleProgress()
    .pos(center, 140)                    // центр кольца
    .radius(34)                          // внешний радиус
    .thickness(8)                        // толщина кольца
    .value(72)                           // значение progress: 0..100
    .baseColor(ui.rgb(30, 30, 30))       // цвет пустой части
    .fillColor(ui.rgb(0, 120, 255))      // цвет заполненной части
    .anim(None);                         // тип анимации progress
```

Локальное обновление:

```cpp
ui.updateCircleProgress()
    .pos(center, 140)                    // тот же центр
    .radius(34)                          // тот же внешний радиус
    .thickness(8)                        // та же толщина кольца
    .value(72)                           // новое значение: 0..100
    .baseColor(ui.rgb(30, 30, 30))       // цвет пустой части
    .fillColor(ui.rgb(0, 120, 255))      // цвет заполненной части
    .anim(None);                         // тип анимации progress
```

### Drum roll

Горизонтальный:

```cpp
ui.drawDrumRoll()
    .pos(20, 60)                            // левый верхний угол
    .size(200, 40)                          // ширина и высота области
    .options(16, "Low", "Medium", "High")   // шрифт и список опций; количество считается автоматически
    .selected(1)                            // текущий выбранный индекс
    .fgColor(ui.rgb(255, 255, 255))         // цвет текста
    .bgColor(ui.rgb(0, 0, 0));              // цвет фона
```

Вертикальный:

```cpp
ui.drawDrumRoll()
    .pos(220, 100)                          // левый верхний угол
    .size(70, 90)                           // ширина и высота области
    .options(16, "Low", "Medium", "High")   // шрифт и список опций; количество считается автоматически
    .selected(1)                            // текущий выбранный индекс
    .fgColor(ui.rgb(255, 255, 255))         // цвет текста
    .bgColor(ui.rgb(0, 0, 0))               // цвет фона
    .vertical();                            // включить вертикальный режим
```

---

## 15. Списки и плитки

### Списочное меню

Прямо в `SCREEN(...)`:

```cpp
SCREEN(ScreenMainMenu, 1)
{
    ui.clear(0x0000);

    ui.updateList()
    .items(
        listItem("Settings", "Device configuration", ScreenSettings),
        listItem("About",    "Firmware info",        ScreenAbout),
        listItem("Restart",  "Reboot device",        ScreenRestart))
        .inactive(ui.rgb(12, 12, 12))      // цвет обычной карточки
        .active(ui.rgb(0, 120, 255))       // цвет активной карточки
        // .checked(1)                        // опционально: справа рисовать галочку у этого пункта
        .radius(8)                         // радиус карточек
        .cardSize(0, 0)                    // 0,0 = размер подберётся автоматически
        .mode(Cards);                      // режим списка
}
```

Режимы списка:

- `Cards`
- `Plain`

Поведение:

- короткое отпускание `NEXT` переключает пункт вперёд;
- короткое отпускание `PREV` переключает пункт назад;
- **2-button режим:** удержание `NEXT` открывает `targetScreen` выбранного пункта;
- **3-button режим:** короткое нажатие `SELECT` открывает `targetScreen` выбранного пункта;
- удержание `PREV` возвращает на предыдущий экран из navigation-history.

### Плиточное меню

Прямо в `SCREEN(...)`:

```cpp
SCREEN(ScreenTiles, 2)
{
    ui.updateTile()
    .items(
        tileItem("Main",     "Главный экран", ScreenHome),
        tileItem("Settings", "Настройки",     ScreenSettings),
        tileItem("Info",     "Инфо",          ScreenInfo),
        tileItem("Graph",    "Графики",       ScreenGraph))
        .inactive(ui.rgb(16, 16, 16))     // обычная плитка
        .active(ui.rgb(0, 120, 255))      // активная плитка
        .radius(12)                       // радиус плитки
        .spacing(10)                      // расстояние между плитками
        .columns(2)                       // количество колонок в обычной сетке
        .tileSize(100, 70)                // желаемый размер плитки
        .mode(TextSubtitle);              // контент плитки
}
```

Поведение:

- короткое отпускание `NEXT` переключает плитку вперёд;
- короткое отпускание `PREV` переключает плитку назад;
- **2-button режим:** удержание `NEXT` открывает `targetScreen` выбранной плитки;
- **3-button режим:** короткое нажатие `SELECT` открывает `targetScreen` выбранной плитки;
- удержание `PREV` возвращает на предыдущий экран из navigation-history.

Режимы плитки:

- `TextOnly`
- `TextSubtitle`

### Кастомная раскладка плиток

Если обычной сетки мало, можно задать свою понятную раскладку:

```cpp
ui.updateTile()
    .grid(2, 3)                                      // сетка: 2 колонки, 3 строки
    .tile("Main", "Главный экран", ScreenHome)
    .at(0, 0)                                        // колонка 0, строка 0
    .span(2, 1)                                      // ширина 2 клетки, высота 1 клетка
    .tile("Settings", "Настройки", ScreenSettings)
    .at(0, 1)                                        // колонка 0, строка 1
    .tile("Info", "Инфо", ScreenInfo)
    .at(1, 1)                                        // колонка 1, строка 1
    .tile("Graph", "Графики", ScreenGraph)
    .at(1, 2)                                        // колонка 1, строка 2
```

Что важно:

- `grid(cols, rows)` включает кастомную сетку
- `tile(...)` добавляет очередную плитку
- `at(col, row)` ставит последнюю добавленную плитку в нужную клетку
- `span(cols, rows)` растягивает последнюю добавленную плитку на несколько клеток
- в этом режиме `columns(...)` уже не влияет на раскладку

---

## 16. Графики

### Фон и сетка

```cpp
ui.drawGraphGrid()
    .pos(10, 50)
    .size(220, 120)
    .radius(8)
    .direction(LeftToRight)           // задаёт режим движения и раскладки данных внутри этой graph-area
    .bgColor(ui.rgb(10, 10, 10))      // цвет сетки вычисляется автоматически из bgColor()
    .speed(1.0f);
```

- `drawGraphGrid()` / `updateGraphGrid()` должны использовать тот же `direction(...)`, в котором потом рисуются линии этого графа

Направления:

- `LeftToRight` - новые точки приходят справа, старая история уезжает влево
- `RightToLeft` - новые точки приходят слева, старая история уезжает вправо
- `Oscilloscope` - фиксированное окно по всей ширине графика без rolling-shift; точки раскладываются по видимому буферу как осциллограф

Для локального dirty-redraw доступен тот же fluent через `updateGraphGrid()`:

```cpp
ui.updateGraphGrid()
    .pos(10, 50)
    .size(220, 120)
    .radius(8)
    .direction(LeftToRight)
    .bgColor(ui.rgb(10, 10, 10))
    .speed(1.0f);
```

### Линия графика

```cpp
ui.drawGraphLine()
    .line(0)
    .value(sensorValue)
    .thickness(2)                   // задаёт толщину линии графика; по умолчанию `1`
    .color(ui.rgb(0, 255, 140))
    .range(0, 100);
    .scale(true);                   // вкл/выкл автоматический диапазон по данным для этой graph-area
```

- `drawGraphLine()` добавляет новую точку в уже настроенный график
- `updateGraphLine()` подходит для in-place обновления, когда графику нужно самому зачистить и перерисовать нужную область

### Пакетная отрисовка готового массива

```cpp
int16_t samples[] = {10, 15, 12, 18, 20, 17};

ui.drawGraphSamples()
    .line(0)
    .samples(samples, 6)
    .thickness(2)
    .color(ui.rgb(0, 255, 140))
    .range(0, 100);
```

- `drawGraphSamples()` рисует переданный массив сразу, не накапливает внутреннюю историю точек. Для streaming-режима с накоплением используйте `drawGraphLine()`
- `updateGraphSamples()` использует тот же API, но подходит для локального in-place обновления

Для `Oscilloscope` эти настройки задаются прямо у сетки:

```cpp
ui.drawGraphGrid()
    .pos(center, center)
    .size(200, 170)
    .direction(Oscilloscope)
    .scope(2000, 100)                  // частота входных samples и длительность окна в мс
    .visible(0);
```

Что важно по lifecycle:

- `drawGraphGrid()` задаёт активную область графика и должен вызываться в screen-callback этого экрана
- buffered-график (`drawGraphLine()`) живёт только пока экран реально рисует граф в текущих кадрах
- если экран перестал вызывать graph API или вы ушли на другой screen, внутренние буферы графа освобождаются
- при возврате граф начинает собирать историю заново

Что важно по режимам:

- `LeftToRight` и `RightToLeft` используют rolling-history
- `Oscilloscope` использует фиксированное окно видимых samples
- если `visible(0)`, окно для `Oscilloscope` вычисляется из `rateHz * timebaseMs`

### Пауза графиков (freeze)

В **3-button режиме**, библиотека поддерживает заморозку графика:

- короткое нажатие `Select` на экране, где рисуется граф, переключает pause/resume **только для графика этого экрана**;
- во время паузы новые значения/массивы для графиков **игнорируются**, а на экране остаётся последний отрисованный кадр графа.

```cpp
bool paused = ui.graphPaused();                 // текущее состояние
bool toggled = ui.GraphPauseToggled();          // одноразовое событие (true один раз после переключения)
```

Важно:

- механизм включён только когда реально есть 3-я кнопка (3-button режим);
---

## 17. Уведомления, toast и ошибки

### Toast

```cpp
ui.showToast()
    .text("Saved")    // основной текст toast; можно оставить пустым, если нужен только значок
    .icon(error)      // необязательная иконка слева
    .pos(top);        // `top` или `down`; по умолчанию используется `down`
```

Позиции toast:

- `top` — появляется сверху
- `down` — появляется снизу

Проверка активности:

```cpp
bool active = ui.toastActive();    // `true`, пока toast еще анимируется или висит на экране
```

Поведение:

- если не заданы и текст, и иконка, toast не показывается
- toast сам показывается, держится на экране и затем скрывается с анимацией

### Notification

```cpp
ui.showNotification()
    .text("Settings", "Changes applied") // заголовок и основной текст карточки
    .button("OK")                        // подпись кнопки подтверждения
    .delay(0)                            // автозакрытие в секундах; `0` значит без таймера
    .type(Normal)                        // semantic-тип уведомления
    .icon(warning);                      // необязательная иконка; без нее библиотека берет visual от `type(...)`
```

Типы уведомления:

- `Normal`
- `Warning`
- `Error`

Управление:

```cpp
bool active = ui.notificationActive();
```

### Popup menu

Самый обычный сценарий:

```cpp
static const char *menuItems[] = {"Edit", "Rename", "Delete"};

auto button = ui.updateButton()
    .label("Open menu")
    .pos(center, 188)
    .size(180, 32)
    .baseColor(ui.rgb(0, 87, 250))
    .radius(10);

ui.showPopupMenu()
    .items(menuItems)                  // обычный массив строк
    .anchor(button)                    // привязка к fluent-компоненту; меню само откроется над ним или под ним
    .width(120)                        // ширина меню; если не задать, библиотека подберет сама
    .selected(0);                      // стартовый выделенный пункт; если не задавать, берется дефолт
```

Результат выбора:

```cpp
if (ui.popupMenuHasResult())                      // говорит, что пользователь уже выбрал пункт
{
    int16_t picked = ui.popupMenuTakeResult();    // возвращает индекс выбранного пункта и сразу сбрасывает флаг результата
}
```

Что важно:

- `.selected(index)` нужен только если хочешь вручную задать стартовый курсор
- `.anchor(component)` берет прямоугольник fluent-компонента и открывает меню по центру над ним или под ним
- если использовать короткий паттерн без `popupMenuHasResult()`, то `popupMenuTakeResult() == -1` значит, что результата пока нет

Выбор пункта:

- **2-button режим:** удержание `NEXT` подтверждает текущий пункт; удержание `PREV` закрывает меню без выбора
- **3-button режим:** короткое нажатие `SELECT` подтверждает текущий пункт; удержание `PREV` закрывает меню без выбора
 
### Ошибки

```cpp
ui.showError()
    .message("Low battery")
    .code("0xLOWBAT")
    .type(Warning)
    .button("OK");

ui.showError()
    .message("LittleFS mount failed")
    .code("0xLFS")
    .type(Error)
    .button("Retry");
```

Управление:

```cpp
ui.nextError();                                                                 // переключает на следующую ошибку
ui.prevError();                                                                 // переключает на предыдущую ошибку
ui.errorActive();                                                               // сообщает, активен ли сейчас error overlay
ui.setErrorButtonDown(btnOk.isDown());                                          // короткий совместимый wrapper для простого сценария с одной кнопкой
ui.setErrorButtonsDown(btnNext.isDown(), btnPrev.isDown(), btnCombo.isDown());  // полный input API для error overlay
```

Поведение:

- если ошибок несколько, первой показывается последняя добавленная
- `Warning` можно закрыть
- `Error` не закрывается пользовательской кнопкой

---

## 18. Скриншоты

### Конфигурация

| Опция | Описание |
|---|---|
| `PIPKIT_SCREENSHOTS` | Система скриншотов целиком |
| `PIPKIT_SCREENSHOT_TARGET` | `Serial port` - поток по консольному порту, `Flash gallery` - запись в хранилище |

Скриншот снимается с полного спрайта экрана, поэтому в tiled-mode он недоступен. Для галереи во flash в ядре должно быть включено хранилище; библиотека сама создаёт `/PipKit/`, `/PipKit/screenshots/` и `/PipKit/thumbnails/`.

### Поток по консольному порту

Скрипт на ПК:

```bash
python Tools/Screenshots/Bin/Capture.py
```

- при запуске без параметров tool покажет меню: port, baud и output directory

Быстрый прямой запуск тоже можно:

```bash
python Tools/Screenshots/Bin/Capture.py --port COM9 --baud 921600
```

### Галерея во flash

В режиме `Flash gallery` сохраняются:

- full screenshot: `/PipKit/screenshots/pscr_00000001.pscr`
- thumbnail: `/PipKit/thumbnails/<WxH>/pscr_00000001.pscr`

Галерея показывает новые сверху.

### Запуск скриншота

```cpp
bool started = ui.startScreenshot();
```

- `startScreenshot()` запускает захват в фоне, интерфейс продолжает работать
- если не хватило памяти на копию кадра, функция вернёт `false`
- то же самое делает удержание `Next + Prev` в течение 300 мс

### Галерея миниатюр

Отрисовка галереи:

```cpp 
ui.drawScreenshot()
    .pos(8, 28)     // x, y области галереи
    .size(224, 284) // w, h области галереи
    .grid(3, 5)     // cols, rows видимой сетки
    .padding(8);    // отступ между ячейками в самой сетке
```

Что делает `drawScreenshot()`:

- рисует галерею сохранённых скриншотов в заданной области
- размер миниатюр и их количество считает сама из `size(...)`, `grid(...)` и `padding(...)`
- если скриншоты идут в консольный порт, галерея будет пустой

Дополнительно:

```cpp
uint8_t count = ui.screenshotCount();
```

---

## 19. Wi-Fi

### Конфигурация

| Опция | Описание |
|---|---|
| `PIPKIT_WIFI` | `ui.loop()` сам обслуживает подключение к Wi-Fi |
| `PIPKIT_WIFI_SSID` / `PIPKIT_WIFI_PASSWORD` | Сеть и пароль |

> **`PIPKIT_WIFI` - не сам Wi-Fi.** Подключение выполняет ядро, поэтому в нём должен быть включён WiFi. OTA работает и при выключенном `PIPKIT_WIFI`: у неё свой путь обслуживания.

### API

```cpp
ui.requestWiFi(true);   // включить или выключить подключение к Wi-Fi
ui.wifiState();         // текущее состояние подключения
ui.wifiConnected();     // true только в Connected
ui.wifiLocalIpV4();     // IPv4 как packed uint32_t
```

---

## 20. OTA

> Для OTA нужна A/B partition table с двумя OTA app-слотами.

### Тулинг (`Tools/Ota/`)

Сгенерировать ключ:

```bash
python Tools/Ota/Key.py
```

Если запустить без параметров, tool покажет меню и даст выбрать путь сохранения числом.

Сделать stable release:

```bash
python Tools/Ota/Release.py
```

Сделать beta release:

```bash
python Tools/Ota/Release.py --beta --interactive
```

Проверка manifest + bin:

```bash
python Tools/Ota/Verify.py
```

При запуске без параметров tool покажет меню: manifest, firmware source и signature check.

### Конфигурация

| Опция | Описание |
|---|---|
| `PIPKIT_OTA` | OTA-подсистема; в ядре должны быть включены WiFi и OTA |
| `PIPKIT_OTA_PROJECT_URL` | Базовый URL проекта, откуда берутся манифесты и прошивки |
| `PIPKIT_OTA_ED25519_PUBKEY_HEX` | Публичный ключ, которым проверяется подпись манифеста и прошивки |
| `PIPKIT_FIRMWARE_TITLE` | Название прошивки в интерфейсе |
| `PIPKIT_FIRMWARE_VERSION` | Текущая версия прошивки в формате `major.minor.patch` |

```ini
CONFIG_PIPKIT_OTA=y
CONFIG_PIPKIT_OTA_PROJECT_URL="https://example.com/fw/PipKit"
CONFIG_PIPKIT_OTA_ED25519_PUBKEY_HEX="..."
CONFIG_PIPKIT_FIRMWARE_VERSION="2.0.0"
```

> **Ключ обязателен.** Без своего публичного ключа (по умолчанию стоят нули) ни одно обновление не пройдёт проверку подписи. Ключ создаёт `Tools/Ota/Key.py`.

### Использование

#### Минимальный сценарий

```cpp
ui.otaConfigure();                    // один раз на старте
ui.otaRequestCheck();                 // запустить проверку обновления

const OtaStatus& st = ui.otaStatus(); // текущее состояние обновления
```

Для обычного сценария этого достаточно: `ui.loop()` сам ведёт проверку и установку обновления.

#### Проверка обновления

```cpp
ui.otaRequestCheck();
ui.otaRequestCheck(NewerOnly);
ui.otaRequestCheck(AllowDowngrade);
```

- `ui.otaRequestCheck()` это обычная проверка
- `NewerOnly` разрешает только обновление вверх
- `AllowDowngrade` разрешает откат на более старую версию
- backend идет по каналам в порядке `stable -> beta`
- если в `stable` ничего подходящего нет, потом проверяется `beta`

#### Установка и отмена

```cpp
ui.otaRequestInstall();   // начать установку уже найденного релиза
ui.otaCancel();           // отменить текущую OTA-операцию
```

#### История stable-версий

```cpp
ui.otaRequestStableList();                    // запросить список stable-версий
bool ready = ui.otaStableListReady();         // список уже загружен
uint8_t count = ui.otaStableListCount();      // сколько stable-версий доступно
const char* ver = ui.otaStableListVersion(i); // строка версии по индексу

ui.otaRequestInstallStableVersion("1.6.2");
```

Это нужно только если хочешь показывать пользователю список старых stable-сборок и давать выбрать rollback вручную.

#### Дополнительно

```cpp
ui.otaService();
ui.otaMarkAppValid();
```

- `otaService()` публичный, но обычно вручную не нужен, потому что `GUI::loop()` уже вызывает его сам
- `otaMarkAppValid()` нужен после reboot, если новая прошивка стартовала в режиме ожидания подтверждения
- в обычном UI-коде чаще всего достаточно `otaConfigure()`, `otaRequestCheck()`, `otaRequestInstall()` и `otaStatus()`

#### Ошибки `OtaError`

- `None`
- `WifiNotEnabled`
- `WifiNotConnected`
- `HttpBeginFailed`
- `HttpStatusNotOk`
- `ManifestTooLarge`
- `ManifestParseFailed`
- `ManifestReplay`
- `SignatureMissing`
- `SignatureInvalid`
- `FlashLayoutInvalid`
- `RollbackUnavailable`
- `UpdateBeginFailed`
- `UpdateWriteFailed`
- `HashPipelineFailed`
- `DownloadTruncated`
- `PayloadSizeMismatch`
- `HashMismatch`
- `UpdateEndFailed`
- `UrlTooLong`

На практике чаще всего встречаются:

- `WifiNotConnected` — нет соединения
- `HttpStatusNotOk` — сервер не отдал корректный HTTP-ответ
- `ManifestParseFailed` — manifest битый или неожиданный по формату
- `SignatureInvalid` — подпись не сошлась
- `HashMismatch` — firmware скачалась, но checksum не совпала

---

## 21. Симулятор

Тот же код PipKit, собранный вместе с ядром под Windows (нативный Win32): логика приложения отлаживается на ПК и затем прошивается без изменений. Симулятор сам находит ядро, компонент `PipKit/` и приложение в `main/`.

```powershell
Tools/Simulator/Sim.ps1      # сборка + запуск (флаги: -Debug, -Clean, -NoRun)
```

**Возможности:**

- окно устройства в масштабе 1:1, мышь эмулирует тач, `Left`/`A` - Prev, `Right`/`D` - Next, `Enter`/`Space` - Select;
- боковая панель: пауза, шаг по истории кадров, скриншот, запись, кадров за шаг, масштаб времени 5-200 %, лимит FPS (настройки сохраняются в ini);
- метрики под экраном: FPS, загрузка CPU рендера, куча прошивки с пиком против бюджета 240 КБ;
- скриншоты - PNG; запись MP4 - нативно через Media Foundation.