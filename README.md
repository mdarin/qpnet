# QPNet

(Quick Petri Net) is a fast Petri Nets' emulator, created by students of Moscow State Technical University of Radio Engineering, Electronics and Automation. It brings benefits for the educational process, while being under further development and extension.

QPNet это быстрый эмулятор сетей Петри, созданный студентами МИРЭА. Он применяется в учебном процессе, а так же продолжает разрабатываться и эволюционировать.

## Features

- Fast simulation, millions of steps per second
- Uniform, normal (gaussian) and exponential distributions for transition firing rates and arc weights
- Statistics (min, max, mean, std dev, cumulative distribution, probability density)
- Conditional arcs

![w1](assets/1.webp)
![w2](assets/1-2.webp)
![w3](assets/1-3.webp)

## Это попытка портирования на qt5 и запуск под macos (✅ успешная)

Больше деталей в чате <https://chat.qwen.ai/s/43d66334-6b4c-49ab-9172-6067eb7ca0ff?fev=0.0.234>

```sh
# выполнить вручную (для проверки)

# пока чтобы не потерялось есть наброски сборки в скриптах

# Это уже не скрипт а просто справочник по командам

./prepare.sh

# Это пример использвоания полного пути qmake если его нет в PATH после установки qt5 через brew

./build.sh

# Если не хотите править .pro, выполните вручную после сборки:

# Перейдите в папку проекта

cd /Users/mikhail/projects/qpnet/qpnet-1.4.0

# Скопируйте фреймворк в .app

mkdir -p Debug/qpnet.app/Contents/Frameworks
cp -R qwt/lib/qwt.framework Debug/qpnet.app/Contents/Frameworks/

# Исправьте путь в бинарнике

install_name_tool -change qwt.framework/Versions/6/qwt @executable_path/../Frameworks/qwt.framework/qwt Debug/qpnet.app/Contents/MacOS/qpnet

# Затем запустите:

open Debug/qpnet.app

✅ Проверка

После этого команда:

otool -L Debug/qpnet.app/Contents/MacOS/qpnet | grep qwt

@executable_path/../Frameworks/qwt.framework/qwt (compatibility version 6.2.0, current version 6.2.0)
И приложение запустится без ошибок.

Запуск

Теперь запустите:


open debug/qpnet.app

или

Debug/qpnet.app/Contents/MacOS/qpnet

Приложение должно запуститься без ошибок.
```
