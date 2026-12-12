# CLAUDE.md — vgcspreader

Calculadora de daño VGC (Video Game Championship) con optimización de EV spreads para **Pokémon Champions** (Gen 10). Proyecto Qt5/C++.

---

## Compilar

### Windows (desarrollo local)

```bash
export PATH="/c/Qt/Tools/mingw810_64/bin:/c/Qt/5.15.2/mingw81_64/bin:$PATH"
cd "c:/Users/ximob/OneDrive/Documentos/GitHub/vgcspreader"
mingw32-make -f Makefile.Release.Release
```

Si se modifica `vgcspreader.pro` (añadir fuentes, icono, etc.), regenerar primero con qmake:
```bash
export PATH="/c/Qt/Tools/mingw810_64/bin:/c/Qt/5.15.2/mingw81_64/bin:$PATH"
qmake vgcspreader.pro -o Makefile.Release CONFIG+=release
mingw32-make -f Makefile.Release.Release
```

El ejecutable resultante es `release/vgcspreader.exe`.

Si los cambios son solo en `resources.qrc` (sprites, etc.) y make no los detecta, forzar regeneración:
```bash
rm -f release/qrc_resources.cpp release/qrc_resources.o
mingw32-make -f Makefile.Release.Release
```

### macOS (compilación local)

Para compilar y ejecutar localmente desde Finder, son **tres pasos obligatorios**:

```bash
export PATH="/opt/homebrew/opt/qt@5/bin:$PATH"
make -j$(sysctl -n hw.logicalcpu)
macdeployqt vgcspreader.app
codesign --force --deep --sign - vgcspreader.app
```

- `macdeployqt` copia las frameworks de Qt dentro del `.app` — sin este paso el app crashea al abrirlo desde Finder porque macOS no encuentra las librerías.
- `codesign --sign -` aplica firma ad-hoc local — necesaria para que macOS permita ejecutar el binario.
- Hay que repetir `macdeployqt` + `codesign` después de **cada** `make`, ya que el linking sobreescribe el bundle.

Si solo se modifican archivos que no requieren recompilar (solo `resources.qrc`, etc.), igualmente hay que re-firmar.

### macOS (compilación automática en CI)

La versión macOS se compila automáticamente mediante GitHub Actions en cada push a `master`. No requiere intervención manual. El workflow `.github/workflows/build.yml` se encarga de:

1. Instalar Qt 5 vía Homebrew en un runner Apple Silicon (`macos-latest`)
2. Generar el icono `.icns` desde `logo.png`
3. Compilar con `qmake` + `make`
4. Empaquetar con `macdeployqt` y firmar ad-hoc
5. Crear `VGCSpreader-macOS.dmg` como artefacto descargable desde la pestaña Actions de GitHub

Para generar una **release pública** con el `.dmg` adjunto como descarga permanente:
```bash
git tag v1.X
git push --tags
```

### Actualizar el icono de la app

`ico_preview.png` es el archivo fuente del icono (diseño actual). `logo.png` es la copia que usa el CI para generar el `.icns`.

Para actualizar el icono:
1. Colocar el nuevo diseño en `ico_preview.png`
2. Copiar sobre `logo.png`: `cp ico_preview.png logo.png`
3. Regenerar el iconset localmente:
```bash
mkdir -p macos/vgcspreader.iconset
sips --resampleHeightWidth 16   16   logo.png --out macos/vgcspreader.iconset/icon_16x16.png
sips --resampleHeightWidth 32   32   logo.png --out macos/vgcspreader.iconset/icon_16x16@2x.png
sips --resampleHeightWidth 32   32   logo.png --out macos/vgcspreader.iconset/icon_32x32.png
sips --resampleHeightWidth 64   64   logo.png --out macos/vgcspreader.iconset/icon_32x32@2x.png
sips --resampleHeightWidth 128  128  logo.png --out macos/vgcspreader.iconset/icon_128x128.png
sips --resampleHeightWidth 256  256  logo.png --out macos/vgcspreader.iconset/icon_128x128@2x.png
sips --resampleHeightWidth 256  256  logo.png --out macos/vgcspreader.iconset/icon_256x256.png
sips --resampleHeightWidth 512  512  logo.png --out macos/vgcspreader.iconset/icon_256x256@2x.png
sips --resampleHeightWidth 512  512  logo.png --out macos/vgcspreader.iconset/icon_512x512.png
sips --resampleHeightWidth 1024 1024 logo.png --out macos/vgcspreader.iconset/icon_512x512@2x.png
iconutil -c icns macos/vgcspreader.iconset -o macos/vgcspreader.icns
```
4. Hacer commit de `ico_preview.png`, `logo.png`, `macos/vgcspreader.icns` y `macos/vgcspreader.iconset/`
5. Push a `master` → GitHub Actions regenera el `.icns` y compila el `.dmg` automáticamente

### Regla de paridad de plataformas

**Toda modificación al proyecto debe funcionar en ambas plataformas.** Antes de hacer commit, verificar:

- Código nuevo: no usar APIs ni includes exclusivos de Windows (`<windows.h>`, `WinAPI`, etc.). Qt y la STL de C++17 son portables.
- `vgcspreader.pro`: cambios en `SOURCES`, `HEADERS` o `RESOURCES` aplican a ambas plataformas automáticamente. Cambios de icono, firma o deployment deben ir dentro de `win32 {}` o `macx {}` según corresponda.
- Base de datos binaria (`db/`): los archivos `.bin` y `.txt` son cross-platform, no requieren cambios.
- Scripts Python (`tools/`): ya son portables.
- Si se añade una dependencia externa nueva (librería), debe estar disponible también en macOS vía Homebrew o estar incluida en el propio repositorio.

---

## Stack

- **Qt 5.15.2** con MinGW 8.1.0 64-bit (`C:/Qt/`)
- **C++17**, módulos `widgets` y `concurrent`
- **TinyXML2** para presets en XML
- **Python 3** para scripts de mantenimiento de la base de datos (`tools/`)

---

## Estructura del proyecto

```
include/          Headers del modelo (Stats, Pokemon, Move, Turn, etc.)
include/gui/      Headers de ventanas Qt
source/           Implementaciones del modelo
source/gui/       Implementaciones de ventanas Qt
db/               Base de datos binaria + textos de nombres
db/sprites/       Sprites PNG individuales por número de Pokédex
tools/            Scripts Python para mantenimiento
resources.qrc     Manifiesto de recursos Qt (sprites, db)
```

### Archivos clave del modelo

| Archivo | Responsabilidad |
|---------|----------------|
| `include/stats.hpp` | Enum `Stat`, enum `Nature` (incluye `AUTO_NATURE`) |
| `include/moves.hpp` | Enum `Moves` (421 entradas, Gen 1–9 + DLC) |
| `include/types.hpp` | Enum `Type` |
| `include/pokemon.hpp` | Clase `Pokemon`, typedefs `defense_modifier`, `attack_modifier` |
| `source/pokemon.cpp` | Toda la lógica de cálculo de daño y EV spread |

### Archivos clave de la GUI

| Archivo | Ventana |
|---------|---------|
| `mainwindow` | Ventana principal: panel del Pokémon propio, lista de ataques |
| `defensemovewindow` | Configurar ataques entrantes (cálculo defensivo) |
| `attackmovewindow` | Configurar ataques salientes (cálculo ofensivo) |
| `resultwindow` | Mostrar el EV spread óptimo y los cálculos |

---

## Base de datos binaria

Todos los archivos binarios en `db/` deben mantenerse sincronizados con los enums en `include/`.

### `personal_moves.bin` — 8 bytes por entrada, indexado por `Moves` enum

```
[0-1]  uint16  base_power (little-endian)
[2]    uint8   type (índice del enum Type)
[3]    uint8   category  (0=Physical, 1=Special, 2=Status)
[4]    uint8   is_spread (1 si golpea a ambos rivales)
[5-6]  uint16  z_power (0 si no aplica)
[7]    uint8   is_signature_z
```

### `personal_species.bin` — 84 bytes por entrada, indexado por número de Pokédex

```
[0-5]   uint8×6  base stats (HP, ATK, DEF, SpATK, SpDEF, SPE)
[6-7]   uint8×2  tipo1, tipo2
[8-13]  uint16×3 ability0, ability1, abilityH
[28-29] uint16   índice de la primera forma alternativa (0 si no hay)
[32]    uint8    número total de formas
```

El orden de stats en el binario es `HP, ATK, DEF, SpATK, SpDEF, SPE`, pero el enum `Stats::Stat` es `HP=0, ATK=1, DEF=2, SPE=3, SPATK=4, SPDEF=5`. Hay un **remap** en `pokemondb.hpp`:
```cpp
static constexpr int remap[] = {0, 1, 2, 5, 3, 4};
```

### `personal_items.bin` — 6 bytes por entrada, indexado por `Items` enum

```
[0]    uint8   is_removable (1 si se puede quitar con Knock Off, etc.)
[1]    uint8   is_reducing_berry (1 si reduce daño de un tipo)
[2]    uint8   reducing_berry_type (índice del enum Type)
[3]    uint8   is_restoring_berry (1 si restaura HP)
[4]    uint8   restoring_activation (% de HP por debajo del cual se activa)
[5]    uint8   restoring_percentage (% de HP que restaura)
```

> **Nota**: la función `isItemRemovable` en `pokemondb.hpp` lee por error de `readMovesData` en lugar de `readItemsData` — bug preexistente que afecta a Knock Off.  
> La mecánica de Leftovers **no** usa el binario: se detecta directamente comparando el índice del enum con `Items::Leftovers` mediante `Item::isLeftovers()`.

### Archivos de texto en `db/`

