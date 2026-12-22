import json
import os
import shutil
import socket
import stat
import subprocess
import time
from pathlib import Path

from .config import state_dir


class XrayConfigError(Exception):
    pass


def find_binary(name):
    custom = os.environ.get("GLOAMVPN_BIN")
    candidates = []
    if custom:
        candidates.append(Path(custom) / name)
    found = shutil.which(name)
    if found:
        candidates.append(Path(found))
    candidates.append(Path.home() / ".local" / "bin" / name)
    base = Path(__file__).resolve().parents[2]
    candidates.append(base / "bin" / name)
    candidates.append(base / "desktop" / "bin" / name)
    for path in candidates:
        if path.is_file() and os.access(path, os.X_OK):
            return str(path)
    raise FileNotFoundError(name)


def write_file(name, text, secret=False):
    path = state_dir() / name
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")
    if secret:
        os.chmod(path, stat.S_IRUSR | stat.S_IWUSR)
    return path


def prepare(config_json):
    try:
        cfg = json.loads(config_json)
    except Exception as exc:
        raise XrayConfigError("Некорректный конфиг сервера: " + str(exc))
    if not isinstance(cfg, dict):
        raise XrayConfigError("Некорректный конфиг сервера")
    inbounds = cfg.get("inbounds")
    if not isinstance(inbounds, list):
        inbounds = []
        cfg["inbounds"] = inbounds
    socks = None
    for ib in inbounds:
        if isinstance(ib, dict) and ib.get("protocol") == "socks":
            socks = ib
            break
    if socks is None:
        socks = {
            "tag": "socks",
            "port": 10808,
            "listen": "127.0.0.1",
            "protocol": "socks",
            "settings": {"auth": "noauth", "udp": True},
        }
        inbounds.append(socks)
    if not socks.get("listen"):
        socks["listen"] = "127.0.0.1"
    try:
        port = int(socks.get("port", 10808))
    except Exception as exc:
        raise XrayConfigError("Некорректный SOCKS-порт: " + str(exc))
    if port <= 0 or port > 65535:
        raise XrayConfigError("Некорректный SOCKS-порт")
    for ob in cfg.get("outbounds", []):
        if not isinstance(ob, dict):
            continue
        if ob.get("protocol") in ("vless", "vmess", "trojan"):
            ss = ob.setdefault("streamSettings", {})
            sock = ss.setdefault("sockopt", {})
            sock.setdefault("tcpKeepAliveIdle", 30)
            sock.setdefault("tcpKeepAliveInterval", 30)
            sock.setdefault("tcpNoDelay", True)
    return cfg, port


def wait_port(port, timeout=8.0):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        try:
            with socket.create_connection(("127.0.0.1", port), 0.3):
                return True
        except OSError:
            time.sleep(0.1)
    return False


def start_with_port(config_path, port):
    log = open(state_dir() / "xray.log", "wb")
    proc = subprocess.Popen(
        [find_binary("xray"), "run", "-c", str(config_path)],
        stdout=log,
        stderr=log,
    )
    if proc.poll() is not None:
        log.close()
        raise RuntimeError("xray завершился при запуске")
    if not wait_port(port):
        stop(proc)
        log.close()
        raise RuntimeError("SOCKS-порт %d не ответил" % port)
    log.close()
    return proc


def stop(proc):
    if proc is None:
        return
    if proc.poll() is None:
        proc.terminate()
        try:
            proc.wait(timeout=3)
        except subprocess.TimeoutExpired:
            proc.kill()
            proc.wait(timeout=3)
