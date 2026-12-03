# ---- Stage 1: compile the program ----
FROM debian:bookworm-slim AS build
RUN apt-get update \
    && apt-get install -y --no-install-recommends gcc make libc6-dev \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY main.c dmm.c dmm.h Makefile ./
RUN make

# ---- Stage 2: small image that only runs it ----
FROM debian:bookworm-slim
ENV TERM=xterm
WORKDIR /app
COPY --from=build /src/dmm /app/dmm
COPY musicPlaylist.txt /app/musicPlaylist.txt
CMD ["./dmm"]
