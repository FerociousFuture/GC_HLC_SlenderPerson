# Slender Person

Juego de terror en primera persona hecho en C con raylib y OpenGL. Proyecto final de Graficacion por Computadora.

Estas en un bosque de noche, juntas 5 notas y escapas por la salida del norte. Slender Person se teletransporta cerca de ti: si lo miras mas de 1 segundo te hace mucho daño y te persigue. Los niveles no terminan, cada uno lo hace mas rapido y mas frecuente. La vida no se regenera, solo la recuperas con botiquines (cruces rojas) que salen unos segundos.

## Dependencias

- Compilador de C (gcc)
- raylib 5.x
- make

En linux ademas se necesitan los paquetes de desarrollo de OpenGL y X11 (`libgl1-mesa-dev`, `libx11-dev`).

## Clonar y compilar

```
git clone https://github.com/FerociousFuture/GC_HLC_SlenderPerson.git
cd GC_HLC_SlenderPerson/build
make
make run
```

El ejecutable se crea dentro de `build` y busca los archivos en `../assets`.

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
