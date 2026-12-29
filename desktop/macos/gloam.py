#!/usr/bin/env python3
import argparse
import json
import os
import shutil
import signal
import sys
import time

from core import api, config, tun, xray


def auth(user, password, register):
    user = user.strip()
    if register and len(user) < 3:
        raise RuntimeError("Логин: минимум 3 символа")
    if register and len(password) < 6:
        raise RuntimeError("Пароль: минимум 6 символов")
    path = "/api/register" if register else "/api/login"
    res = api.call("POST", path, body={"login": user, "password": password})
    token = res.get("token")
    if not token:
        raise RuntimeError("Сервер не вернул токен")
    me = api.call("GET", "/api/me", token=token)
    st = config.load_state()
    st["token"] = token
    st["account"] = me
    config.save_state(st)
    print(me.get("login", user))
    print(sub_label(me))


def show_me():
    me = api.call("GET", "/api/me", token=require_token())
    st = config.load_state()
    st["account"] = me
    config.save_state(st)
    print(json.dumps(me, ensure_ascii=False, indent=2))


def sub_label(acc):
    left = int(acc.get("sub_expire") or 0) - int(time.time())
    if left <= 0:
        return "Нет подписки"
    return "Подписка: %s дн." % ((left + 86399) // 86400)


def redeem(key):
    clean = "".join(c for c in key.upper() if ("A" <= c <= "Z" or "2" <= c <= "7"))[:20]
    if len(clean) != 20:
        raise RuntimeError("Неверный формат ключа")
    token = require_token()
    res = api.call("POST", "/api/redeem", token=token, body={"key": clean})
    st = config.load_state()
    acc = st.get("account") or {}
    acc["sub_expire"] = res.get("sub_expire", acc.get("sub_expire", 0))
    st["account"] = acc
    config.save_state(st)
    print("Ключ активирован: +%s дн." % res.get("days", 0))


def logout():
    token = config.load_state().get("token")
    if token:
        try:
            api.call("POST", "/api/logout", token=token)
        except Exception:
            pass
    config.set_token(None)
    print("Вы вышли")


def require_token():
    token = config.load_state().get("token")
    if not token:
        raise RuntimeError("Сначала войдите: gloam.py login ЛОГИН ПАРОЛЬ")
    return token


def ensure_root():
    if os.geteuid() == 0:
        return
    sudo = shutil.which("sudo")
    if sudo and sys.stdin.isatty():
        os.execvp(sudo, [sudo, sys.executable, os.path.abspath(__file__)] + sys.argv[1:])
    raise RuntimeError("Для подключения нужен root (sudo)")


def connect():
    ensure_root()
    token = require_token()
    res = api.call(
        "POST", "/api/config", token=token, body={"device": config.device_id()}
    )
    cfg_text = res.get("config")
    if not cfg_text:
        raise RuntimeError("Сервер не вернул конфиг")
    cfg, socks_port = xray.prepare(cfg_text)
    cfg_path = xray.write_file("xray.json", json.dumps(cfg, ensure_ascii=False), secret=True)

    xray_proc = None
    tunner = None
    stop = False

    def on_signal(signum, frame):
        nonlocal stop
        stop = True

    signal.signal(signal.SIGINT, on_signal)
    signal.signal(signal.SIGTERM, on_signal)
    try:
        xray_proc = xray.start_with_port(cfg_path, socks_port)
        tunner = tun.create(socks_port)
        tunner.start()
        print("Подключено")
        while not stop:
            if xray_proc.poll() is not None:
                raise RuntimeError("xray завершился")
            if tunner.proc is not None and tunner.proc.poll() is not None:
                raise RuntimeError("hev-socks5-tunnel завершился")
            time.sleep(0.5)
    finally:
        if tunner is not None:
            tunner.stop()
        xray.stop(xray_proc)
        print("Отключено")


def status():
    st = config.load_state()
    acc = st.get("account") or {}
    print("Логин:", acc.get("login", "-"))
    print(sub_label(acc))
    print("Токен:", "есть" if st.get("token") else "нет")


def main():
    parser = argparse.ArgumentParser(description="Gloam VPN")
    sub = parser.add_subparsers(dest="cmd", required=True)
    for name in ("login", "register"):
        p = sub.add_parser(name)
        p.add_argument("user")
        p.add_argument("password")
    sub.add_parser("me")
    p = sub.add_parser("redeem")
    p.add_argument("key")
    sub.add_parser("logout")
    sub.add_parser("connect")
    sub.add_parser("status")
    args = parser.parse_args()
    try:
        if args.cmd in ("login", "register"):
            auth(args.user, args.password, args.cmd == "register")
        elif args.cmd == "me":
            show_me()
        elif args.cmd == "redeem":
            redeem(args.key)
        elif args.cmd == "logout":
            logout()
        elif args.cmd == "connect":
            connect()
        elif args.cmd == "status":
            status()
    except (api.ApiError, api.PinError, RuntimeError, FileNotFoundError) as exc:
        print("Ошибка:", exc, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
