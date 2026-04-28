# Pokemon Fire Red — Co-op Split-Screen Port (Linux)

**Fecha:** 2026-04-27  
**Estado:** Aprobado

---

## Objetivo

Port nativo de Pokemon Fire Red para Linux con modo cooperativo en pantalla dividida para 2 jugadores. Gameplay fiel al original. Sin emulador externo — corre como aplicación SDL2 standalone.

---

## Arquitectura

### Stack técnico
- **Lenguaje:** C/C++
- **Emulador core:** libmgba (mGBA como librería estática/dinámica)
- **Gráficos / Input / Audio:** SDL2
- **Build:** CMake

### Componentes principales

```
┌─────────────────────────────────────────────┐
│              Linux App (SDL2)               │
│                                             │
│  ┌──────────────┐     ┌──────────────┐     │
│  │  mGBA inst.1 │     │  mGBA inst.2 │     │
│  │  (Player 1)  │     │  (Player 2)  │     │
│  │  FireRed ROM │     │  FireRed ROM │     │
│  └──────┬───────┘     └──────┬───────┘     │
│         │                    │              │
│         └────────┬───────────┘              │
│               Sync Layer                    │
│         (read/write GBA RAM directa)        │
│                  │                          │
│         ┌────────┴────────┐                 │
│         │  Renderer SDL2  │                 │
│         │  [P1]  |  [P2]  │                 │
│         └─────────────────┘                 │
└─────────────────────────────────────────────┘
```

### Flujo por frame

1. Tick ambas instancias mGBA (1 frame cada una, 60fps)
2. Sync Layer lee posición/mapa de cada instancia desde GBA RAM
3. Inyectar posición del otro jugador como sprite NPC (slot 15) en cada instancia
4. Renderizar framebuffer inst.1 → mitad izquierda SDL2 texture
5. Renderizar framebuffer inst.2 → mitad derecha SDL2 texture
6. Presentar frame
7. Procesar input: teclado → inst.1, gamepad/teclado2 → inst.2

---

## Sync Layer

### Direcciones RAM relevantes (FireRed USA v1.0)

| Dato | Dirección GBA RAM |
|------|------------------|
| Posición X jugador | `0x02036E38` |
| Posición Y jugador | `0x02036E3A` |
| Mapa bank | `0x02036DFC` |
| Mapa ID | `0x02036DFE` |
| Event flags base | `0x02036E00` |

> Verificar contra `pret/pokefirered` include/global.h antes de implementar.

### Lógica de presencia

```
cada frame:
  si P1.map_bank == P2.map_bank AND P1.map_id == P2.map_id:
    escribir sprite P2 en object_event[15] de inst.1 (coords P2)
    escribir sprite P1 en object_event[15] de inst.2 (coords P1)
  sino:
    limpiar object_event[15] en ambas instancias
```

Object event slot 15 reservado exclusivamente para el co-op partner. No conflicto con NPCs del juego (máx 15 NPCs por mapa en FireRed).

### Intercambio de pokémon en tiempo real

- Detectar acción "comercio" iniciada por cualquier jugador
- Leer estructura del pokémon desde RAM de inst. origen
- Escribir estructura en slot libre de inst. destino
- Confirmar en ambas pantallas simultáneamente

---

## Rendering

**Resolución ventana:** 960×320  
(GBA nativo 240×160 × escala 2× × 2 paneles)

```
┌────────────────┬────────────────┐  960×320
│                │                │
│   Player 1     │   Player 2     │
│   480×320      │   480×320      │
│                │                │
└────────────────┴────────────────┘
```

- Cada instancia mGBA produce framebuffer 240×160 RGBA
- SDL2 Texture por instancia, render a mitad correspondiente de la ventana
- Separador visual opcional (línea de 2px) entre paneles

---

## Input

| Jugador | Teclado default | Alternativa |
|---------|----------------|-------------|
| P1 | Flechas + Z(A) X(B) Enter(Start) Backspace(Select) | Gamepad USB 1 |
| P2 | WASD + G(A) H(B) T(Start) Y(Select) | Gamepad USB 2 |

Remapeo de teclas en archivo de configuración (`config.ini`).

---

## MVP — Fase 1

Alcance mínimo jugable:

1. Dos instancias Fire Red corriendo en split-screen estable a 60fps
2. Audio: solo P1 produce audio en MVP (P2 muted) — simplifica mezcla inicial
3. Cada jugador controla su personaje con progreso independiente (bolsa, pokédex, badges)
4. Verse mutuamente en el mismo mapa (sprite del co-op partner)
5. Intercambio de pokémon en tiempo real entre instancias
6. Saves independientes por jugador (`save_p1.sav`, `save_p2.sav`)

---

## Fase 2 (futuro, fuera del MVP)

- Doble batalla co-op contra gimnasios
- Bosses del Team Rocket requieren ambos jugadores presentes
- HMs divididos (P1 necesita a P2 para ciertos obstáculos)
- Pokémon legendarios requieren ambos jugadores en la sala
- Cutscenes sincronizadas entre instancias

---

## Prerequisitos

- ROM de Pokemon Fire Red USA v1.0 — path especificado via argumento CLI: `./pokemon-coop firered.gba`
- libmgba compilada (desde fuente mGBA o paquete del sistema)
- SDL2 dev headers (`libsdl2-dev` en Debian/Ubuntu)
- CMake 3.16+
- GCC o Clang con soporte C11/C++17

---

## Estructura de archivos propuesta

```
pokemon-rojo-fuego-remastered/
├── CMakeLists.txt
├── config.ini
├── src/
│   ├── main.c
│   ├── emulator.c / emulator.h     # wrapper libmgba por instancia
│   ├── sync.c / sync.h             # Sync Layer
│   ├── renderer.c / renderer.h     # SDL2 split-screen
│   ├── input.c / input.h           # input mapping
│   └── audio.c / audio.h          # mezcla de audio
├── assets/
│   └── sprites/
│       └── player2_overworld.png   # sprite alternativo P2
└── docs/
    └── superpowers/specs/
        └── 2026-04-27-pokemon-coop-split-screen-design.md
```
