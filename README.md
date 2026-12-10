# Slender Person

Juego de terror en primera persona hecho en C con raylib y OpenGL. Proyecto final de Graficacion por Computadora.

Estas en un bosque de noche, juntas 5 notas y escapas por la salida del norte. Slender Person se teletransporta cerca de ti: si lo miras mas de 1 segundo te hace mucho dano y te persigue. Los niveles no terminan, cada uno lo hace mas rapido y mas frecuente. La vida no se regenera, solo la recuperas con botiquines (cruces rojas) que salen unos segundos.

## Instalacion

Se necesita un compilador de C, make, git y raylib 5.x. Despues se clona el repositorio y se compila desde la carpeta `build`.

### Ubuntu / Debian

```
sudo apt update
sudo apt install -y build-essential git libraylib-dev libgl1-mesa-dev libx11-dev
git clone https://github.com/FerociousFuture/GC_HLC_SlenderPerson.git
cd GC_HLC_SlenderPerson/build
make run
```

### Fedora

```
sudo dnf install -y gcc make git raylib-devel mesa-libGL-devel libX11-devel
git clone https://github.com/FerociousFuture/GC_HLC_SlenderPerson.git
cd GC_HLC_SlenderPerson/build
make run
```

Si tu version no tiene el paquete de raylib, se compila desde su GitHub (`https://github.com/raysan5/raylib`): `cd src`, `make PLATFORM=PLATFORM_DESKTOP` y `sudo make install`.

### Windows

1. Instalar MSYS2 desde https://www.msys2.org
2. Abrir la terminal **MSYS2 UCRT64** (no la MSYS normal) y ejecutar:

```
pacman -S --needed git make mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-raylib
git clone https://github.com/FerociousFuture/GC_HLC_SlenderPerson.git
cd GC_HLC_SlenderPerson/build
make run
```

### macOS

```
brew install raylib git
git clone https://github.com/FerociousFuture/GC_HLC_SlenderPerson.git
cd GC_HLC_SlenderPerson/build
make run
```

Notas:
- `make` crea el ejecutable dentro de `build` y busca los archivos en `../assets`, asi que se debe ejecutar desde esa carpeta.
- Si falta una textura, fuente o sonido el juego avisa en la consola y sigue funcionando.
- Para borrar el ejecutable: `make clean`.

## Controles

| Tecla | Accion |
|---|---|
| W A S D | Moverse |
| Mouse | Mirar |
| Shift | Correr (gasta energia) |
| E | Recoger nota |
| F | Linterna |
| L | Dia / noche |
| I | Inventario |
| P | Pausar / continuar |
| ESC | Volver al menu |
| F8 | Silenciar |

Cinematica: P pausa, R reinicia, flechas cambian de escena, O perspectiva/ortografica, V cambia la vista, ENTER va al juego.

## Carpetas

- `src`: codigo fuente
- `assets`: texturas (`Texturas`), audio (`Audio`), nodos de la cara (`Rostro`) y fuentes (`Fuentes`)
- `doc`: documento final en PDF y diagramas
- `build`: Makefile
