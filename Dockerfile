FROM debian:trixie-slim AS build

RUN apt-get update \
    && apt-get install -y --no-install-recommends build-essential cmake qt6-base-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY . .

RUN cmake -S gui -B build -DCMAKE_BUILD_TYPE=Release \
    && cmake --build build --parallel 2 \
    && g++ -std=c++17 -O2 -Isrc/include \
        tools/setup_account.cpp src/cpp_files/auth.cpp -o build/setup_account \
    && chmod 755 build/GradeRadar build/setup_account

FROM debian:trixie-slim

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        libqt6widgets6 qt6-qpa-plugins libxcb-cursor0 fonts-dejavu-core \
    && rm -rf /var/lib/apt/lists/*

COPY --from=build /src/build/GradeRadar /usr/local/bin/GradeRadar
COPY --from=build /src/build/setup_account /usr/local/bin/setup_account

WORKDIR /app
CMD ["GradeRadar"]