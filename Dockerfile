FROM ubuntu:26.04 AS build

RUN apt-get update && apt-get install -y \
    cmake make g++-16 git pkg-config \
    libssl-dev zlib1g-dev libsqlite3-dev \
    libmagick++-7.q16hdri-dev nlohmann-json3-dev \
    libopus-dev
ENV CXX=g++-16

ADD https://github.com/brainboxdotcc/DPP/releases/download/v10.1.7/libdpp-10.1.7-linux-x64.deb tmp/dpp.deb
RUN apt-get install -y /tmp/dpp.deb

WORKDIR /src

RUN git clone https://github.com/joshuazcchen/dpp_enhanced_roles.git /tmp/dppp \
    && cmake -S /tmp/dppp -B /tmp/dppp/build \
    && cmake --install /tmp/dppp/build

COPY . .

RUN cmake -B build
RUN cmake --build build -j$(nproc)

FROM ubuntu:26.04 AS runtime

RUN apt-get update && apt-get install -y --no-install-recommends \
    libgomp1 ca-certificates tzdata libssl3t64 \
    zlib1g libsqlite3-0 libmagick++-7.q16hdri-5 \
    libopus-dev \
    && rm -rf /var/lib/apt/lists/*

COPY --from=build /tmp/dpp.deb /tmp/dpp.deb
RUN apt-get update && apt-get install -y --no-install-recommends /tmp/dpp.deb \
    && rm -f /tmp/dpp.deb \
    && rm -rf /var/lib/apt/lists/*

COPY --from=build /src/build/axuaxibot /usr/local/bin/axuaxibot

RUN mkdir -p /data

CMD ["axuaxibot"]
