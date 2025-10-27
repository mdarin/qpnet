#!/bin/sh

# Установка зависимостей
brew install qt@5 boost svn

# Настройка окружения (для Apple Silicon; для Intel замените /opt/homebrew на /usr/local)
export PATH="/opt/homebrew/opt/qt@5/bin:$PATH"
export LDFLAGS="-L/opt/homebrew/opt/qt@5/lib"
export CPPFLAGS="-I/opt/homebrew/opt/qt@5/include"

# Убедитесь, что установлены Command Line Tools
xcode-select --install  # пропустите, если уже установлено

# Получение исходного кода
svn checkout https://svn.code.sf.net/p/qpnet/code/trunk qpnet
# cd qpnet

# (Опционально) Проверьте qpnet.pro — добавьте 'QT += widgets', если его нет



# ⚠️ Возможные проблемы и рекомендации:

# Qt5 в Homebrew не добавляет qmake в PATH автоматически
# ✅ Решение:
# После установки qt@5 через Homebrew, иногда приходится явно указывать путь к qmake или использовать полный путь:
# /opt/homebrew/opt/qt@5/bin/qmake -spec macx-clang

# qwt-6.2.0 необходим как зависимость
# ✅ Решение: соберите и линкуйте Qwt

# Скачайте исходники Qwt 6.2 (последняя версия с полной поддержкой qwt_*.h)

cd ~/projects/qpnet
curl -L https://sourceforge.net/projects/qwt/files/qwt/6.2.0/qwt-6.2.0.tar.bz2/download -o qwt-6.2.0.tar.bz2
tar -xjf qwt-6.2.0.tar.bz2
mv qwt-6.2.0/src qwt

# Теперь нужно скомпилировать библиотеку.

# Шаг 1: Соберите Qwt из исходников

# Перейдите в папку с полными исходниками Qwt (не только src/)
cd ~/projects/qpnet/qwt

# Убедитесь, что используется правильный qmake
export PATH="/opt/homebrew/opt/qt@5/bin:$PATH"

# Настройте сборку (отредактируйте qwtconfig.pri при необходимости)
# Откройте qwtconfig.pri и убедитесь, что включены нужные модули:
# QWT_CONFIG += QwtPlot QwtWidgets

# Соберите
qmake qwt.pro
make -j4

# Шаг 2: Обновите qpnet.pro(уже настроено всё)




# ⚠️ Если ошибка
# make: *** No rule to make target `qpnet_ru.qm', needed by `GeneratedFiles/qrc_resources.cpp'.  Stop.
# ✅ Решение: Скомпилируйте .ts → .qm вручную
lrelease qpnet_ru.ts


# 🛠 Сборка
# make clean
# qmake -spec macx-clang
# make