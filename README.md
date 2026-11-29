# OpenLara PS3 Port

Port no oficial de [OpenLara](https://github.com/XProger/OpenLara) (motor de Tomb Raider I) a **PlayStation 3** con **PSL1GHT**, SDL2 y renderizador por software (`_GAPI_SW`). Probado en **PS3 Super Slim con HEN**.

> **Estado: v0.1 en desarrollo.** `LEVEL1` se ha **completado de principio a fin** en hardware (incluida la palanca, la puerta, las escaleras y el punto de guardado, que carga correctamente). `LEVEL2` ya inicia: se ha llegado a la sala inundada y a su palanca. La casa de Lara (`GYM`) carga correctamente. **Validado en hardware: dardos, caídas, lobos, murciélagos y oso infligen/reciben daño; oxígeno baja bajo el agua; barras del HUD visibles.** Pendiente: fondo del título, sangre, sombra de Lara y límite de fps.

---

## Lo que ya funciona

- Arranque a 1280x720, audio SDL2 a 44,1 kHz y mando DualShock 3.
- Carga de `.PHD` desde `/dev_hdd0/game/OPENLARA0/USRDIR/data/level/`, incluido `GYM.PHD` (casa de Lara).
- Lectura **Big-Endian** correcta de niveles TR1 (`fixEndianPC()`, bitfields de `Room::Flags`, sprites y texturas).
- **Presentación RSX estable**: espera del flip anterior antes de encolar otro, buffers de comandos 1 MB / host 32 MB y watchdog de 5 s. Eliminados los cuelgues en `PRESENT_FLIP_SUBMIT`.
- **Lista de entidades protegida**: `Controller::inList` evita ciclos al reactivar una entidad en la cola, con guard en `clearInactive()` y en la carga de checkpoint.
- **Puertas y trampillas de palanca se quedan abiertas** (`leverOpen`), con animación y sin cierre por temporizador.
- Guardado y carga de partida en el cristal de `LEVEL1` (checkpoint) comprobados en hardware.
- Menú de trucos: `LEVEL SELECT`, `TELEPORT`, `FPS` (20/30/60), `INF HP`, `ALL WEAPONS` (+ medikits) y `CLOSE`.
- Teleports a palancas: buscan la entidad `SWITCH` real en el `.PHD`, colocan a Lara delante y mirando hacia ella. Por ahora solo `LEVEL1` tiene 2 teleports asignados.
- Salida de emergencia a XMB con **SELECT + START** (tiene prioridad incluso con el menú abierto).
- Logs con `PKG_FILE_NAME=`, timestamps, etapa actual y **heartbeat cada 500 ms**, más `/dev_hdd0/openlara_diag.log` con heartbeatraw y captura de señales (`SIGSEGV`/`SIGILL`/`SIGFPE`/`SIGABRT`).
- Guardas anti-bucle en el pathfinding de enemigos (`ZoneCache::findPath`) y en portales/sectores.
- Publicación automática por FTP: `make pkg` sube el PKG, lo instala con webMAN MOD, verifica el sello `MMDD-HHMM` en `PARAM.SFO` y lo borra de la consola. Respaldo local en `backups/`.

## Pendiente de validación / corrección

- **Daño de armas y enemigos**: corregido el byte-swapping de `Mesh::center` (`short3` se leía raw y las esferas de colisión quedaban desplazadas). **Validado en hardware** (`[SHOT] hits=1`, `[ENEMY-HIT]`, `[BITE]`, `[LARA-HIT]`). `△` saca el arma y `X` dispara; `□` es saltar.
- **HUD**: en SW el atlas de `CommonTex` no se genera (`SPLIT_BY_TILE`); se creó una textura RGBA propia y se separó su batch del de los glyphs. **Validado en hardware** (barras visibles). Corregido el orden de canales: la vida es marrón/naranja y el oxígeno azul celeste, como en TR1.
- **FPS**: el menú sólo limitaba 20/30 con un busy-spin y `FPS 60` era un no-op. Ahora el present sigue el VSync y la lógica corre cada 3/2/1 frames según 20/30/60, leyendo el mando en todos los frames. Pendiente de validar en hardware.
- **Fondo del título**: el asset carga correctamente (`[TITLE] BG loaded`, `orig=640x480`). Causa encontrada: doble escalado (`mModel` 1/32767 + `mProj`) reducía el quad a un subpíxel. Corregido junto con el vuelco V del rasterizador SW. Pendiente de validar en hardware.
- **Sangre y sombra de Lara**: no se ven al impactar/morder ni bajo Lara. Investigación en curso.
- **Trampilla del nivel 2**: corregida para quedarse abierta (`1129-0057`), pendiente de probar en la sala inundada.
- Recorrido completo de `LEVEL2` y natación; videos `.RPL` y modo Demo.

---

## Compilación

La toolchain y las librerías deben estar instaladas y `PSL1GHT` debe apuntar a la carpeta que contiene `ppu_rules`:

```bash
export PS3DEV=/usr/local/ps3dev
export PSL1GHT=/usr/local/ps3dev       # contiene ppu_rules
# PORTLIBS por defecto = $PS3DEV/portlibs/ppu
export PATH="$PATH:$PS3DEV/bin:$PS3DEV/ppu/bin:$PS3DEV/spu/bin:$PSL1GHT/bin"

make -j2      # compila
make pkg      # empaqueta, respalda y publica por FTP
```

`make pkg` genera:

- `out/OpenLara_PS3_v0.1_MMDD-HHMM.pkg`
- Título interno: `OpenLara PS3 Port v0.1 (MMDD-HHMM)`
- Copia de seguridad en `backups/`
- Subida a `/dev_hdd0/packages/` en `192.168.100.82`; `ps3/ftp_publish.py` elimina primero los `OpenLara_PS3_v*.pkg` anteriores.

> La versión se mantiene en **v0.1**. No subir a v0.2/v0.3 sin autorización.

## Instalación y datos

Los assets no van dentro del PKG. Se instalan una vez en:

```
/dev_hdd0/game/OPENLARA0/USRDIR/data/
├── level/      # TITLE.PHD, LEVEL1.PHD, GYM.PHD, LEVEL2.PHD, ...
├── audio/      # pistas .ogg
├── textures/   # GYMLOAD.PCX, TITLEH.PCX (fondo del título) y texturas del juego
└── video/      # .RPL
```

El caché y las partidas van en `/dev_hdd0/openlara_ps3/`.

Instala el PKG con Package Manager o con webMAN MOD:

```
http://192.168.100.82/install.ps3/dev_hdd0/packages/OpenLara_PS3_v0.1_MMDD-HHMM.pkg
```

---

## Controles

| Mando | Acción |
|-------|--------|
| Stick izquierdo / D-Pad | Moverse y girar |
| Stick derecho | Cámara |
| X | Acción / confirmar menú |
| □ | Saltar |
| △ | Armas / inventario |
| O | Rodar / volver en el menú |
| L1 / R1 | Mirar / caminar |
| L2 / R2 | Paso lateral |
| START | Abrir/cerrar menú de trucos |
| SELECT + START | Salir al XMB |

Con el menú abierto Lara no recibe input; solo navegas el menú y puedes salir al XMB.

---

## Diagnóstico

El juego escribe `/dev_hdd0/openlara_ps3.log`:

```
PKG_FILE_NAME=OpenLara_PS3_v0.1_MMDD-HHMM.pkg
[12:34:56] [v0.1 (MMDD-HHMM)] INICIO ...
[12:34:56] [v0.1 (MMDD-HHMM)] [HEARTBEAT] stage=MAIN_LOOP
```

También se escribe `/dev_hdd0/openlara_diag.log` con escritura raw (sin stdio): heartbeat independiente y líneas `[CRASH] signal=N stage=...` si el proceso recibe una señal. Es la fuente fiable cuando el log principal se congela.

Para bajarlos o borrarlos:

```bash
curl -s "ftp://192.168.100.82:21/dev_hdd0/openlara_ps3.log" -o openlara.log
curl -s "ftp://192.168.100.82:21/dev_hdd0/openlara_diag.log" -o openlara_diag.log
curl -s "ftp://192.168.100.82:21/dev_hdd0/openlara_ps3.log" -Q "DELE /dev_hdd0/openlara_ps3.log"
```

> Cada proyecto PS3 debe escribir **solo** en su propio log; otra aplicación escribiendo en `/dev_hdd0/openlara_ps3.log` mezcla identidades e invalidaba el diagnóstico.

Comandos útiles de webMAN MOD (puerto 80):

| Acción | URL |
|--------|-----|
| Salir al XMB | `http://192.168.100.82/xmb.ps3$exit` |
| Reiniciar | `http://192.168.100.82/restart.ps3` |
| Apagar | `http://192.168.100.82/shutdown.ps3` |

---

## Estructura del repo

```
src/                 motor OpenLara (format.h, level.h, game.h, gapi/sw.h, ...)
ps3/                 plataforma: ps3_main.cpp, ps3_log.h, ps3_menu.h, ftp_publish.py
pkg/                 ICON0.PNG, PIC1.PNG, SND0.AT3 (plantilla del PKG)
backups/             PKGs locales (no se suben al repo)
DATA/                assets y doblaje local (no se suben al repo ni por FTP sin permiso)
out/                 PKGs generados (ignorado)
Makefile             compilación, empaquetado y publicación
```

## Assets y licencia

Los niveles, audio, videos y texturas de Tomb Raider I **no están incluidos**: son propiedad de Square Enix / Crystal Dynamics y debes obtenerlos de una copia legal. El código del port sigue la licencia del proyecto OpenLara original.

Créditos: [XProger](https://github.com/XProger/OpenLara) (OpenLara), PSL1GHT team (SDK) y comunidad homebrew de PS3.