Uno por línea, en el mismo orden que el enum correspondiente:
- `moves.txt` — 421 nombres (sincronizado con `Moves` enum)
- `species.txt` — 1026 nombres (Pokédex)
- `abilities.txt` — 279 nombres (sincronizado con el enum `Ability`; índice 275 = Unseen Fist, 276–278 = Special Order, Transistor, Dragon's Maw)
- `items.txt` — 56 nombres (sincronizado con `Items` enum; índice 0 = None, índice 54 = Leftovers, índice 55 = Normal Gem)
- `types.txt` — 18 nombres
- `natures.txt` — 25 nombres (Hardy…Quirky, sin "Auto")

### Sprites

PNGs en `db/sprites/`, nombrados `{dex}.png` (forma base) o `{dex}-{form}.png` (formas alternativas). Todos listados en `resources.qrc`.

- Formas base: `{dex}.png` para #1–#1025.
- Formas alternativas: `{dex}-{form_index}.png` donde `form_index` empieza en 1. El índice corresponde al orden en que `build_db.py` encontró las formas en el `pokedex.ts` de Showdown (generalmente alfabético por ID interno de PS).
- El código en la GUI construye la ruta como `":/db/sprites/" + dex + "-" + form_index + ".png"`.
- Disponibles: ~1025 base + ~335 formas alternativas (incluyendo Mega, G-Max, formas regionales Alola/Galar/Hisui/Paldea, formas competitivas Gen 8–9).
- Para añadir sprites nuevos: descargar PNG, colocar en `db/sprites/`, añadir entrada en `resources.qrc`, recompilar.

---

## Tipos importantes

```cpp
// defense_modifier: por turno en el cálculo defensivo
typedef std::tuple<float, int16_t, int16_t, Type, bool, bool, bool, bool, bool, bool, bool, bool, bool, bool, bool> defense_modifier;
// campos: HP%, mod_DEF, mod_SPDEF, tera_type, terastallized, sword_of_ruin, beads_of_ruin, tablets_of_ruin,
//         vessel_of_ruin, helping_hand, friend_guard, protect, reflect, light_screen, aurora_veil

// attack_modifier: por turno en el cálculo ofensivo
typedef std::tuple<int16_t, int16_t, Type, bool, bool, bool, bool, bool, bool, bool, bool, bool, bool, bool> attack_modifier;
// campos: mod_ATK, mod_SPATK, tera_type, terastallized, tablets_of_ruin, vessel_of_ruin, sword_of_ruin,
//         beads_of_ruin, helping_hand, friend_guard, protect, reflect, light_screen, aurora_veil
```

Los cuatro campos nuevos (`protect`, `reflect`, `light_screen`, `aurora_veil`) son **del lado del defensor** en ambos tuples:
en `defense_modifier` se aplican al Pokémon propio, en `attack_modifier` a la copia local del rival (`def_copy`).

---

## Flujo de cálculo principal

1. El usuario configura su Pokémon en el panel principal (`mainwindow`)
2. Añade ataques defensivos en `DefenseMoveWindow` → se guardan en `turns_def` / `modifiers_def` / `thresholds_def`
3. Añade ataques ofensivos en `AttackMoveWindow` → se guardan en `turns_atk` / `modifiers_atk` / `thresholds_atk`

> El checkbox **"Activated"** del segundo atacante (`atk2_activated`) arranca **desmarcado** (7 de septiembre de 2026): lo
> normal es calcular contra un solo atacante. Como el checkbox ya nace desmarcado, `stateChanged` no se dispara, así que
> tanto `createAtk2GroupBox()` como `setAsBlank()` tienen que llamar a `activateAtk2(Qt::Unchecked)` a mano para dejar
> los controles de la pestaña "Attack #2" deshabilitados. En `createAtk2GroupBox()` la llamada va **al final**, después
> de los `setCurrentIndex` que disparan `setMove2`, porque si no ese slot vuelve a habilitar el spinbox de multi-golpe.
4. `calculate()` llama a `Pokemon::calculateEVSDistrisbution(EVCalculationInput)` en un thread separado (`QtConcurrent::run`)
5. Internamente: `resistMove` (mínimos EVs defensivos) + `koMove` (mínimos EVs ofensivos), con threads internos en `resistMoveLoopThread`
6. El resultado se muestra en `ResultWindow`

### Naturaleza automática

Si el Pokémon tiene naturaleza neutra (Hardy, Docile, Serious, Bashful, Quirky) o `AUTO_NATURE`, `calculateEVSDistrisbution` prueba las **16 naturalezas beneficiosas** (las que suben ATK, SpATK, DEF o SpDEF — excluye las que suben SPE y las neutras) y elige la mejor. La naturaleza elegida se actualiza en `*this` antes de retornar y se muestra en el resultado.

Las naturalezas que **suben SPE** (Timid, Jolly, Hasty, Naive) nunca se prueban automáticamente.

**Lax** (+Def/−SpDef) y **Gentle** (+SpDef/−Def) también están excluidas: al penalizar uno de los dos stats defensivos pueden agotar el cap de 32 SPs sin cubrir los umbrales, dando resultados peores que sus equivalentes sin penalización defensiva (Bold e Impish, Calm y Careful).

#### Criterio de selección de naturaleza (implementado en `source/pokemon.cpp`)

El criterio es **dos niveles**:

1. **Primario — maximizar cobertura mínima**: se calcula el mínimo de `def_ko_prob[0][j]` sobre todos los movimientos defensivos `j`. Una naturaleza que penaliza un stat defensivo (p.ej. Lax baja SpDef) puede agotar los 32 SPs máximos sin alcanzar el umbral requerido, dando cobertura real inferior aunque use menos SPs en total.
2. **Secundario — minimizar SPs totales**: entre naturalezas con igual cobertura mínima, se elige la que requiere menos SPs.

> **Bug histórico corregido**: el criterio original era solo "menos SPs totales", lo que causaba que el algoritmo eligiera p.ej. Lax (+Def/−SpDef) sobre Bold (+Def/−Atk) cuando había ataques físicos Y especiales, porque Lax ahorraba SPs en Def pero dejaba SpDef sin cubrir al cap de 32 SPs. El resultado mostraba 56% de resistencia a movimientos especiales en vez del 100% que daría Bold.

---

## Mecánicas implementadas

### Tera type
- `defense_modifier` y `attack_modifier` incluyen `Type tera_type` y `bool terastallized`
- Se aplica al Pokémon defensor en `resistMoveLoopThread` (get<3/4>)
- Se aplica al atacante en `koMove` (get<2/3>)
- `calculateStabModifier`: con Tera activo, STAB = ×2 si el tipo del move coincide con tera_type, ×1.5 si el move coincide con un tipo original, ×1 en otro caso
- `calculateTypeModifier`: usa `tera_type` como tipo efectivo cuando `terastallized == true`
- El resultado muestra "Tera-{Tipo} NombrePokemon" cuando está activo

### Movimientos multi-golpe

#### Arquitectura
- `Move::multi_hit_count` (campo en `include/move.hpp`, default=1): golpes que da el movimiento en un solo uso.
- `Turn::getMovesEffective()` (`source/turn.cpp`) repite cada entry del vector `multi_hit_count` veces por ciclo HKO.
- El campo se guarda en el Turn (via Move), por lo que los presets lo preservan automáticamente.

#### UI (ambas ventanas: attack y defense)
- Al seleccionar un movimiento multi-golpe aparece el spinbox **"Hits:"** junto al selector de movimiento. Se oculta para movimientos normales.
- Spinbox editable (variable hits): Bullet Seed, Icicle Spear, Pin Missile, Rock Blast, Tail Slap, Scale Shot, Water Shuriken → 2–5; Arm Thrust → 3–5; Population Bomb → 1–10.
- Spinbox visible pero desactivado (hits fijos): Double Hit/Kick, Dual Chop, Bonemerang, Gear Grind, Tachyon Cutter → 2; Surging Strikes → 3; Triple Axel → 3.
- La función helper `multiHitRange(Moves) → {min, max}` está definida como `static` al principio de `attackmovewindow.cpp` y `defensemovewindow.cpp` (duplicada).

#### Casos especiales
- **Surging Strikes**: hits fijos = 3, cada golpe es siempre crit (manejado por `isAlwaysCrit()` en `pokemon.cpp`, no por la UI).
- **Wicked Blow**: 1 golpe, siempre crit (`isAlwaysCrit()`). No tiene spinbox multi-golpe.
- **Triple Axel**: hits fijos = 3, BP escalante (20 → 40 → 60). Implementado en `Turn::getMovesEffective()` (`source/turn.cpp`): genera 3 entradas con BP hardcodeado 20/40/60, ignorando el BP del binario y el `multi_hit_count`.
- **`isAlwaysCrit()`** en `pokemon.cpp` maneja Surging Strikes y Wicked Blow.

### Daño variable (Eruption/Water Spout/Dragon Energy)
- BP = base_power × (HP_actual / HP_max), mínimo 1

### Body Press
- Usa el stat de **Defensa del propio atacante** (con sus stages) en vez de Ataque, tanto en crit como en no-crit. Implementado como rama dedicada en `calculateAttackInMove` (`source/pokemon.cpp`), antes de la rama genérica "usual phys".
- Los modificadores de **Ataque** (Choice Band, Huge Power/Pure Power, Ruin Tablets) sí se siguen aplicando, porque boostean "el stat usado en el cálculo", no específicamente el Ataque. Verificado contra Bulbapedia/Smogon.
- Los modificadores que boostean la **Defensa en sí** (Eviolite, Fur Coat, Marvel Scale, Assault Vest) **no** aplican — `getBoostedStat()` ya los excluye porque solo aplica stages, no bonus de item/habilidad, así que no hace falta lógica extra.
- Sigue siendo categoría Física a todos los efectos (Guts, Hustle, defensa del rival, etc.), solo cambia qué stat del atacante se usa como "ataque".
- **Optimizador de SPs (`koMove`, `source/pokemon.cpp`)**: por defecto esta función solo busca en el espacio Ataque/Ataque Especial, nunca toca Defensa. Para Body Press se añadió una tercera dimensión de búsqueda (SPs de Defensa) que se activa **solo** si detecta `Moves::Body_Press` en la lista de turnos ofensivos (evita triplicar el coste de búsqueda en el caso general). El resultado se guarda en el nuevo campo `AttackResult::def_ev`.
- Esta Defensa "ofensiva" se sincroniza con la búsqueda defensiva normal (`resistMove`) en ambos sentidos: si Body Press necesita más Defensa de la que el cálculo defensivo iba a asignar, se extiende `DefenseResult::def_ev` (con `Pokemon::recomputeDefenseDisplay`); si el cálculo defensivo termina asignando más Defensa de la que Body Press necesitaba (por supervivencia), se refresca el display ofensivo (`Pokemon::recomputeAttackDisplay`). Nunca se pierde la mayor de las dos.
- La selección automática de naturaleza (`calculateEVSDistrisbution`) también cuenta esta inversión de Defensa al comparar el total de SPs entre naturalezas candidatas — si no hay ningún turno defensivo configurado, la Defensa invertida por Body Press vive solo en `AttackResult::def_ev` y hay que sumarla explícitamente para que naturalezas que suben Defensa (Bold/Impish/Relaxed) puedan ganar el desempate.
- **UI**: `ResultWindow::setResultType` debe usar `AttackResult::def_ev` como fallback cuando no hay resultado defensivo real (`DefenseResult::def_ev[0] < 0`), tanto para el label "Defense EVS" como para "Remaining SPs" y el cálculo de "Def. Score" — si no, el panel muestra 0 aunque el texto del cálculo ya diga "X Def" correctamente.

### Terrenos (boost de daño)
- Implementado en `calculateTerrainModifier` (`source/pokemon.cpp`), que devuelve un valor en escala **4096**.
- Valores de **Gen 8+**: Grassy/Psychic/Electric ×5325/4096 (≈×1.3) al tipo correspondiente si el **atacante** está
  en el suelo; Misty ×0.5 a Dragón y Grassy ×0.5 a Earthquake/Bulldoze si el **defensor** está en el suelo.
- Es un modificador de **potencia base**, no de daño final: en `getDamage()` se encadena (chain 4096, como Showdown)
  con los objetos potenciadores de tipo (Charcoal, Miracle Seed… ×4915/4096) y se aplica una sola vez al BP, usando
  el tipo final del movimiento (tras *-ate / Tera Blast). El slot `TERRAIN` del `Modifier` queda siempre a 1.

> **Bug histórico corregido (21 de octubre de 2026)**: el boost de terreno estaba a ×1.5 (valor de Gen 7) y se aplicaba
> sobre el daño final. Ejemplo reportado: 30+ Atk Miracle Seed Rillaboom Wood Hammer en Grassy vs 30 HP / 32 Def Rindo
> Berry Basculegion daba 89.7–105.7% cuando el real es 174–205 (77.3–91.1%). Ahora coincide roll a roll con Showdown.

### Grassy Terrain (recuperación)
- La recuperación de HP se muestra como nota de texto en el resultado, **no** se resta del daño calculado (igual que Showdown)

### Weather Ball
- Implementado en `getDamage()` (`source/pokemon.cpp`), antes de `calculateAttackInMove`.
- Si hay clima activo (y el atacante no tiene Cloud Nine / Air Lock): BP → 100, tipo cambia según el clima:
  - Sun / Harsh Sunshine → Fire
  - Rain / Heavy Rain → Water
  - Sand → Rock
  - Snow → Ice
  - Strong Winds → Normal (pero 100 BP)
- Sin clima: Normal, 50 BP (valores del binario sin modificar).
- Al ser Fire en Sol, el move recibe automáticamente el ×1.5 de `calculateWeatherModifier` (igual con Water en Lluvia).

### Efectos de clima (Sand y Snow) sobre stats defensivos
- **Sand** (Sandstorm): +50% SpDef a Pokémon de tipo Rock. Implementado en `calculateDefenseInMove` en los branches de SpDef.
- **Snow**: +50% Def a Pokémon de tipo Ice. Implementado en `calculateDefenseInMove` en los branches de Def (incluyendo Darkest Lariat / Sacred Sword).
- Ambos efectos se suprimen si el defensor tiene Cloud Nine o Air Lock.
- Sand y Snow **no** boostean daño de tipo Rock ni Ice respectivamente (no hay boost en `calculateWeatherModifier`).

### Enum `Move::Weather` — valores completos
```
WEATHER_NONE = 0, SUN = 1, RAIN = 2, HARSH_SUNSHINE = 3,
HEAVY_RAIN = 4, STRONG_WINDS = 5, SAND = 6, SNOW = 7
```
El valor se serializa como entero en XML/saves → añadir siempre al final para no romper datos existentes.
Los combo boxes de Weather en ambas ventanas listan los 8 valores en ese orden.

### Default weather por habilidad del atacante

El clima se actualiza automáticamente en dos momentos distintos:

**1. Al abrir una ventana nueva** (`openMoveWindowDefense` / `openMoveWindowAttack` en `mainwindow.cpp`):
- Lee la habilidad directamente del combo `defending_abilities_combobox` del panel principal (NO de `selected_pokemon`, que solo existe tras pulsar Calcular y sería null).
- Llama a `setDefaultWeather(Move::Weather)` en la ventana correspondiente.
- Solo aplica al abrir; al editar un movimiento ya guardado, el clima guardado se restaura sin cambios.

**2. Al seleccionar / cambiar forma del atacante dentro de `DefenseMoveWindow`**:
- `setSpecies1`, `setForm1`, `setSpecies2`, `setForm2` comprueban la habilidad del nuevo Pokémon tras asignarla y actualizan el combo de Weather si induce clima.
- Guard obligatorio: `if( modifier_groupbox )` antes de acceder — las señales `currentIndexChanged` se disparan durante la construcción del diálogo, cuando `modifier_groupbox` aún es `nullptr` (se crea en `createDefendingGroupBox()`, llamada después de `createAtk1GroupBox()` y `createAtk2GroupBox()`). Sin el guard, crash al arrancar.
- Si el Pokémon seleccionado NO tiene habilidad de clima, el combo de Weather **no se toca** (el usuario puede haberlo puesto manualmente).

**Helper:** `MainWindow::abilityToWeather(Ability)` — método estático público en `mainwindow.hpp` / `mainwindow.cpp`, accesible desde cualquier ventana.

| Habilidad | Clima |
|-----------|-------|
| `Drought` | Sun |
| `Desolate_Land` | Harsh Sunshine |
| `Drizzle` | Rain |
| `Primordial_Sea` | Heavy Rain |
| `Delta_Stream` | Strong Winds |
| `Sand_Stream` | Sand |
| `Snow_Warning` | Snow |
| `Orichalcum_Pulse` | Sun |

**Nota:** `setDefaultWeather(Move::Weather)` en `AttackMoveWindow` actúa sobre `move_modifier_groupbox`; en `DefenseMoveWindow` actúa sobre `modifier_groupbox`.

### Habilidades con boost climático/terreno
- **Orichalcum Pulse** (Koraidon): ×1.3 en Atk en movimientos Físicos. Se activa **por defecto** (Koraidon siempre activa Sol al entrar). Solo se suprime si el clima está explícitamente en Rain, Heavy Rain o Strong Winds.
- **Hadron Engine** (Miraidon): ×1.3 en SpAtk en movimientos Especiales. Se activa **por defecto** (Miraidon siempre activa Electric Terrain al entrar). Solo se suprime si el terreno está en Grassy, Psychic o Misty.

### Habilidades defensivas implementadas

| Habilidad | Efecto en cálculo |
|-----------|------------------|
| `Shadow_Shield` / `Multiscale` | ×0.5 daño recibido al 100% HP |
| `Prism_Armor` | ×0.75 a movimientos super-efectivos |
| `Filter` / `Solid_Rock` | ×0.75 a movimientos super-efectivos |
| `Wonder_Guard` | ×0 a todo excepto super-efectivo |
| `Levitate` / `Eelevate` | Inmunidad a Tierra |
| `Heatproof` | ×0.5 al tipo Fuego |
| `Thick_Fat` | ×0.5 a Fuego e Hielo |
| `Flash_Fire` | Inmunidad al tipo Fuego |
| `Volt_Absorb` | Inmunidad al tipo Eléctrico |
| `Water_Absorb` / `Storm_Drain` | Inmunidad al tipo Agua |
| `Fluffy` | ×0.5 a físicos (contacto), ×2 a Fuego |
| `Water_Bubble` (defensa) | ×0.5 al tipo Fuego |
| `Purifying_Salt` | ×0.5 al tipo Fantasma |
| `Fur_Coat` | ×2 DEF |
| `Marvel_Scale` | ×1.5 DEF cuando tiene estado (quemado/envenenado/paralizado) |
| `Tera_Shell` | Primera vez que es golpeado al 100% HP: efectividad neutra |
| `Neuroforce` | ×1.25 en los super-efectivos del atacante (ofensiva) |

### Habilidades ofensivas implementadas

| Habilidad | Efecto en cálculo |
|-----------|------------------|
| `Huge_Power` / `Pure_Power` | ×2 ATK en ataques físicos (incl. Foul Play sobre defensor) |
| `Technician` | ×1.5 BP si BP ≤ 60 |
| `Blaze` / `Overgrow` / `Torrent` / `Swarm` | ×1.5 al tipo correspondiente a ≤33% HP |
| `Guts` | ×1.5 ATK físico cuando tiene estado |
| `Hustle` | ×1.5 ATK en físicos (sin modelar pérdida de precisión) |
| `Marvel_Scale` | ×1.5 DEF defensiva cuando tiene estado |
| `Iron_Fist` | ×1.2 BP a movimientos de puñetazo |
| `Tough_Claws` | ×1.333 BP a físicos (aproxima contacto = físico) |
| `Tinted_Lens` | ×2 daño a movimientos poco efectivos (NVE) |
| `Sharpness` | ×1.5 BP a movimientos cortantes |
| `Water_Bubble` (ataque) | ×2 a movimientos de tipo Agua |
| `Aerilate` / `Pixilate` / `Refrigerate` / `Galvanize` / `Normalize` | Convierte Normal al tipo correspondiente + ×1.2 BP |
| `Dark_Aura` / `Fairy_Aura` | ×1.33 a movimientos Siniestro/Hada (aplica si atacante **o** defensor tiene el aura) |
| `Adaptability` | STAB sube de ×1.5 a ×2 |
| `Scrappy` | Normal y Lucha golpean a Fantasma |
| `Collision_Course` / `Electro_Drift` | ×1.333 si el movimiento es super-efectivo |
| `Fire_Mane` | ×1.5 a movimientos de tipo Fuego (Mega Pyroar, Gen 10) |
| `Transistor` | ×5325/4096 (≈×1.3) a movimientos de tipo Eléctrico (Regieleki, legal desde M-D) |
| `Dragons_Maw` | ×1.5 a movimientos de tipo Dragón (Regidrago, legal desde M-D) |

### Habilidades de campo (Ruin abilities) + Helping Hand

Las Ruin abilities son efectos de campo activos mientras el Pokémon correspondiente esté en el campo; reducen el stat de todos los **demás** Pokémon un 25%.

| Habilidad | Stat afectado | Dónde se aplica |
|-----------|---------------|-----------------|
| `Sword_of_Ruin` (Chien-Pao) | −25% DEF del defensor | `calculateDefenseInMove` (todos los branches físicos) |
| `Beads_of_Ruin` (Ting-Lu) | −25% SpDef del defensor | `calculateDefenseInMove` (todos los branches especiales) |
| `Tablets_of_Ruin` (Wo-Chien) | −25% ATK del atacante | `calculateAttackInMove` (físicos, excluye Foul Play) |
| `Vessel_of_Ruin` (Chi-Yu) | −25% SpAtk del atacante | `calculateAttackInMove` (especiales) |

**Helping Hand**: ×1.5 al daño del movimiento del atacante, aplicado en `calculateOtherModifier`.

Estos efectos se almacenan como flags en la clase `Pokemon` (`ruin_sword`, `ruin_beads`, `ruin_tablets`, `ruin_vessel`, `helping_hand`) y se setean desde los modifier tuples antes de cada llamada a `getKOProbability`:
- `defense_modifier` get<5/6>: sword_of_ruin, beads_of_ruin (setter en defensor); get<7/8/9>: tablets, vessel, helping_hand (setter en atacante — se aplican reconstruyendo el Turn con una copia del atacante en `resistMoveLoopThread`)
- `attack_modifier` get<4/5/6/7/8>: tablets, vessel, sword, beads, helping_hand (tablets/vessel/helping_hand en atacante; sword/beads en copia local del defensor dentro de `koMove`)

**Nota sobre Foul Play y Tablets of Ruin**: Foul Play usa el ATK del **defensor**, no del atacante, por lo que Tablets of Ruin (que reduce el ATK del atacante) no se aplica en Foul Play. Esto es correcto mecánicamente.

**UI**: Ambas ventanas exponen los mismos 5 checkboxes en su sección "Modifiers:" (Field:):
- `DefenseMoveWindow`: Tablets (−25% Atk), Vessel (−25% SpAtk), Sword (−25% Def), Beads (−25% SpDef), Helping Hand (×1.5)
- `AttackMoveWindow`: ídem

### Pantallas, Protect y Unseen Fist

> Añadidos el **7 de septiembre de 2026**.

Son cuatro flags del lado del **defensor**, guardados en la clase `Pokemon` (`protect`, `reflect`, `light_screen`,
`aurora_veil`) y seteados desde los tuples de modificadores antes de cada `getKOProbability`.

| Modificador | Efecto | Dónde se aplica |
|-------------|--------|-----------------|
| `Reflect` | ×2732/4096 (≈0.667) al daño **físico** recibido | `calculateOtherModifier` |
| `Light_Screen` | ×2732/4096 al daño **especial** recibido | `calculateOtherModifier` |
| `Aurora_Veil` | ×2732/4096 a físico **y** especial | `calculateOtherModifier` |
| `Protect` | daño 0 (los 16 rolls a cero) | `getDamage`, antes de cualquier otro cálculo |

- El multiplicador de las pantallas es el de **dobles** (2732/4096), no el de singles (0.5): esta calculadora solo
  contempla VGC. Un **golpe crítico** y la habilidad **Infiltrator** atraviesan las tres pantallas.
- **Protect** bloquea el movimiento por completo salvo que el atacante tenga **Unseen Fist** y el movimiento haga
  contacto. Como en el resto del fichero (p.ej. Fluffy), el contacto se aproxima con "categoría Física". Los
  movimientos que ignoran Protect por sí mismos (Feint, Phantom Force…) no están modelados.
- **`Unseen_Fist` (índice 275)** se añadió al enum `Ability` y a `db/abilities.txt` para esta funcionalidad, y se
  parcheó en `personal_species.bin` para las cuatro formas de Urshifu (#892), que tenían `No Ability` (0).

### Objetivos de HP ("Optimize HP for:")

> Añadido el **11 de diciembre de 2026**.

Grupo de checkboxes en el panel del Pokémon propio (`mainwindow`, a la derecha de "Already assigned SPs"). Cada uno
pide que el **HP final** caiga en una cifra concreta. Se guardan como bitmask `HPGoal` (`include/pokemon.hpp`) en
`EVCalculationInput::hp_goals` → `Pokemon::hp_goals`.

| Checkbox | HP buscado | Motivo |
|----------|-----------|--------|
| Substitute | 4n+1 | Sustituto cuesta floor(HP/4) y exige HP > coste: con 4n+1 se pueden poner 4 seguidos (con 4n, 3) |
| Leftovers | 16n | No se pierde HP por redondeo en la cura de 1/16 |
| Sitrus vs Super Fang | par | Super Fang / Ruination dejan exactamente el 50% → se activa la Sitrus |
| Grassy Terrain | 16n | Igual que Leftovers |
| Burn | 16n−1 | El daño de 1/16 se redondea lo más a la baja posible |
| Leech Seed | 8n−1 | El daño de 1/8 se redondea lo más a la baja posible |

- `Pokemon::hpGoalsMet(goals, hp)` devuelve el subconjunto de objetivos que cumple un HP.
- `resistMoveLoop(..., applyHPGoals=true)` solo explora los SPs de HP cuyo HP cumple **el máximo número** de objetivos
  alcanzable (así, objetivos incompatibles como Substitute + Leftovers se resuelven eligiendo el más barato de los dos),
  y en esa pasada no usa el fallback de tolerancia de rolls.
- `resistMove` hace primero esa pasada; si no hay ningún spread que sobreviva cumpliendo los objetivos, repite la
  búsqueda normal sin ellos y marca `DefenseResult::hp_goals_dropped` (la supervivencia manda).
- `ResultWindow` muestra el HP final y ✓/✗ por objetivo marcado (`hp_goals_label`).
- Solo afectan al **número** de HP: no añaden daño de quemadura/Drenadoras ni curas al cálculo multi-turno.
- Si no hay ataques defensivos, el HP no se optimiza (el resultado lo indica).


- **`Huge_Power`/`Pure_Power`**: solo aplica ×2 al **atacante** en ataques físicos normales. En **Foul Play** aplica al **defensor** (correcto, porque Foul Play usa el ATK del defensor). En Photon Geyser, solo afecta a la rama de ATK, no a la de SpATK.
- **`Dark_Aura`/`Fairy_Aura`**: verifican tanto `theAttacker.getAbility()` como `getAbility()` (defensor); antes solo chequeaba al defensor.
- **`Orichalcum_Pulse`/`Hadron_Engine`**: lógica invertida — activos por defecto, suprimibles. Ver sección anterior.

---

## Convenciones de código

- Los enums nuevos (movimientos, etc.) se **añaden al final** del enum existente para preservar los índices binarios
- Los campos `get<0>`, `get<1>`, etc. en tuples corresponden al orden documentado en el typedef (`include/pokemon.hpp`)
- El Pokémon defensor recibe su Tera y los flags de Ruin ANTES de llamar a `getKOProbability` en todos los loops de cálculo
- Para las Ruin abilities del defensor en `koMove`, se usa una copia local (`def_copy`) para no mutar el vector `const theDefendingPokemon`
- `abort_calculation` es un campo de instancia en `Pokemon`; al clonar el Pokémon para el auto-nature, el abort se detecta entre naturalezas (no mid-nature)
- **Sentinels de error en `DefenseResult`/`AttackResult` (`-1`, `-2`, `-3`, `-4`) nunca deben pasarse directamente a `setEV()`**: `setEV` recibe un `uint8_t`, así que un `int` negativo se convierte por desbordamiento en un valor gigante (p. ej. `-3` → `253`). Antes de usar `hp_ev[i]`/`def_ev[i]`/`spdef_ev[i]`/`atk_ev[i]`/`spatk_ev[i]` en un `setEV`, comprobar siempre `>= 0`. Este bug ya existía en `calculateEVSDistrisbution` (rama `PRIORITY_DEFENSE`) sin causar síntomas visibles porque el valor corrupto solo alimentaba una resta de `unsigned int` que desbordaba hacia un presupuesto gigante (inofensivo); se hizo visible al añadir la búsqueda de Defensa de Body Press en `koMove`, porque esa búsqueda usa el valor como **límite inferior de un bucle**, y con un "suelo" de 253 el bucle nunca llega a ejecutarse (253 no es menor que 33) → la calculadora reporta "no existe spread posible" aunque sí exista. Moraleja: un valor corrupto puede quedar "silenciosamente inofensivo" durante mucho tiempo hasta que otro cambio lo usa de una forma más estricta (como límite de bucle en vez de como sumando).

---

## Ordenación alfabética de los combo boxes (GUI)

Todos los combo boxes de datos de modelo (especies, movimientos, habilidades, ítems, tipos, naturalezas) muestran sus ítems **ordenados alfabéticamente**. El índice visual del combo ≠ índice del enum; el índice original se guarda en `Qt::UserRole`.

### Helpers en `MainWindow` (`include/gui/mainwindow.hpp` + `source/gui/mainwindow.cpp`)

```cpp
static void populateSortedComboBox(QComboBox* combo, const std::vector<QString>& names);
static void setComboByOriginalIdx(QComboBox* combo, int originalIdx);
```

- **`populateSortedComboBox`**: ordena (case-insensitive) los ítems y asigna `Qt::UserRole = índice_original` a cada uno.
- **`setComboByOriginalIdx`**: busca el ítem con el `UserRole` deseado y llama a `setCurrentIndex`. Usar siempre en lugar de `setCurrentIndex(enum_val)` en combos ordenados.

### Reglas de uso

- **Leer valor**: `combo->currentData(Qt::UserRole).toInt()` en lugar de `currentIndex()`.
- **Escribir valor desde modelo** (al cargar especie, preset, edición): `setComboByOriginalIdx(combo, enum_val)`.
- **Naturalezas**: Hardy (índice original 0, neutra) es la selección por defecto. "Auto" se añade al final con `UserRole = natures_names.size()` (25). Al resetear, usar `setComboByOriginalIdx(natures_combo, 0)` para volver a Hardy.
- **Ítems**: None (índice original 0) es la selección por defecto. Al resetear, usar `setComboByOriginalIdx(items_combo, 0)` para volver a None.
- **No ordenados** (dejar con `currentIndex()` normal): formas, weather, terrain, categoría de movimiento, target (Single/Double).
- Los helpers se llaman desde las ventanas hija como `MainWindow::populateSortedComboBox(...)` y `MainWindow::setComboByOriginalIdx(...)`.

---

## Scripts de mantenimiento

### `tools/build_db.py`
Regenera los binarios desde datos de pokemon-showdown. Requiere clon local de pokemon-showdown.
```bash
python tools/build_db.py --showdown <ruta-showdown> --project .
```

### `tools/download_sprites.py`
Descarga sprites de Smogon para Pokédex #808–#1025 y actualiza `resources.qrc`.
```bash
python tools/download_sprites.py
```

### `tools/download_form_sprites.py`
Descarga sprites de **formas alternativas** (regionales, Mega, G-Max, formas competitivas Gen 8–9, etc.) desde Smogon/PS y actualiza `resources.qrc`. Contiene un diccionario `FORMS` con ~120 entradas mapeando `(dex, form_index) → nombre_sprite`.
```bash
python tools/download_form_sprites.py
```
- Fuentes: `smogon.com/forums/media/minisprites/` (primario) y `play.pokemonshowdown.com/sprites/gen5/` (fallback).
- Solo descarga los que no existen; salta los ya presentes.
- Después de ejecutarlo, recompilar para incluir los nuevos sprites en el ejecutable.

---

## Añadir movimientos nuevos

1. Añadir entrada al final del enum `Moves` en `include/moves.hpp`
2. Añadir nombre al final de `db/moves.txt`
3. Añadir entrada binaria (8 bytes) al final de `db/personal_moves.bin`:
   ```python
   import struct
   entry = struct.pack('<H', base_power) + bytes([type_idx, category, is_spread]) + struct.pack('<H', 0) + bytes([0])
   ```
4. Recompilar

Los tres ficheros deben tener siempre el **mismo número de entradas**.

---

## Cambios para Pokémon Champions (Gen 10)

### Sistema de stat points (SPs)
- Los EVs clásicos se reemplazaron por **Stat Points (SPs)**
- Cada SP suma +1 al stat directamente (antes: 4 EVs = +1)
- Máximo por stat: **32 SPs** (antes: 252 EVs)
- Pool total: **66 SPs** repartidos entre los 6 stats (antes: 510 EVs / 192 en cálculo interno)
- Fórmula nueva: `HP = floor((base×2 + 31) × 50/100) + 60 + SP`
- Fórmula stats: `stat = floor((floor((base×2 + 31) × 50/100) + 5 + SP) × nature)`
- Los IVs están fijados a 31 y el nivel a 50 (Champions los fuerza)
- En la GUI los spinboxes tienen rango **0–32** en todos los sitios (mainwindow, attackmovewindow, defensemovewindow)
- En el cálculo interno: `MAX_EVS = 66`, `MAX_EVS_SINGLE_STAT = 32`

### Cambios de movimientos (Champions)
| Movimiento | BP anterior | BP nuevo |
|-----------|-------------|---------|
| Beak Blast | 100 | 120 |
| Fire Lash | 80 | 90 |
| First Impression | 90 | 100 |
| Night Daze | 85 | 90 |
| Spirit Shackle | 80 | 90 |
| Trop Kick | 70 | 85 |
| Infernal Parade | 50 | 65 |
| Mountain Gale | 80 | 120 |

### Movimientos que ahora son Slice (Sharpness)
Dragon Claw, Shadow Claw, Dire Claw (añadidos a `isSlicingMove()` en `pokemon.cpp`)

### Nuevas Mega Evoluciones (Champions/Legends ZA)
La base de datos (`personal_species.bin`) incluye las nuevas Megas de Champions. Fueron añadidas mediante el script `build_db.py` más adiciones manuales:
- **Mega Eelektross** (#604-1): Electric, HP/Atk/Def/SpA/SpD/Spe = 85/145/80/135/90/80. Habilidad: **Eelevate** (índice 274 — nueva habilidad Gen 10).
- **Mega Falinks** (#870-1): Fighting, 65/135/135/70/65/100. Habilidad: **Defiant** (índice 128).
- **Mega Floette** (#670-2): Fairy, HP/Atk/Def/SpA/SpD/Spe = 74/85/87/155/148/102 (BST=651). Forma 2 de Floette (form index 2 en binario, entry 1243). La forma 1 (#670-1) es Floette-E (AZ's Floette, BST=551). Habilidad: Fairy_Aura (índice 187 en `abilities.hpp`).

#### Habilidades añadidas en Champions 1.1.0 (11 Megas nuevas)
Las siguientes megas ya existían en el binario pero sin habilidad correcta asignada. Actualizadas en junio 2026:

| Mega | # Pokédex | Forma | Habilidad | Índice |
|------|-----------|-------|-----------|--------|
| Mega Raichu X | #26-2 | form 2 | Electric_Surge | 226 |
| Mega Raichu Y | #26-3 | form 3 | No_Guard | 99 |
| Mega Staraptor | #398-1 | form 1 | Contrary | 126 |
| Mega Scolipede | #545-1 | form 1 | Shell_Armor | 75 |
| Mega Scrafty | #560-1 | form 1 | Intimidate | 22 |
| Mega Eelektross | #604-1 | form 1 | Eelevate | 274 |
| Mega Pyroar | #668-1 | form 1 | Fire_Mane | 273 |
| Mega Malamar | #687-1 | form 1 | Contrary | 126 |
| Mega Barbaracle | #689-1 | form 1 | Tough_Claws | 181 (ya correcto) |
| Mega Dragalge | #691-1 | form 1 | Regenerator | 144 |
| Mega Falinks | #870-1 | form 1 | Defiant | 128 |

#### Nuevas habilidades Gen 10 (añadidas al enum y abilities.txt)
- **Fire_Mane** (índice 273): habilidad de Mega Pyroar. Boost ×1.5 a todos los movimientos de tipo Fuego del atacante. Implementada en `calculateOtherModifier` en `source/pokemon.cpp`.
- **Eelevate** (índice 274): habilidad de Mega Eelektross. Combina Levitate (inmunidad a Tierra, excluye de grounded checks) + Beast Boost (KO → +1 al stat más alto; este efecto no aplica al cálculo de spreads). Implementada como alias de Levitate en los tres puntos donde se verifica inmunidad a Tierra en `source/pokemon.cpp`.

Los sprites de todas las Megas Champions están en `db/sprites/` + `resources.qrc` en formato **40×30 px** (igual que todos los demás). Fuente primaria: **Smogon minisprites** (`smogon.com/forums/media/minisprites/{name}.png`). Para los que Smogon aún no tiene (26-2, 26-3, 448-2), se redimensionan desde los 120×120 de Serebii. El script `tools/fix_mega_sprites.py` automatiza esto: detecta sprites con tamaño incorrecto, descarga el minisprite correcto de Smogon/PS, y redimensiona como fallback.

**Referencia de sprites Champions en Serebii** (solo para descarga inicial, luego redimensionar con el script): `https://www.serebii.net/pokemonhome/pokemon/small/NNN-m.png` donde NNN es el número de Pokédex con ceros. Para Z-variants: `-mz.png`. Para variantes X/Y: `-mx.png`, `-my.png`.

### Habilidades en el binario para formas Mega
Cuando una forma Mega tiene la habilidad incorrecta en el binario, hay que parchearlo directamente con Python:
```python
import struct
POKEMON_OFFSET = 84; FORM_OFFSET = 28; ABILITY_OFFSET = 8
with open('db/personal_species.bin', 'rb') as f: data = bytearray(f.read())
dex = 670  # número de Pokédex
form_ptr = struct.unpack_from('<H', data, POKEMON_OFFSET * dex + FORM_OFFSET)[0]
form_num = 2  # 1=primera forma alterna, 2=segunda, etc.
off = (form_ptr + form_num - 1) * POKEMON_OFFSET + ABILITY_OFFSET
struct.pack_into('<H', data, off, 187)  # 187 = Fairy_Aura
with open('db/personal_species.bin', 'wb') as f: f.write(data)
```
**Caso real corregido**: Mega Floette (#670-2) tenía `Flower_Veil` (166) en lugar de `Fairy_Aura` (187) — parcheado en el binario.

---

## Filtro por formato / regulación (GUI)

> Añadido el **7 de septiembre de 2026** (M-A/M-B). Los rosters y las listas de objetos se capturaron de
> Serebii y RotomPicks ese mismo día, con Regulation M-B todavía vigente (terminaba el 9 de septiembre de
> 2026). **Regulation M-C añadida el 9 de septiembre de 2026**, el mismo día en que entró en vigor
> (9 de septiembre de 2026 - 2 de diciembre de 2026), roster capturado de
> `serebii.net/pokemonchampions/rankedbattle/regulationm-c.shtml`. **Regulation M-D añadida el 2 de diciembre
> de 2026**, el día en que entró en vigor (2 de diciembre de 2026 - 3 de marzo de 2027), roster capturado de
> `serebii.net/pokemonchampions/rankedbattle/regulationm-d.shtml`.

El combo **"Format:"** en la parte superior de la ventana principal decide qué especies, qué formas y qué objetos ofrece **toda** la aplicación. Opciones (listadas de más nueva a más antigua):

| Opción | Contenido |
|--------|-----------|
| `Champions Reg. M-D` | **Por defecto.** 254 especies / 362 combinaciones especie-forma, 45 de los 56 objetos |
| `Champions Reg. M-C` | 231 especies / 330 combinaciones especie-forma, 41 de los 56 objetos |
| `Champions Reg. M-B` | 208 especies / 298 combinaciones especie-forma, 40 de los 56 objetos |
| `Champions Reg. M-A` | 186 especies / 260 combinaciones especie-forma, 39 de los 56 objetos |
| `National Dex` | Sin filtro: los 1025 Pokémon, todas las formas y los 55 objetos (comportamiento histórico) |

### Módulo `Regulation`

`include/regulation.hpp` + `source/regulation.cpp`. Clase sin dependencias de Qt con estado estático:

```cpp
Regulation::getCurrent() / setCurrent(Format)
Regulation::isFormLegal(dex, form)      // (especie, forma) exacta
Regulation::isSpeciesLegal(dex)         // al menos una forma legal
Regulation::getFirstLegalForm(dex)      // -1 si la especie está prohibida
Regulation::isItemLegal(item_index)     // índice del enum Items
```

Las tablas son arrays estáticos ordenados de `(dex << 8) | form` (`std::binary_search`). **M-B es aditiva sobre M-A**: `CHAMPIONS_MA_FORMS` contiene el roster completo de M-A y `CHAMPIONS_MB_NEW_FORMS` solo los 38 añadidos (22 especies + 16 Megas). **M-C es aditiva sobre M-B**: `CHAMPIONS_MC_NEW_FORMS` añade 32 combinaciones especie-forma más (23 especies nuevas + las formas "Mega X Z" de Absol/Garchomp/Lucario, cuya Mega clásica ya era legal desde M-A). **M-D es aditiva sobre M-C**: `CHAMPIONS_MD_NEW_FORMS` añade 32 combinaciones más (23 especies nuevas, entre ellas los primeros sub-legendarios: Regis, Latias/Latios, Heatran y el trío Espadas de la Justicia; las Megas de Latias/Latios/Heatran; las 3 formas de Tatsugiri con sus 3 Megas; y Greninja Battle Bond, forma 1). El índice de forma es el mismo que usa `personal_species.bin`, así que las Mega Evoluciones son formas alternativas normales — prohibir Mega Lucario Z / Mega Garchomp Z (legales por fin en M-C) consistía simplemente en no listar esa forma en M-A/M-B.

> **Bug histórico corregido al añadir M-C**: `MainWindow::isGMaxForm` (`source/gui/mainwindow.cpp`) tenía
> `{448,2}` hardcodeado como forma G-Max, pero esa forma es en realidad Mega Lucario Z. Mientras esa forma
> era ilegal en todas las regulaciones daba igual (`populateFormCombo` la descarta por las dos razones a la
> vez), pero al legalizarla en M-C `isGMaxForm` seguía ocultándola del combo de formas silenciosamente. Se
> quitó `{448,2}` del set `gmax_forms`; esto también corrige National Dex, donde esa forma llevaba tiempo
> oculta sin motivo real (Lucario no tiene G-Max en el juego real).

> **Mapeo de formas de M-D**: Tatsugiri (#978) en el binario sigue el orden de `pokedex.ts`: 0 Curly, 1 Droopy,
> 2 Stretchy, 3 Curly-Mega, 4 Droopy-Mega, 5 Stretchy-Mega (iconos Serebii `978`, `-d`, `-s`, `-m`, `-md`, `-ms`).
> El sprite `978-4.png` era en realidad el de Curly-Mega (el script `fix_mega_sprites.py` lo mapeaba mal); se
> sustituyó por Droopy-Mega y se añadieron `978-3.png` y `978-5.png` (minisprites de Smogon, 32×28, centrados sin
> reescalar en un lienzo transparente de 40×30). Greninja Battle Bond aparece en Serebii con el icono `658.png`
> sin sufijo pero etiquetado "(Battle Bond)": es la forma 1 del binario (stats idénticos a la base, habilidad
> Battle Bond).
>
> **Habilidades parcheadas en `personal_species.bin` para M-D** (slot 0): Mega Heatran (#485-1) → Water
> Compaction (195), según Serebii y Showdown; Mega Tatsugiri (#978-3/4/5) → Special Order (276); Regieleki →
> Transistor (277); Regidrago → Dragon's Maw (278). Regieleki y Regidrago tenían `No Ability` (0).
> Ojo: el índice de una habilidad es **línea de `abilities.txt` − 1** (Water Compaction está en la línea 196).

### Identificar el índice de forma correcto a partir de Serebii

El roster de una regulación en Serebii (`.../rankedbattle/regulationm-X.shtml`) solo muestra nombres de especie
en texto plano — dos filas con el mismo nombre (p.ej. "Persian" dos veces) no dicen por sí solas si son dos
formas distintas o una fila duplicada por un artefacto de scraping. La señal fiable es el **atributo `src` de
cada `<img>` de icono** (`/pokedex-champions/icon/NNN[-suf].png`), extraído con JavaScript en el navegador
(`document.querySelectorAll('img')` filtrando por esa ruta) en vez de con extracción de texto. Los sufijos
observados en M-C: `-a` Alola (Persian), `-m` Mega (Salamence, Golisopod, Baxcalibur), `-mz` Mega Z (Absol,
Garchomp, Lucario), `-l` Low Key (Toxtricity), `-f` Indeedee-F. Sin sufijo = forma base. Cada sufijo distinto
en la página corresponde a una fila que sí hay que añadir a la tabla; nombres repetidos sin sufijo distinto
(p.ej. "Squawkabilly" listado dos veces en el texto plano pero con un único `931.png` sin sufijo) son ruido del
scraper, no formas nuevas.

Para traducir el sufijo al índice de forma de `personal_species.bin`, cuidado con el byte "número total de
formas" (offset 32): no es fiable tomarlo como "número de formas alternativas reales" sin más — en varios
casos (Ninetales, Raichu, Floette, Eelektross) ese byte cuenta una forma de más porque la tabla maestra de
formas es contigua entre especies y el byte se pasa por uno, "robando" la primera forma de la siguiente especie
en la tabla (verificado comparando esos stats sobrantes con los de la especie siguiente: p.ej. la "forma 2" de
Ninetales en el binario son en realidad los base stats de Diglett-Alola). En otros casos (Toxtricity,
Squawkabilly) el byte sí es exacto y las formas "de más" son formas reales de la propia especie (Gmax,
variantes de color) que la GUI ya oculta con otro mecanismo (`isGMaxForm`). La forma fiable de resolverlo sin
ambigüedad es comprobar qué sprites ya existen en `resources.qrc` (`grep 'db/sprites/DEX-'`) — si ya hay un
`DEX-1.png`, esa forma 1 ya está pensada para uso en la GUI y su índice es de fiar; si no existe ningún sprite
para la forma nueva (caso de Mega Baxcalibur, `998-1.png` no existía y hubo que descargarlo), hay que añadirlo
tú mismo antes de dar la forma por terminada.

### Objetos

> `Normal_Gem` añadido el **9 de septiembre de 2026**, en la misma sesión que el roster de Regulation M-C.

De los 56 objetos del programa, Champions **no** tiene (hasta M-C): Assault Vest, Choice Band, Choice Specs, Booster Energy, Clear Amulet, Covert Cloak, Loaded Dice, Mirror Herb, Punching Glove, Eviolite y las bayas de confusión (Aguav, Figy, Iapapa, Mago, Wiki). **Life Orb** no existe en M-A y se añadió en M-B (junto con Big Root, Damp Rock, Expert Belt, Heat Rock, Icy Rock, Iron Ball, Light Clay, Metronome, Muscle Band, Shed Shell, Smooth Rock, Wide Lens, Wise Glasses y Zoom Lens, ninguno de los cuales está modelado todavía). **Normal Gem** no existe hasta M-B y se añadió en M-C — es el único de los 12 objetos nuevos de M-C con efecto modelable en esta calculadora (los otros 11 se documentan como pendientes más abajo). **M-D** añade 8 objetos: **Choice Band, Choice Specs, Assault Vest y Mirror Herb**, que ya existían en el enum y ahora pasan a ser legales (en `isItemLegalInMA` están en un bloque propio "added later, in Regulation M-D"), y Toxic Orb, Flame Orb, Weakness Policy y Adrenaline Orb, que **no** se añadieron (ver Pendientes).

`Items::Normal_Gem` (añadido al final del enum, tras `Leftovers`, para no romper los valores existentes) da ×1.3 a los movimientos de tipo Normal del propio atacante — implementado en `calculateOtherModifier` (`source/pokemon.cpp`), junto al ×1.3 de Life Orb. En el juego real la gema se consume tras el primer golpe que boostea; esta calculadora no modela consumo de objetos entre golpes/turnos, así que el ×1.3 se aplica sin condición — una aproximación exacta para el caso de uso típico (calcular un 1HKO o el primer golpe), pero optimista si se configura un ataque Normal en un turno posterior al primero dentro de un cálculo multi-turno.

### Puntos de enganche en la GUI

- `MainWindow::populateSortedSpeciesComboBox` / `populateSortedItemsComboBox` — variantes filtradas de `populateSortedComboBox`; **usar siempre estas** en combos de especie o de objeto (mainwindow, attackmovewindow ×1, defensemovewindow ×2 de cada).
- `MainWindow::populateFormCombo` — descarta además las formas ilegales (ya descartaba las G-Max).
- `MainWindow::populateFormComboAndSelectFirst` — rellena el combo de formas y fuerza la señal `currentIndexChanged` para que el slot `setForm*` refresque sprite, tipos, habilidad y clima. **La primera forma legal no siempre es la base**: en Champions, Floette (#670) solo tiene legales la forma 1 (Eternal Flower) y la 2 (Mega). Por eso los slots `setSpecies*` ya no duplican esa lógica: delegan por completo en `setForm*`.
- `MainWindow::applyRegulationLists()` — repuebla los combos de especie/objeto de las tres ventanas conservando la selección anterior si sigue siendo legal. `DefenseMoveWindow::refreshRegulationLists()` y `AttackMoveWindow::refreshRegulationLists()` hacen lo propio en las ventanas hija.
- `MainWindow::setRegulation(int)` — slot del combo: cambia el formato, hace `clearAll()` (los ataques configurados apuntan a Pokémon/objetos del formato anterior) y llama a `applyRegulationLists()`.

### Mecánicas visibles según el formato

> Añadido el **7 de septiembre de 2026**.

Las regulaciones de Champions no tienen Terastalización, ni Movimientos Z, ni las Treasures of Ruin, así que
`DefenseMoveWindow::applyRegulationVisibility()` y `AttackMoveWindow::applyRegulationVisibility()` **ocultan**
esos controles mientras haya un formato Champions seleccionado, y los **resetean** al ocultarlos (Tera type a
Typeless, checkboxes a false) para que un valor viejo no se cuele en un cálculo. En National Dex se muestra todo.

Los modificadores que sí aplican en Champions —y que por tanto están siempre visibles en ambas ventanas— son:
Weather, Terrain, Protect, Helping Hand, Friend Guard, Reflect, Light Screen y Aurora Veil. Los cuatro últimos
más Protect viven en una fila propia etiquetada **"Side:"**, debajo de la fila "Field:" de las Ruin.

`Regulation::isChampions()` distingue los dos formatos Champions de National Dex. Ambas ventanas llaman a
`applyRegulationVisibility()` al final de su constructor y desde `refreshRegulationLists()`, que a su vez se
invoca desde `MainWindow::applyRegulationLists()` cada vez que cambia el combo "Format:".

Para poder ocultar las filas de `QFormLayout` (Qt 5 no tiene `setRowVisible`, es de Qt 6.4), las etiquetas de
Tera Type / Terastallized / Z / Ruin se crean ahora como `QLabel` con `setObjectName` y se pasan a `addRow`,
de modo que `findChild<QLabel*>` puede alcanzarlas.

### Presets y cálculos guardados

Ni los presets XML ni `SavedCalculation` almacenan el formato. Como `setComboByOriginalIdx` no hace nada si el índice buscado no está en el combo, cargar datos de otro formato cargaría silenciosamente un Pokémon distinto. Para evitarlo, `MainWindow::switchToNationalDexIfIllegal(dex, form, item)` cambia el formato a National Dex (sin pasar por el slot, para no borrar lo que se está cargando) cuando detecta algo fuera del formato actual. Se llama desde `restoreFromSavedCalc` (Pokémon propio + todos los turnos) y desde `solveMovePreset`.

### Actualizar el roster a una regulación nueva

Serebii publica un roster por regulación en `https://www.serebii.net/pokemonchampions/rankedbattle/regulationm-X.shtml`. Los iconos de esa página (`/pokedex-champions/icon/NNN[-suf].png`) identifican especie y forma; los sufijos son `-m` Mega, `-mx`/`-my` Mega X/Y, `-a` Alola (o Tauros Aqua), `-g` Galar, `-h` Hisui, `-p`/`-b` Tauros Paldea Combat/Blaze, `-e` Floette Eternal. Para traducirlos al índice de forma del binario, el orden de formas coincide con el de `pokedex.ts` de pokemon-showdown filtrado como hace `tools/build_db.py` (se verificó comparando los base stats de cada forma con el binario). Las listas de objetos legales se contrastaron con RotomPicks (`rotompicks.com/en/m-a/items/` y `rotompicks.com/en/items/`).

---

## Almacenamiento de datos del usuario (presets y saved calcs)

Los presets (`presets.xml`) y los cálculos guardados (`saves.xml`) se escriben en el **directorio de datos por usuario** del sistema operativo, no junto al ejecutable:

| Plataforma | Ruta |
|-----------|------|
| macOS | `~/Library/Application Support/VGCSpreader/` |
| Windows | `%APPDATA%/VGCSpreader/` |

El nombre de la carpeta viene de `QCoreApplication::setApplicationName("VGCSpreader")` en `source/main.cpp` — **no cambiarlo**, o los usuarios perderían de vista sus datos.

Toda ruta de fichero de usuario pasa por el helper:
```cpp
static std::string MainWindow::userDataFilePath(const QString& theFileName);
```
que resuelve `QStandardPaths::AppDataLocation`, crea el directorio si no existe (`QDir::mkpath`) y devuelve la ruta absoluta. Los seis puntos de acceso (`SaveFile`/`LoadFile` de `xml_preset` y `xml_saves` en `mainwindow.cpp`, más `presetwindow.cpp` y `savedcalcwindow.cpp`) lo usan siempre.

Como los datos viven fuera del `.app` / de la carpeta de instalación, **sobreviven a las actualizaciones**.

> **Bug histórico corregido**: antes se usaban rutas relativas (`"presets.xml"`, `"saves.xml"`), resueltas contra el directorio de trabajo del proceso. En macOS, al abrir el `.app` desde Finder el CWD es `/`, así que la escritura fallaba silenciosamente y **nunca se guardaba nada**; en Windows caían junto al `.exe` y se perdían al reemplazar la carpeta en cada actualización.

El helper también **migra una sola vez** los ficheros que dejaron versiones antiguas: si el fichero no existe todavía en el directorio nuevo, lo busca en el directorio de trabajo y en `QCoreApplication::applicationDirPath()` y lo copia.

---

## Roll de daño y umbral por movimiento

### Mecánica del roll

Cada ataque genera 16 valores de daño posibles (multiplicadores del 85/100 al 100/100 en pasos de 1/100). `getDamage()` los calcula todos; `getKOProbability()` devuelve qué porcentaje de esos 16 rolls resultan en KO (escala 0–100, donde 0 = ningún roll mata = sobrevive el 100%).

### Umbral configurable por movimiento

El usuario puede especificar, para cada movimiento añadido, qué porcentaje de rolls quiere cubrir:

- **Defensivo** (`DefenseMoveWindow`): combo **"Survive:"** — desde "100% (all rolls)" (default, busca spread que sobreviva el peor roll) hasta "50% (8/16)" (acepta que la mitad de los rolls maten).
- **Ofensivo** (`AttackMoveWindow`): combo **"KO:"** — desde "100% (all rolls)" (default, busca spread que mate con el mejor roll) hasta "50% (8/16)".

Los valores disponibles son los 9 umbrales significativos en pasos de 1/16: 100%, 93.75%, 87.5%, 81.25%, 75%, 68.75%, 62.5%, 56.25%, 50%.

### Flujo de datos

```
DefenseMoveWindow::getRollThreshold()  → MainWindow::thresholds_def[i]
AttackMoveWindow::getRollThreshold()   → MainWindow::thresholds_atk[i]
                                             ↓
                              EVCalculationInput::def_roll_thresholds
                              EVCalculationInput::atk_roll_thresholds
                                             ↓
                              Pokemon::def_roll_thresholds  (vector<float>)
                              Pokemon::atk_roll_thresholds  (vector<float>)
```

### Uso en el cálculo

- `resistMoveLoopThread`: rechaza un spread si `ko_prob > def_roll_thresholds[i]` (antes fijo `> 0`).
- `resistMoveLoop` (fallback): umbral base es `def_roll_thresholds[i]`, sobre el que se aplica la tolerancia incremental.
- `koMove`: rechaza si `ko_prob < atk_roll_thresholds[i]` (antes fijo `< 100`).
- `koMove` (fallback): umbral base es `atk_roll_thresholds[i]`, restando la tolerancia incremental.
- Si el vector está vacío o el índice supera su tamaño, se usa el default seguro (0.0 defensivo, 100.0 ofensivo).

### Comportamiento en edición y borrado

- Al editar un movimiento ya añadido (`openMoveWindowEditDefense/Attack`), el combo se restaura al valor guardado.
- Al borrar una fila de la tabla, el threshold se elimina del vector en el índice correspondiente.
- `clearAll()` limpia ambos vectores junto con el resto.

> **Nota**: los presets XML y las partidas guardadas (`SavedCalculation`) no almacenan el roll threshold — al cargarlos se usa el default (100%).

---

## Recuperación al final de turno (EOT) en cálculo multi-turno

### Arquitectura

La función `recursiveDamageCalculation` en `source/pokemon.cpp` aplica efectos de fin de turno entre hits consecutivos. La condición correcta para detectar el final de cada turno (excepto el turno final, donde el Pokémon cae) es:

```cpp
unsigned int entries_per_turn = theVector.size() / theHitNumber;
unsigned int dist_plus1 = (unsigned int)std::distance(theVector.begin(), it) + 1;
if( entries_per_turn > 0 && dist_plus1 % entries_per_turn == 0 && dist_plus1 != theVector.size() )
```

donde `theHitNumber = turn.getHits()` = número de repeticiones de turno (valor del spinbox HKO − 1).

> **Bug histórico corregido**: la condición original `distance % theHitNumber == 0` solo era correcta para 3HKO; para 4HKO y 5HKO no disparaba el EOT en los turnos intermedios.

### Leftovers

- Cura **1/16 del HP máximo** al final de cada turno en que el Pokémon sobrevive.
- Se detecta con `Item::isLeftovers()` (comparación directa con `Items::Leftovers`, sin leer el binario).
- Es removible (Knock Off), lo que se refleja en `is_removable = 1` en `personal_items.bin`.
- El result window muestra `(Leftovers recovery factored in)` cuando el HKO es > 1 turno.
- **No** se aplica en el turno en que el Pokémon cae (la condición `*it_last < maxHP` lo evita).

### Grassy Terrain

La recuperación de Grassy Terrain **no** se resta del daño calculado (se muestra solo como nota de texto en el resultado, igual que Showdown).

---

## Verificación de datos de movimientos

Ante la sospecha de que un movimiento tenga BP, tipo o categoría incorrectos en `personal_moves.bin`, contrastar siempre con estas tres fuentes antes de editar:

1. **Serebii** — https://www.serebii.net/ → buscar el movimiento en la sección de ataques de la generación correspondiente
2. **NCP VGC Damage Calculator (nerd-of-now)** — https://github.com/nerd-of-now/NCP-VGC-Damage-Calculator → ver los datos de movimientos que usa la calculadora de referencia
3. **WikiDex** — https://www.wikidex.net/wiki/WikiDex → buscar el movimiento para confirmar BP, tipo y categoría en español

Si las tres fuentes coinciden con un valor distinto al del binario, corregir con el script Python:
```python
import struct
path = 'db/personal_moves.bin'
with open(path, 'rb') as f:
    data = bytearray(f.read())
off = INDEX * 8  # INDEX = índice en moves.txt (0-based)
struct.pack_into('<H', data, off, NEW_BP)
with open(path, 'wb') as f:
    f.write(data)
```

> **Correcciones históricas**: Dire Claw (idx 380) tenía BP=60, corregido a 80. Last Respects (idx 395) tenía BP=65, corregido a 50.

---

## Panel de IV oculto (Champions)

En Pokémon Champions los IVs están siempre fijados a 31 y no son modificables por el jugador. Por ello los controles de IV están **ocultos** (no eliminados) en la GUI con `->hide()`, de modo que toda la lógica de cálculo permanece intacta con los valores por defecto 31.

### Widgets ocultados

- **`mainwindow.cpp`** (~línea 490): `iv_groupbox->hide()` — oculta el group box completo "IV:" del panel del Pokémon propio.
- **`attackmovewindow.cpp`** (cálculo ofensivo): `hp_iv_label->hide()`, `hp_iv->hide()`, `iv_label->hide()` (`def_iv_label`), `iv->hide()` (`def_iv_spinbox`) — oculta HP IV y Def/SpDef IV del defensor.
- **`defensemovewindow.cpp`** (cálculo defensivo): para `atk1` y `atk2`, `iv_label->hide()` y `iv->hide()` — oculta Atk/SpAtk IV de los atacantes.

Los objetos siguen existiendo con nombre (ObjectName) para los `findChild<>` que los leen/escriben internamente. Si en el futuro los IVs vuelven a ser configurables, basta con eliminar las líneas `->hide()`.

---

## Pendientes / mejoras conocidas

- El identificador `Psichic` en el enum `Moves` (`moves.hpp`) no puede renombrarse a `Psychic`: ambos `enum Moves` y `enum Type` son unscoped y comparten el mismo scope global, y `Type` ya tiene un enumerador `Psychic` — renombrarlo produciría un choque de nombres en compilación. El nombre visible en la GUI (`db/moves.txt`) sí se corrigió a "Psychic"; solo el identificador C++ interno conserva el typo. Las propiedades del movimiento (BP=90, tipo Psychic, categoría Special) estaban a cero en `personal_moves.bin` (índice 220) y fueron corregidas en julio 2026.
- Los presets XML no guardan el `attack_modifier` completo (Tera del atacante por turno); si se añade en el futuro habría que versionar el formato XML
- Los presets XML y `SavedCalculation` no guardan el roll threshold por movimiento (`thresholds_def` / `thresholds_atk`); al cargar, todos los movimientos usan el default (100% defensivo / 100% ofensivo)
- Los presets XML y `SavedCalculation` guardan los checkboxes de Ruin, Helping Hand, Friend Guard, Protect, Reflect, Light Screen y Aurora Veil del `defense_modifier` (get<5..14>) y del `attack_modifier` (get<4..13>); todos son opcionales en la carga (fallback a false) para compatibilidad con datos antiguos
- `NATURE_NUM` y `AUTO_NATURE` tienen el mismo valor numérico (25); el combobox de naturaleza tiene 26 ítems (índices 0–24 = naturales reales, índice 25 = Auto)
- El enum `Status` usa `NO_STATUS` (no `HEALTHY`) como valor neutro — importante al implementar habilidades que dependen del estado
- Algunos sprites Champions no tienen minisprite en Smogon/PS aún: Raichu Mega (#26-2, #26-3), Lucario Gmax (#448-2) — se usan versiones redimensionadas de los Serebii 120×120. Formas Totem (Raticate #20, Marowak #105), Maushold-Three, Toxtricity-Low-Key-Gmax tampoco tienen minisprite disponible.
- Los nombres de formas en la GUI son genéricos ("Form 1", "Form 2"…); hay código comentado que sugería usar `db/forms.txt` — pendiente de implementar nombres propios por forma
- Las regulaciones de Champions también restringen los **movimientos** (502 legales en M-B); el combo de movimientos todavía no se filtra por formato
- Los presets XML y `SavedCalculation` no guardan los objetivos de HP ("Optimize HP for:"); al cargar quedan como estén marcados
- El formato seleccionado no se recuerda entre ejecuciones: siempre arranca en `Regulation::DEFAULT_FORMAT`
- De los 12 objetos nuevos listados por Serebii para Regulation M-C, **Normal Gem** se añadió (ver sección "Objetos" arriba); los otros 11 (Leek, Rocky Helmet, Air Balloon, Red Card, Binding Band, Eject Button, Terrain Extender y las 4 Seeds de terreno) **no se han añadido** al enum `Items` / `db/items.txt` / `personal_items.bin`: ninguno tiene mecánica modelada en esta calculadora (recoil al atacante, crit-ratio por stage, semillas reactivas a terreno, o — en el caso de Red Card/Eject Button — cualquier concepto de cambio de Pokémon, que no existe en absoluto en este cálculo de un solo turno/KO). Esto sigue el mismo precedente que los 14 objetos de M-B sin modelar (Big Root, Damp Rock, etc., ver sección "Objetos" arriba): se documentan como pendientes en vez de añadirse a medias sin efecto real.
- De los 8 objetos nuevos de Regulation M-D, **Toxic Orb, Flame Orb, Weakness Policy y Adrenaline Orb** no se han añadido al enum `Items`: ninguno cambia el daño de un golpe aislado (los Orbs solo infligen estado — para Guts/Marvel Scale basta con poner el estado a mano —, Weakness Policy actúa tras recibir un súper eficaz y Adrenaline Orb solo sube Velocidad).
- **Special Order** (Mega Tatsugiri, +1 SpAtk al entrar) está en el enum y en el binario pero **no** aplica el +1 automáticamente: igual que Intimidate, hay que poner el stage a mano.
- El pool total de SPs es **66** (`MAX_EVS = 66` en `pokemon.cpp`), con máximo **32** por stat (`MAX_EVS_SINGLE_STAT = 32`). El cálculo de spreads óptimos usa la suma de SPs asignados como proxy de "coste total" y respeta ambos límites.
