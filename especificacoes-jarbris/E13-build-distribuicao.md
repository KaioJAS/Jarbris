# Etapa 13 — Build, empacotamento e distribuição

**Objetivo:** transformar o repositório num executável que qualquer pessoa baixa
e roda, sem instalar nada.

**Depende de:** E12.
**Duração estimada:** 4–6 h.

---

## Tarefas

### T13.1 — Build de release

```bash
cmake -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release -j
```

`-O2`, sem sanitizers, símbolos removidos (`strip`). Confirmar que a flag de
debug não vai junto.

### T13.2 — Dockerfile multi-stage

```dockerfile
FROM ubuntu:24.04 AS builder
ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
      build-essential cmake pkg-config \
      libsdl2-dev libsdl2-ttf-dev libsdl2-mixer-dev \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY . .
RUN cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j && strip build/jarbris

FROM ubuntu:24.04 AS runtime
ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
      libsdl2-2.0-0 libsdl2-ttf-2.0-0 libsdl2-mixer-2.0-0 \
    && rm -rf /var/lib/apt/lists/*
COPY --from=builder /src/build/jarbris /usr/local/bin/jarbris
COPY --from=builder /src/assets /usr/local/share/jarbris/assets
ENTRYPOINT ["jarbris"]
```

### T13.3 — Pacote Linux portátil

```
jarbris-v1.0.0-linux-x86_64/
├── jarbris
├── assets/
├── lib/               # SDL2 .so copiadas
├── jarbris.sh         # export LD_LIBRARY_PATH="$(dirname "$0")/lib"
├── README.txt
└── LICENSE
```

Testar numa distro limpa (container sem `libsdl2-dev`) para provar que não há
dependência escondida.

### T13.4 — AppImage (opcional, recomendado)

Formato mais amigável para o usuário Linux final: um arquivo, duplo clique,
funciona em qualquer distro moderna. Usar `linuxdeploy` com o plugin SDL2.

### T13.5 — Cross-compile para Windows

```bash
sudo apt install -y mingw-w64
```

Toolchain file para `x86_64-w64-mingw32`, SDL2 dev libs para MinGW. Empacotar
`jarbris.exe` com as DLLs de SDL2 ao lado.

### T13.6 — CI no GitHub Actions

`.github/workflows/ci.yml`:

- push e PR: build Debug + `ctest` + `clang-format --dry-run --Werror`
- tag `v*`: build Release Linux e Windows, gerar artefatos, criar GitHub Release

### T13.7 — Asset embarcado ou caminho relativo

Resolver os assets em relação ao executável, não ao diretório de trabalho.
Rodar o binário de outra pasta **precisa** funcionar. Testar explicitamente:

```bash
cd /tmp && /caminho/completo/jarbris
```

### T13.8 — README público

Screenshot ou GIF do jogo, controles, como compilar, como rodar, licença do
código, créditos dos assets, e a nota de que Jarbris é um projeto independente
sem relação com a Tetris Holding.

### T13.9 — Licença

MIT ou zlib para o código. Assets sob suas próprias licenças, documentadas em
`assets/CREDITS.md`.

### T13.10 — Checklist de Steam (se for publicar)

- [ ] Revisão jurídica das regras do contexto §2 com advogado
- [ ] Zero uso de marcas da Tetris Holding em nome, arte, som ou loja
- [ ] Steamworks SDK integrado (overlay, conquistas)
- [ ] Steam Deck: verificar controles de gamepad e resolução
- [ ] Taxa de submissão (US$ 100) e página da loja
- [ ] Build Linux e Windows subidos

---

## Termos de aceite

| # | Critério |
|---|---|
| A13.1 | Build Release compila sem warnings, sem sanitizers |
| A13.2 | Imagem Docker runtime abaixo de 200 MB |
| A13.3 | Pacote portátil roda em container sem SDL instalado |
| A13.4 | Binário roda a partir de qualquer diretório de trabalho |
| A13.5 | `jarbris.exe` roda no Windows via Wine ou máquina real |
| A13.6 | CI verde em push e PR |
| A13.7 | Tag `v*` gera release com artefatos automaticamente |
| A13.8 | README com screenshot, controles e build instructions |
| A13.9 | LICENSE e CREDITS presentes e corretos |
| A13.10 | Nenhuma marca da Tetris Holding em lugar nenhum |

---

## Testes

```bash
# T1 — release limpo
cmake -B build-release -DCMAKE_BUILD_TYPE=Release && cmake --build build-release -j

# T2 — tamanho da imagem
docker build -t jarbris:release . && docker images jarbris:release

# T3 — distro limpa, sem SDL dev
docker run --rm -v $PWD/dist:/dist ubuntu:24.04 \
  bash -c "ls /dist && /dist/jarbris.sh --version"

# T4 — diretório de trabalho arbitrário
cd /tmp && $OLDPWD/build-release/jarbris --version

# T5 — Windows via Wine
wine dist/windows/jarbris.exe

# T6 — grep de marca registrada (deve retornar vazio)
grep -ril "tetris" src/ include/ assets/ README.md
```

---

## Checklist

- [ ] Build Release configurado, com `strip`
- [ ] Dockerfile multi-stage builder + runtime
- [ ] Imagem runtime enxuta
- [ ] Pacote portátil com libs e script wrapper
- [ ] Testado em distro sem SDL instalado
- [ ] AppImage gerado (opcional)
- [ ] Cross-compile MinGW funcionando
- [ ] CI: build, testes e format check
- [ ] CI: release automático em tag
- [ ] Assets resolvidos relativos ao executável
- [ ] README público com screenshot
- [ ] LICENSE e `assets/CREDITS.md`
- [ ] `grep -ri tetris` retorna vazio no código e nos assets
- [ ] **Tag `v1.0.0`**
