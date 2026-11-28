#!/usr/bin/env python3
"""Publica un PKG en la PS3: borra versiones anteriores de OpenLara y sube la nueva."""
import ftplib
import os
import re
import sys

HOST = "192.168.100.82"
PORT = 21
REMOTE_DIR = "/dev_hdd0/packages"
PKG_RE = re.compile(r"^OpenLara_PS3_v\d+\.\d+_\d{4}-\d{4}\.pkg$")


def main():
    local = sys.argv[1] if len(sys.argv) > 1 else ""
    if not local or not os.path.isfile(local):
        print("[FTP] No existe el PKG local: %s" % local)
        return 1

    name = os.path.basename(local)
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
            ftp.quit()
            return 1

        print("[FTP] OK: anteriores borrados, nuevo PKG verificado")
        ftp.quit()
        return 0
    except Exception as e:
        # No romper la compilacion si la PS3 esta apagada o el FTP no responde
        print("[FTP] Publicacion omitida: %s" % e)
        return 0


if __name__ == "__main__":
    sys.exit(main())
