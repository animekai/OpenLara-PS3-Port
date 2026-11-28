# OpenLara PS3 Port

Port no oficial de [OpenLara](https://github.com/XProger/OpenLara) (motor de Tomb Raider I) a **PlayStation 3** con **PSL1GHT**, SDL2 y renderizador por software (`_GAPI_SW`). Probado en **PS3 Super Slim con HEN**.

> **Estado: v0.1 en desarrollo.** El juego arranca, se mueve y es jugable en `LEVEL1`; la casa de Lara (`GYM`) ya carga correctamente. Quedan por validar en hardware el inicio de `LEVEL2` y la natación en la piscina. **No dar por terminado el juego completo todavía.**

---

## Lo que ya funciona

- Arranque a 1280x720, audio SDL2 a 44,1 kHz y mando DualShock 3.
- Carga de `.PHD` desde `/dev_hdd0/game/OPENLARA0/USRDIR/data/level/`, incluido `GYM.PHD` (casa de Lara).
- Lectura **Big-Endian** correcta de niveles TR1 (`fixEndianPC()`, bitfields de `Room::Flags`, sprites y texturas).
- Fondos RGBA del menú/título y pantalla de carga del GYM (`GYMLOAD.PCX`, 640x480).
- Menú de trucos: `LEVEL SELECT`, `TELEPORT`, `FPS` (20/30/60), `INF HP` y `CLOSE`.
- Teleports a palancas: buscan la entidad `SWITCH` real en el `.PHD`, colocan a Lara delante y mirando hacia ella. Por ahora solo `LEVEL1` tiene 2 teleports asignados.
- Salida de emergencia a XMB con **SELECT + START** (tiene prioridad incluso con el menú abierto).
- Logs con `PKG_FILE_NAME=`, timestamps, etapa actual y **heartbeat cada 500 ms**.
- Guardas anti-bucle en el pathfinding de enemigos (`ZoneCache::findPath`) y índices de cajas/overlaps validados, para evitar cuelgues de mutantes al cambiar de nivel.
- Publicación automática por FTP: `make pkg` borra los PKG anteriores de OpenLara en la PS3 y sube el nuevo.

## Pendiente de validación

- Confirmar el inicio de `LEVEL2` y el recorrido con mutantes (detectado en `LEVEL10B`; el log marca la última etapa con `stage=ENEMY_PATH_<ent>` o `stage=LEVEL_CTRL_<ent>_t<tipo>` si se cuelga).
- Natación en la piscina y fondos negros en algunas habitaciones.
- Salto y botones de acción, guardado de partida, videos `.RPL` y modo Demo.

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
├── textures/   # GYMLOAD.PCX y texturas del juego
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

Para bajarlo o borrarlo:

```bash
curl -s "ftp://192.168.100.82:21/dev_hdd0/openlara_ps3.log" -o openlara.log
curl -s "ftp://192.168.100.82:21/dev_hdd0/openlara_ps3.log" -Q "DELE /dev_hdd0/openlara_ps3.log"
```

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
