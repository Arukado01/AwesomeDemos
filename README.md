# AwesomeDemos

Las nueve demos de Awesome Engine (Clicker, Memory Card, Tic-Tac-Toe, Minesweeper, Runner, Tetris, Pong, Breakout y Bounce) como un proyecto propio. Se generó con `ae-project` y usa el motor como dependencia fijada: aquí no hay código del motor.

## Compilar y ejecutar

Con el motor en disco (desarrollo local):

```powershell
cmake -S . -B Build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DAE_ENGINE_DIR=<ruta del checkout del motor>
cmake --build Build
Push-Location Build; .\demos.exe; Pop-Location
```

Con un commit fijo del motor, sin tenerlo en disco, en lugar de `AE_ENGINE_DIR`:

```powershell
cmake -S . -B Build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DAE_ENGINE_GIT_REPOSITORY=https://github.com/Arukado01/AwesomeEngine.git -DAE_ENGINE_GIT_TAG=<tag o commit>
```

Esta versión de las demos se verificó con el motor en el commit `82685fc471e002f345923b111a3c9c3ddc399f7e`. Nunca se usa una rama que se mueve, como `main`: el build lo rechaza.

El ejecutable corre desde `Build/`: allí el build copia la base de `Content/` del motor y encima el `Content/` de este proyecto. `Save.json` (récords) y las capturas también viven en `Build/Content/`.

## Estructura

| Ruta | Contenido |
|---|---|
| `Games/Projects/*.json` | Un descriptor por demo: menú (título, controles, orden, visibilidad) y capacidades |
| `Games/Include`, `Games/Source` | Las cuatro entradas de cada demo (Config, Types, cabecera y fuente) |
| `Content/` | Texturas, sonidos y músicas de las demos, y el `Config.json` de la ventana |
| `Tests/` | Pruebas del proyecto: `ctest --test-dir Build` |

El menú muestra ocho demos en el orden de `menu.order`. Bounce está registrada sin botón (`menu.visible: false`): se abre por nombre.

## Controles globales

Esc pausa, R reinicia la escena, M vuelve al menú, F12 guarda una captura y Alt+Enter alterna pantalla completa.

## Licencia

El código y los recursos del proyecto (texturas, sonidos y músicas) se distribuyen bajo [MIT](LICENSE.md), copyright © 2026 Carlos Cortina. Se conservan los avisos propios presentes en algunas fuentes, como el de `Games/Include/Tetris.h`.
