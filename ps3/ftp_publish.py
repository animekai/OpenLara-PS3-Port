#!/usr/bin/env python3
"""Publica un PKG en la PS3, lo instala con webMAN y lo borra tras confirmarlo."""
import ftplib
import io
import os
import re
import sys
import time
import urllib.parse
import urllib.request

HOST = "192.168.100.82"
PORT = 21
REMOTE_DIR = "/dev_hdd0/packages"
TITLE_ID = "OPENLARA0"
SFO_PATH = "/dev_hdd0/game/%s/PARAM.SFO" % TITLE_ID
PKG_RE = re.compile(r"^OpenLara_PS3_v\d+\.\d+_\d{4}-\d{4}\.pkg$")


def main():
    local = sys.argv[1] if len(sys.argv) > 1 else ""
    if not local or not os.path.isfile(local):
        print("[FTP] No existe el PKG local: %s" % local)
        return 1

    name = os.path.basename(local)
    stampMatch = re.search(r"_(\d{4}-\d{4})\.pkg$", name)
    if not stampMatch:
        print("[FTP] No se pudo extraer el sello MMDD-HHMM del nombre: %s" % name)
        return 1
    stamp = stampMatch.group(1)

    ftp = None
    try:
        ftp = ftplib.FTP()
        ftp.connect(HOST, PORT, timeout=10)
        ftp.login("anonymous", "anonymous")
        ftp.cwd(REMOTE_DIR)

        previous = sorted(n for n in ftp.nlst() if PKG_RE.match(n) and n != name)
        for old in previous:
            try:
                ftp.delete(old)
                print("[FTP] BORRADO anterior: %s" % old)
            except Exception as e:
                print("[FTP] No se pudo borrar %s: %s" % (old, e))

        with open(local, "rb") as fp:
            ftp.storbinary("STOR " + name, fp, blocksize=64 * 1024)

        remote_size = ftp.size(name)
        local_size = os.path.getsize(local)
        print("[FTP] SUBIDO %s (%d B)" % (name, remote_size))
        if remote_size != local_size:
            print("[FTP] ERROR: remoto=%d local=%d" % (remote_size, local_size))
            return 1

        if os.environ.get("OPENLARA_UPLOAD_ONLY") == "1":
            print("[FTP] Modo solo subida: NO instalar ni borrar PKG (usuario sigue probando)")
            return 0

        install_url = "http://%s/install.ps3%s/%s" % (HOST, REMOTE_DIR, urllib.parse.quote(name))
        print("[WEBMAN] Instalando %s" % name)
        try:
            with urllib.request.urlopen(install_url, timeout=180) as resp:
                body = resp.read(4096).decode("utf-8", "ignore").replace("\n", " ")
            print("[WEBMAN] respuesta: %s" % body[:240])
        except Exception as e:
            print("[WEBMAN] ERROR al instalar: %s" % e)
            print("[FTP] PKG conservado en la consola: %s" % name)
            return 1

        confirmed = False
        for attempt in range(30):
            buf = io.BytesIO()
            try:
                ftp.retrbinary("RETR " + SFO_PATH, buf.write)
                if stamp.encode("ascii") in buf.getvalue():
                    confirmed = True
                    break
            except Exception:
                pass
            time.sleep(2)

        if not confirmed:
            print("[WEBMAN] NO se confirmo el sello %s en %s" % (stamp, SFO_PATH))
            print("[FTP] PKG conservado en la consola: %s" % name)
            return 1

        print("[WEBMAN] Instalado y confirmado sello %s" % stamp)
        ftp.delete(name)
        print("[FTP] BORRADO PKG tras instalacion: %s" % name)
        return 0
    except Exception as e:
        print("[FTP] Publicacion omitida: %s" % e)
        return 1
    finally:
        if ftp:
            try:
                ftp.quit()
            except Exception:
                pass


if __name__ == "__main__":
    sys.exit(main())
