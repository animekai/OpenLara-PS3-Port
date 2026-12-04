# OpenLara PS3 Port

Port no oficial de [OpenLara](https://github.com/XProger/OpenLara) (motor de Tomb Raider I) a **PlayStation 3** con **PSL1GHT**, SDL2 y renderizador por software (`_GAPI_SW`). Probado en **PS3 Super Slim con HEN**.

> **Estado: v0.1 — Primera versión jugable** (compilado `1203-1707`, commit `750f750`). `LEVEL1` completado de principio a fin en hardware. `LEVEL2` inicia y llega a la sala inundada. Casa de Lara (`GYM`) funcional. **Validado en hardware**: dardos, caídas, lobos, murciélagos, oso infligen/reciben daño; oxígeno baja bajo el agua; HUD visible. Jefe final (LEVEL10B/10C) es GiantMutant y abre la puerta al morir. Menú título fluido 60 FPS (fondo negro, items girando).

---

## Lo que ya funciona (v0.1)

- Arranque a 1280x720, audio SDL2 a 44,1 kHz, mando DualShock 3.
- Carga `.PHD` desde `/dev_hdd0/game/OPENLARA0/USRDIR/data/level/` (incluye `GYM.PHD`).
- Lectura **Big-Endian** correcta de niveles TR1 (`fixEndianPC()`, bitfields, sprites, texturas).
- **Presentación RSX estable**: espera flip anterior, buffers 1 MB / host 32 MB, watchdog 5 s.
- **Entidades protegidas**: `Controller::inList` evita ciclos, guard en `clearInactive()` y checkpoint.
- **Puertas/trampillas** se quedan abiertas (`leverOpen`), animación sin cierre por temporizador.
- Guardado/carga en cristal de `LEVEL1` comprobado en hardware.
- **Menú trucos (START)**: LEVEL SELECT (21 niveles), TELEPORT (LEVEL1: PALANCA 1/2), INF HP ON/OFF, ALL WEAPONS (armas + munición + medikits), CLOSE.
- **Teleports**: buscan `SWITCH` real en `.PHD`, colocan a Lara delante mirando a la palanca.
- **Salida emergencia**: SELECT + START → XMB (prioridad sobre menú).
- **Logs**: `/dev_hdd0/openlara_ps3.log` con timestamps, stage, heartbeat 500 ms; `/dev_hdd0/openlara_diag.log` raw + captura señales.
- **Publicación automática**: `make pkg` sube PKG, instala con webMAN MOD, verifica sello `MMDD-HHMM` en `PARAM.SFO`, borra de consola. Respaldo en `backups/`.

---

## Estado actual v0.1 (validado en hardware)

| Característica | Estado |
|----------------|--------|
| Menú título (fondo negro, items girando 60 FPS) | ✅ |
| FPS fijo 60 (sin menú 20/30/60, sin contador) | ✅ |
| LEVEL SELECT (21 niveles jugables) | ✅ |
| TELEPORT LEVEL1 (PALANCA 1 / PALANCA 2) | ✅ |
| INF HP toggle | ✅ |
| ALL WEAPONS (armas + munición + medikits) | ✅ |
| Jefe final GiantMutant (LEVEL10B/10C) | ✅ |
| Puerta final abre al matar jefe | ✅ |
| Sin freeze al cambiar niveles | ✅ |
| Blood / sombra Lara | ⚠️ pendiente |
| Videos RPL / modo Demo | ⚠️ pendiente |

---

## ⏳ Pendiente para próximas versiones

- **Carga de Tomb Raider 2** (TR2)
- **Carga de Tomb Raider 3** (TR3)
- Sangre y sombra de Lara
- Videos `.RPL` y modo Demo
- Recorrido completo LEVEL2 y natación

---

## Compilación

La toolchain y librerías deben estar instaladas y `PSL1GHT` debe apuntar a la carpeta que contiene `ppu_rules`:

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

---

## Instalación y datos

Los assets **no van dentro del PKG**. Se instalan una vez en:

```
/dev_hdd0/game/OPENLARA0/USRDIR/data/
├── level/      # TITLE.PHD, LEVEL1.PHD, GYM.PHD, LEVEL2.PHD, ...
├── audio/      # pistas .ogg
├── textures/   # GYMLOAD.PCX, TITLEH.PCX y texturas del juego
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

También `/dev_hdd0/openlara_diag.log` con escritura raw: heartbeat independiente y `[CRASH] signal=N stage=...` si hay señal. Es la fuente fiable cuando el log principal se congela.

Para bajarlos/borrarlos:

```bash
curl -s "ftp://192.168.100.82:21/dev_hdd0/openlara_ps3.log" -o openlara.log
curl -s "ftp://192.168.100.82:21/dev_hdd0/openlara_diag.log" -o openlara_diag.log
curl -s "ftp://192.168.100.82:21/dev_hdd0/openlara_ps3.log" -Q "DELE /dev_hdd0/openlara_ps3.log"
```

> Cada proyecto PS3 escribe **solo** en su propio log; otra app escribiendo en `/dev_hdd0/openlara_ps3.log` invalida el diagnóstico.

Comandos webMAN MOD (puerto 80):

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

---

## Assets y licencia

Los niveles, audio, videos y texturas de Tomb Raider I **no están incluidos**: son propiedad de Square Enix / Crystal Dynamics y debes obtenerlos de una copia legal. El código del port sigue la licencia del proyecto OpenLara original.

Créditos: [XProger](https://github.com/XProger/OpenLara) (OpenLara), PSL1GHT team (SDK) y comunidad homebrew de PS3.