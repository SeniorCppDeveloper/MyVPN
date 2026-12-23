import platform
import subprocess
import time

from .config import SERVER_IP, TUN_IPV4, TUN_MTU, state_dir
from .xray import find_binary, write_file


def hev_yaml(port, name, mark=None):
    lines = [
        "tunnel:",
        "  name: " + name,
        "  mtu: " + str(TUN_MTU),
        "  ipv4: " + TUN_IPV4,
        "socks5:",
        "  port: " + str(port),
        "  address: 127.0.0.1",
    ]
    if mark is not None:
        lines.append("  mark: " + str(mark))
    lines += [
        "  udp: 'udp'",
        "misc:",
        "  tcp-read-write-timeout: 60000",
        "  udp-read-write-timeout: 30000",
        "  log-level: warn",
        "",
    ]
    return "\n".join(lines)


class BaseTun:
    def __init__(self, socks_port):
        self.socks_port = socks_port
        self.proc = None
        self.log = None
        self.yaml_path = None

    def _run(self, args, check=True):
        return subprocess.run(
            args, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, check=check
        )

    def _launch_hev(self, name, mark=None):
        self.yaml_path = write_file(
            "hev-socks5.yaml", hev_yaml(self.socks_port, name, mark)
        )
        self.log = open(state_dir() / "hev.log", "wb")
        self.proc = subprocess.Popen(
            [find_binary("hev-socks5-tunnel"), str(self.yaml_path)],
            stdout=self.log,
            stderr=self.log,
        )
        return self.proc

    def _wait_interface(self, name):
        for _ in range(50):
            if self.proc is not None and self.proc.poll() is not None:
                raise RuntimeError("hev-socks5-tunnel завершился при запуске")
            out = self._run(["ip", "link", "show", name], check=False)
            if out.returncode == 0 and name in out.stdout:
                return
            out = self._run(["ifconfig", name], check=False)
            if out.returncode == 0 and name in out.stdout:
                return
            time.sleep(0.1)
        raise RuntimeError("Интерфейс " + name + " не появился")

    def _kill_hev(self):
        proc = self.proc
        self.proc = None
        if proc is not None and proc.poll() is None:
            proc.terminate()
            try:
                proc.wait(timeout=3)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait(timeout=3)
        if self.log is not None:
            self.log.close()
            self.log = None


class LinuxTun(BaseTun):
    MARK = 438
    TABLE = "20"

    def __init__(self, socks_port):
        super().__init__(socks_port)
        self.name = "tun0"
        self.rp_filter = None

    def start(self):
        self._run(["sysctl", "-w", "net.ipv4.conf.all.rp_filter=0"], check=False)
        self._launch_hev(self.name, self.MARK)
        self._wait_interface(self.name)
        self._run(["ip", "link", "set", "dev", self.name, "up"], check=False)
        self._run(["ip", "rule", "add", "fwmark", str(self.MARK), "lookup", "main", "pref", "10"], check=False)
        self._run(["ip", "-6", "rule", "add", "fwmark", str(self.MARK), "lookup", "main", "pref", "10"], check=False)
        self._run(["ip", "route", "add", "default", "dev", self.name, "table", self.TABLE], check=False)
        self._run(["ip", "-6", "route", "add", "blackhole", "default", "table", self.TABLE], check=False)
        self._run(["ip", "rule", "add", "lookup", self.TABLE, "pref", "20"], check=False)
        self._run(["ip", "-6", "rule", "add", "lookup", self.TABLE, "pref", "20"], check=False)

    def stop(self):
        self._run(["ip", "-6", "rule", "del", "lookup", self.TABLE, "pref", "20"], check=False)
        self._run(["ip", "rule", "del", "lookup", self.TABLE, "pref", "20"], check=False)
        self._run(["ip", "-6", "route", "del", "blackhole", "default", "table", self.TABLE], check=False)
        self._run(["ip", "route", "del", "default", "dev", self.name, "table", self.TABLE], check=False)
        self._run(["ip", "-6", "rule", "del", "fwmark", str(self.MARK), "lookup", "main", "pref", "10"], check=False)
        self._run(["ip", "rule", "del", "fwmark", str(self.MARK), "lookup", "main", "pref", "10"], check=False)
        self._kill_hev()


class MacosTun(BaseTun):
    def __init__(self, socks_port):
        super().__init__(socks_port)
        self.name = "utun9"
        self.gateway = None
        self.interface = None

    def _default_route(self):
        out = self._run(["route", "-n", "get", "default"], check=False).stdout
        gateway = None
        interface = None
        for line in out.splitlines():
            parts = line.strip().split(":", 1)
            if len(parts) != 2:
                continue
            key, val = parts[0].strip(), parts[1].strip()
            if key == "gateway":
                gateway = val
            elif key == "interface":
                interface = val
        return gateway, interface

    def start(self):
        self.gateway, self.interface = self._default_route()
        if not self.gateway or not self.interface:
            raise RuntimeError("Не найден маршрут по умолчанию")
        self._launch_hev(self.name)
        self._wait_interface(self.name)
        self._run(["route", "-n", "add", "-host", SERVER_IP, self.gateway], check=False)
        self._run(["route", "-n", "change", "-inet", "default", "-interface", self.name])

    def stop(self):
        if self.gateway and self.interface:
            self._run(["route", "-n", "change", "-inet", "default", "-gateway", self.gateway], check=False)
            self._run(["route", "-n", "delete", "-host", SERVER_IP, self.gateway], check=False)
        self._kill_hev()


def create(socks_port):
    system = platform.system()
    if system == "Linux":
        return LinuxTun(socks_port)
    if system == "Darwin":
        return MacosTun(socks_port)
    raise RuntimeError("Неподдерживаемая ОС: " + system)
