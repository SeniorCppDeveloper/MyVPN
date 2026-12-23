import json
import os
import platform
import secrets
import stat
from pathlib import Path

API_HOST = "45.9.117.198"
API_PORT = 8443
API_URL = "https://45.9.117.198:8443"
CERT_SHA256 = "81febbdfd68746198029a1633b5d6b45692f5658da439f5d88a4ded34e87db3f"
BUY_URL = "https://funpay.com/users/17807093/"
SERVER_IP = "45.9.117.198"
TUN_IPV4 = "10.10.0.2"
TUN_MTU = 1400
DNS = ["1.1.1.1", "8.8.8.8"]


def state_dir():
    if platform.system() == "Darwin":
        base = Path.home() / "Library" / "Application Support" / "GloamVPN"
    else:
        xdg = os.environ.get("XDG_CONFIG_HOME")
        base = Path(xdg) if xdg else Path.home() / ".config"
        base = base / "gloamvpn"
    return base


def state_path():
    return state_dir() / "state.json"


def load_state():
    p = state_path()
    if not p.exists():
        return {}
    try:
        return json.loads(p.read_text(encoding="utf-8"))
    except Exception:
        return {}


def save_state(data):
    p = state_path()
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(json.dumps(data, ensure_ascii=False, indent=2), encoding="utf-8")
    os.chmod(p, stat.S_IRUSR | stat.S_IWUSR)


def set_token(token):
    st = load_state()
    if token:
        st["token"] = token
    else:
        st.pop("token", None)
    save_state(st)


def device_id():
    st = load_state()
    did = st.get("device")
    if not did:
        did = secrets.token_hex(16)
        st["device"] = did
        save_state(st)
    return did
