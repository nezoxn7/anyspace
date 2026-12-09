# AnySpace Engine (ans)

## English

**AnySpace Engine** (short: **ans**) is a game engine for various non-Euclidean spaces — portals, wormholes, hyperspace, curved spaces, and more.

### Tech stack
- **Language:** C
- **Graphics API:** Vulkan
- **Windowing / input:** GLFW
- **Shaders:** GLSL
- **Math Library:** CGLM
- **Build system:** Make

New dependencies may be added later, but only if they are truly necessary.

### Status
Currently writed only a base 3D render. Everything else is a work in progress.

### Building
Required system installed packages:
```
vulkan-headers vulkan-icd-loader spirv-headers spirv-tools vulkan-tools glfw
```
And install CGLM by [link](https://github.com/recp/cglm)

For debug also required:
```
vulkan-validation-layers
```
```bash
# Build
make

# Run
make test
# or
cd build && ./anyspace
```

### I write the code myself
AI is used rationally, with my full control over every change.

### Roadmap (rough)
- [x] Window + Vulkan initialization
- [x] First triangle
- [x] First 3D Cube
- [ ] Input handling
- [ ] Portal rendering (non-Euclidean geometry)
- [ ] Wormholes, hyperspace, curved spaces
- [ ] …and more

---

## Русский

**AnySpace Engine** (сокращённо: **ans**) — игровой движок для различных неевклидовых пространств: порталов, червоточин, гиперпространства, искривлений — и другого.

### Технологии
- **Язык:** C
- **Графический API:** Vulkan
- **Окна / ввод:** GLFW
- **Шейдеры:** GLSL
- **Математическая библеотека:** CGLM
- **Система сборки:** Make

Новые зависимости могут появиться позже, но только если они действительно нужны.

### Статус
Пока готова только основа — треугольник. Всё остальное в процессе.

### Сборка
Для сборки требуются системно установленные пакеты:
```
vulkan-headers vulkan-icd-loader spirv-headers spirv-tools vulkan-tools glfw
```
Установите CGLM по [ссылке](https://github.com/recp/cglm)

Для отладки дополнительно потребуется:
```
vulkan-validation-layers
```
```bash
# Собрать
make

# Запустить
make test
# Или
cd build && ./anyspace
```

### Код я пишу сам
ИИ используется рационально и под моим полным контролем.

### План (примерный)
- [x] Инициализация окна и Vulkan
- [x] Первый треугольник
- [x] Первый 3D куб
- [ ] Обработка ввода
- [ ] Рендеринг порталов (неевклидова геометрия)
- [ ] Червоточины, гиперпространство, искривлённые пространства
- [ ] …и многое другое
