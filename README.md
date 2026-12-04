# geode-mods para Android 32/64 bits y iOS — PASOS

El mod Draw Divide de matcool (mat.draw-divide v1.2.2) hoy solo existe para
Windows. Este port lo lleva a Android 32/64 bits y a iOS para Geode 6.1.0 /
GD 2.2091. Solo cambia una cosa del código: cómo se lee la frecuencia de
la pantalla (en Windows usa una función de Windows; en Android se lee con
JNI y en iOS se usa 60). El resto del mod es igual. El camino de Windows
no se toca.

## Antes de empezar

Tu teléfono está en Geode 6.0.0. Este paquete pide **Geode 6.1.0**, igual
que la beta de HappyTextures. Cuando el build salga, actualiza el loader
a 6.1.0 en el teléfono antes de instalar el .geode.

## Paso 1 — Haz el fork

1. Abre https://github.com/matcool/geode-mods
2. Toca el botón **Fork** (arriba a la derecha) y luego **Create fork**.
3. Tu fork queda en https://github.com/romanrms0301-ux/geode-mods

## Paso 2 — Pega los 3 archivos en tu fork

Los 3 archivos están en `workspace/draw-divide-android/`. Pégalos uno por
uno. En cada archivo: abre el archivo en tu fork, toca el lápiz
(editar), **selecciona TODO el texto y bórralo**, pega el archivo nuevo
y haz commit.

### Archivo 1 — draw-divide/main.cpp (208 líneas)
- Ruta en el fork: `draw-divide/main.cpp`
- Archivo local: `draw-divide-android/draw-divide/main.cpp`
- Comprueba el final: las últimas líneas deben ser
  `g_force_fps = Mod::get()->getSettingValue<int>("visual-fps");`
  y luego una línea con solo `}`.

### Archivo 2 — draw-divide/mod.json (42 líneas)
- Ruta en el fork: `draw-divide/mod.json`
- Archivo local: `draw-divide-android/draw-divide/mod.json`
- Comprueba el final: debe terminar con `}` y tener las líneas
  `"android": "2.2091"` e `"ios": "2.2091"`.

### Archivo 3 — CMakeLists.txt (40 líneas, en la raíz del repo)
- Ruta en el fork: `CMakeLists.txt` (el de la raíz, no el de draw-divide)
- Archivo local: `draw-divide-android/CMakeLists.txt`
- Comprueba el final: debe terminar con `# endif()` y tener la línea
  `add_subdirectory(draw-divide)` FUERA del bloque `if (WIN32)`.

## Paso 3 — Activa las Actions del fork

1. En tu fork, abre la pestaña **Actions**.
2. Si te pide activarlas, toca **I understand my workflows, go ahead and enable them**.
   (Si no aparece nada, ve a **Settings → Actions → General → Allow all
   actions** y guarda.)

## Paso 4 — El build y el .geode

1. Cada vez que pegues un archivo, el workflow **Build Geode Mod** arranca
   solo. También puedes arrancarlo a mano: **Actions → Build Geode Mod →
   Run workflow**.
2. Espera a que termine (tarda unos minutos). El workflow compila las 6
   plataformas: Windows, macOS, iOS, Android 32 y Android 64.
3. Cuando termine, en la página del run, baja en **Artifacts** el archivo
   `mat.draw-divide.geode`.
4. Ese es el paquete bueno para tu teléfono (Geode 6.1.0). Instálalo como
   siempre: borra el mod viejo de la carpeta de mods si lo tienes y copia
   el nuevo en su lugar.

## Si algo falla

- Si el build de Android64 falla, dime qué paso falló y el error exacto
  (tócalo en la página del run para ver el log).
- Si un archivo quedó cortado o duplicado al pegar, vuelve a pegarlo con
  seleccionar todo + borrar primero, y revisa la última línea como dice
  arriba.

## Para verificar que los archivos quedaron bien pegados

Cada archivo tiene una huella (blob SHA). Si me dices que ya los
pegaste, yo reviso que coincidan:
- `draw-divide/main.cpp`: `e5ecfd00a608943ad4a63ce682ad948003b3c43b`
- `draw-divide/mod.json`: `5ef044b99276f41dc69626a55abe4e033fec2d2a`
- `CMakeLists.txt`: `e90722d1c66e0b9c5ad5e8e5691f895b1b3aaf98`
