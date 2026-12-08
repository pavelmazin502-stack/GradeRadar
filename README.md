# GradeRadar

GradeRadar — настольное приложение на C++17 и Qt 6 для учёта и анализа успеваемости студентов.

- Ведёт список групп и оценки студентов за три семестра.
- Показывает общую таблицу студентов и таблицу оценок выбранной группы.
- Сортирует группы по коду или числу студентов и фильтрует по численности.
- Выгружает выбранную группу в отдельный файл.
- Считает средний балл, успеваемость, качество знаний и задолженности. В анализе группы показывает лучших и худших студентов.
- Прогнозирует оценки по четырём дисциплинам 4-го семестра на основе обучающих записей и ручных весов.

## Запуск готового образа Docker

Образ доступен для Linux x86-64. Для отображения окна нужен графический сеанс X11 или XWayland. [Образ GradeRadar на Docker Hub](https://hub.docker.com/r/pavelmazin502/graderadar)

Если Docker ещё не установлен на Kali, установите его и запустите службу.

```bash
sudo apt update
sudo apt install docker.io docker-cli
sudo systemctl enable --now docker
```

### 1. Скачайте образ и подготовьте папку данных

```bash
sudo docker pull pavelmazin502/graderadar:latest
mkdir -p "$HOME/GradeRadar-docker/data"
cd "$HOME/GradeRadar-docker"
image=pavelmazin502/graderadar:latest
```

Для запуска готового образа достаточно Docker и папки с данными.

### 2. Настройте пароль при первом запуске

Если в папке `data/` уже есть `account.bin`, переходите к запуску окна и войдите с прежним паролем. Иначе запустите утилиту и введите новый пароль дважды.

```bash
sudo docker run --rm -it \
    --user "$(id -u):$(id -g)" \
    --mount "type=bind,src=$PWD/data,dst=/app/data" \
    "$image" setup_account
```

### 3. Запустите окно

Выполните в терминале графического сеанса из той же папки. Если открыли новый терминал, снова перейдите в `$HOME/GradeRadar-docker` и задайте `image=pavelmazin502/graderadar:latest`.

```bash
sudo docker run --rm \
    --user "$(id -u):$(id -g)" \
    --hostname "$(hostname)" \
    -e DISPLAY="$DISPLAY" \
    -e QT_QPA_PLATFORM=xcb \
    -e QT_X11_NO_MITSHM=1 \
    -e XAUTHORITY=/tmp/graderadar.Xauthority \
    --mount "type=bind,src=/tmp/.X11-unix,dst=/tmp/.X11-unix,readonly" \
    --mount "type=bind,src=${XAUTHORITY:-$HOME/.Xauthority},dst=/tmp/graderadar.Xauthority,readonly" \
    --mount "type=bind,src=$PWD/data,dst=/app/data" \
    "$image"
```

Закройте окно или нажмите «Выход», чтобы завершить контейнер. База и пароль сохраняются в папке `data/` на компьютере.

## Сборка образа из исходников

В копии проекта, содержащей `Dockerfile` и `.dockerignore`, выполните из корня репозитория:

```bash
sudo docker build -t graderadar:local .
mkdir -p data
image=graderadar:local
```

Затем используйте команды настройки пароля и запуска окна из предыдущего раздела. Docker устанавливает зависимости сборки внутри первого этапа, а готовое приложение и библиотеки Qt переносит во второй этап.

## Локальная сборка на Kali или Debian

```bash
sudo apt update
sudo apt install git build-essential cmake qt6-base-dev

git clone https://github.com/pavelmazin502-stack/GradeRadar.git
cd GradeRadar
cmake -S gui -B build/gui -DCMAKE_BUILD_TYPE=Release
cmake --build build/gui --parallel 2
```

Если `data/account.bin` ещё нет, создайте его, запустив утилиту из корня проекта.

```bash
g++ -std=c++17 -O2 -Isrc/include \
    tools/setup_account.cpp src/cpp_files/auth.cpp -o build/setup_account
./build/setup_account
```

Из корня проекта запустите программу.

```bash
./build/gui/GradeRadar
```

## Файлы данных

| Файл | Содержимое |
|---|---|
| `data/account.bin` | Версия формата, соль и хеш пароля PBKDF2-HMAC-SHA256. |
| `data/groups.bin` | Группы, студенты и результаты экзаменов. |
| `data/selected_group.bin` | Копия выбранной группы на момент выгрузки. |
| `data/training.bin` | Входные оценки и фактические результаты для обучения моделей прогноза. |

Программа открывает `data/` относительно папки запуска. При запуске через Docker эта папка подключается с компьютера и сохраняется между запусками.

## Контрольный пример

Создайте группу `АБ-520` с одним вымышленным студентом и тремя завершёнными семестрами. В порядке полей формы введите оценки `5, 4, 3, 2` за первый семестр, `5, 4, 2` за второй и `5, 4, 2, 2` за третий.

Выберите «Анализ студента» за все семестры. Ожидаемые результаты — средний балл **3.45**, успеваемость **63.64%**, качество знаний **54.55%**, **4 задолженности** и предупреждение «Готовиться к отчислению».
