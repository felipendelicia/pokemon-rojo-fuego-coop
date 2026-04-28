# Pokemon Rojo Fuego — Co-op Pantalla Dividida

Port nativo de Pokemon Fire Red para Linux con modo cooperativo en pantalla dividida para 2 jugadores.

## Requisitos

- Linux 64-bit
- `libmgba` (0.10+)
- `libsdl2`
- ROM de Pokemon Fire Red **USA v1.0** (`firered.gba`) — debés proveerla vos

### Instalar dependencias (Debian/Ubuntu)

```bash
sudo apt-get install libsdl2-2.0-0 libmgba0
```

## Compilar

```bash
sudo apt-get install cmake build-essential libsdl2-dev libmgba-dev pkg-config
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
```

## Ejecutar

```bash
./build/pokemon-coop /ruta/a/firered.gba
```

Cada jugador tiene su propio archivo de guardado (`save_p1.sav` y `save_p2.sav`) que se crea automáticamente.

## Pantalla

```
┌────────────────┬────────────────┐
│   Jugador 1    │   Jugador 2    │
│                │                │
└────────────────┴────────────────┘
         960 × 320 px
```

## Controles

### Teclado — Jugador 1 (flechas)

| Botón GBA | Tecla          |
|-----------|----------------|
| Arriba    | ↑              |
| Abajo     | ↓              |
| Izquierda | ←              |
| Derecha   | →              |
| A         | Z              |
| B         | X              |
| Start     | Enter          |
| Select    | Backspace       |
| L         | Q              |
| R         | E              |

### Teclado — Jugador 2 (WASD)

| Botón GBA | Tecla |
|-----------|-------|
| Arriba    | W     |
| Abajo     | S     |
| Izquierda | A     |
| Derecha   | D     |
| A         | G     |
| B         | H     |
| Start     | T     |
| Select    | Y     |
| L         | F     |
| R         | V     |

### Gamepad (USB)

Si conectás uno o dos gamepads USB antes de iniciar, se asignan automáticamente a P1 y P2. El stick izquierdo controla la dirección.

### Teclas globales

| Tecla | Acción                                  |
|-------|-----------------------------------------|
| Tab   | Intercambiar el Pokemon slot 1 entre P1 y P2 |
| ESC   | Salir (guarda automáticamente)          |

## Modo cooperativo

Cada jugador tiene su propia partida independiente (pokédex, bolsa, medallas). Cuando ambos están en el mismo mapa, se ven mutuamente como un sprite en el mundo.

### Funciones co-op disponibles

- **Verse en el mapa** — el otro jugador aparece como sprite cuando están en la misma zona
- **Intercambio de Pokemon** — presioná Tab para intercambiar el primer Pokemon de cada equipo en tiempo real, sin necesidad de Cable Club

### Próximamente (Fase 2)

- Doble batalla co-op contra líderes de gimnasio
- Pokémon legendarios que requieren ambos jugadores presentes
- HMs divididos entre jugadores
- Cutscenes sincronizadas

## Troubleshooting

**El sprite del otro jugador no aparece**
Las direcciones de memoria están calibradas para la versión USA v1.0 del ROM. Verificá que tu ROM sea la correcta.

**Audio con cortes**
Editá `src/audio.h` y cambiá `AUDIO_BUFFER_SIZE` de `1024` a `2048`, luego recompilá.

**El juego va a más de 60 fps**
El renderer usa vsync. Si tu monitor es de 144Hz podés agregar un límite manual o cambiar el renderer a software en `src/renderer.c`.

**libmgba no se encuentra**
Compilá mGBA desde fuente:
```bash
git clone https://github.com/mgba-emu/mgba.git
cd mgba && mkdir build && cd build
cmake .. -DBUILD_SDL=OFF -DBUILD_QT=OFF -DBUILD_SHARED=ON -DCMAKE_BUILD_TYPE=Release
make -j$(nproc) && sudo make install && sudo ldconfig
```
