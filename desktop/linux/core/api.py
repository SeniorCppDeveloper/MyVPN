import hashlib
import http.client
import json
import ssl

from .config import API_HOST, API_PORT, CERT_SHA256


class PinError(Exception):
    pass


class ApiError(Exception):
    def __init__(self, message, code=0):
        super().__init__(message)
        self.code = code


def _pinned_context():
    ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_CLIENT)
    ctx.check_hostname = False
    ctx.verify_mode = ssl.CERT_NONE
    return ctx


def call(method, path, token=None, body=None):
    conn = http.client.HTTPSConnection(
        API_HOST, API_PORT, context=_pinned_context(), timeout=15
    )
    try:
        conn.connect()
        der = conn.sock.getpeercert(binary_form=True)
        if not der or hashlib.sha256(der).hexdigest() != CERT_SHA256:
            raise PinError("Сертификат сервера не совпадает с пином")
        headers = {"Content-Type": "application/json"}
        if token:
            headers["Authorization"] = "Bearer " + token
        payload = None
        if body is not None:
            payload = json.dumps(body, ensure_ascii=False).encode("utf-8")
        conn.request(method, path, body=payload, headers=headers)
        resp = conn.getresponse()
        raw = resp.read()
        try:
            data = json.loads(raw.decode("utf-8"))
        except Exception:
            data = None
        code = resp.status
        if 200 <= code < 300:
            return data if data is not None else {}
        detail = data.get("detail") if isinstance(data, dict) else None
        raise ApiError(detail or "Ошибка сервера (%d)" % code, code)
    except (OSError, ssl.SSLError, http.client.HTTPException) as exc:
        raise ApiError("Нет связи с сервером: " + str(exc), 0)
    finally:
        conn.close()
