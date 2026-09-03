FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
      build-essential cmake git pkg-config clang-format \
      libsdl2-dev libsdl2-ttf-dev libsdl2-mixer-dev \
      libgl1 libx11-6 \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
CMD ["/bin/bash"]
