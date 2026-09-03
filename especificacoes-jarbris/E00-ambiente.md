# Etapa 00 — Ambiente e Docker

**Objetivo:** ter uma máquina capaz de compilar e rodar um binário SDL2, tanto
localmente quanto dentro de container, com janela aparecendo na tela.

**Pré-requisitos:** Ubuntu (ou derivado), acesso sudo.
**Duração estimada:** 1–2 h.
**Entregável:** `hello_sdl` abrindo uma janela azul, local e via Docker.

---

## Tarefas

### T00.1 — Toolchain nativa

```bash
sudo apt update
sudo apt install -y build-essential cmake git pkg-config clang-format
```

### T00.2 — SDL2 e módulos

```bash
sudo apt install -y libsdl2-dev libsdl2-ttf-dev libsdl2-mixer-dev
sdl2-config --version    # deve imprimir 2.x.y
```

### T00.3 — Instalar Docker Engine

Não use `apt install docker.io`; use o repositório oficial.

```bash
# remove pacotes conflitantes
for p in docker.io docker-doc docker-compose podman-docker containerd runc; do
  sudo apt remove -y $p 2>/dev/null
done

sudo apt install -y ca-certificates curl
sudo install -m 0755 -d /etc/apt/keyrings
sudo curl -fsSL https://download.docker.com/linux/ubuntu/gpg \
     -o /etc/apt/keyrings/docker.asc
sudo chmod a+r /etc/apt/keyrings/docker.asc

echo "deb [arch=$(dpkg --print-architecture) signed-by=/etc/apt/keyrings/docker.asc] \
https://download.docker.com/linux/ubuntu $(. /etc/os-release && echo $VERSION_CODENAME) stable" \
| sudo tee /etc/apt/sources.list.d/docker.list > /dev/null

sudo apt update
sudo apt install -y docker-ce docker-ce-cli containerd.io \
                    docker-buildx-plugin docker-compose-plugin
```

### T00.4 — Docker sem sudo

```bash
sudo groupadd docker 2>/dev/null
sudo usermod -aG docker $USER
newgrp docker          # ou faça logout/login
docker run --rm hello-world
```

### T00.5 — Hello SDL

`sandbox/hello_sdl.c`:

```c
#include <SDL2/SDL.h>

int main(void) {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        SDL_Log("SDL_Init: %s", SDL_GetError());
        return 1;
    }
    SDL_Window *win = SDL_CreateWindow("hello jarbris",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 640, 480, 0);
    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED);

    int running = 1;
    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e))
            if (e.type == SDL_QUIT) running = 0;
        SDL_SetRenderDrawColor(ren, 20, 30, 60, 255);
        SDL_RenderClear(ren);
        SDL_RenderPresent(ren);
    }
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
```

```bash
gcc sandbox/hello_sdl.c -o /tmp/hello_sdl $(sdl2-config --cflags --libs)
/tmp/hello_sdl
```

### T00.6 — Dockerfile de desenvolvimento

`Dockerfile`:

```dockerfile
FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
      build-essential cmake git pkg-config \
      libsdl2-dev libsdl2-ttf-dev libsdl2-mixer-dev \
      libgl1 libx11-6 \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
CMD ["/bin/bash"]
```

### T00.7 — docker-compose com X11

`docker-compose.yml`:

```yaml
services:
  jarbris:
    build: .
    volumes:
      - .:/app
      - /tmp/.X11-unix:/tmp/.X11-unix:rw
    environment:
      - DISPLAY=${DISPLAY}
      - SDL_VIDEODRIVER=x11
    network_mode: host
    stdin_open: true
    tty: true
```

Antes de subir, libere o acesso ao X:

```bash
xhost +local:docker
docker compose build
docker compose run --rm jarbris bash
# dentro do container:
gcc sandbox/hello_sdl.c -o /tmp/h $(sdl2-config --cflags --libs) && /tmp/h
```

Wayland puro: rode `xhost +SI:localuser:root` e garanta que XWayland está ativo,
ou use `SDL_VIDEODRIVER=wayland` com o socket montado.

---

## Termos de aceite

| # | Critério |
|---|---|
| A00.1 | `sdl2-config --version` retorna 2.x |
| A00.2 | `docker run --rm hello-world` funciona **sem** sudo |
| A00.3 | `hello_sdl` abre janela azul no host e fecha no X |
| A00.4 | `docker compose build` conclui sem erro |
| A00.5 | O mesmo binário compila e a janela aparece **de dentro do container** |
| A00.6 | O container enxerga `/app` com os arquivos do host (monte funcionando) |

---

## Testes

```bash
# T1 — toolchain
gcc --version && cmake --version && sdl2-config --version

# T2 — docker sem privilégio
docker run --rm hello-world

# T3 — janela nativa (fechar manualmente; deve sair com código 0)
gcc sandbox/hello_sdl.c -o /tmp/h $(sdl2-config --cflags --libs) && /tmp/h; echo "exit=$?"

# T4 — janela no container
xhost +local:docker
docker compose run --rm jarbris \
  bash -c 'gcc sandbox/hello_sdl.c -o /tmp/h $(sdl2-config --cflags --libs) && /tmp/h'

# T5 — bind mount
docker compose run --rm jarbris ls /app
```

---

## Checklist

- [ ] build-essential, cmake, git, pkg-config, clang-format instalados
- [ ] libsdl2-dev, libsdl2-ttf-dev, libsdl2-mixer-dev instalados
- [ ] Docker Engine instalado pelo repositório oficial
- [ ] Usuário no grupo `docker`, funciona sem sudo
- [ ] `hello_sdl.c` compila e abre janela no host
- [ ] `Dockerfile` criado
- [ ] `docker-compose.yml` criado com X11 forwarding
- [ ] Janela abre de dentro do container
- [ ] `xhost +local:docker` documentado no README
- [ ] Commit `chore: setup ambiente e docker`
