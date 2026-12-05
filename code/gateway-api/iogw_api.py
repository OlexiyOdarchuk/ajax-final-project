#!/usr/bin/env python3
"""REST API of the IO gateway. All data comes from iogwd over its Unix socket."""

import json
import os
import socket
from typing import Literal, TypedDict, cast

from flask import Flask, Response, jsonify, request
from flask.json.provider import DefaultJSONProvider

SOCKET = os.environ.get("IOGW_SOCKET", "/run/iogw/iogw.sock")
PORT = int(os.environ.get("IOGW_PORT", "8080"))

app = Flask(__name__)
cast(DefaultJSONProvider, app.json).sort_keys = False


class Value(TypedDict):
    last: float | None
    filtered: float | None


class Sensor(TypedDict):
    ok: bool
    errors: int


class Sht31(Sensor):
    temperature_c: Value
    humidity_pct: Value


class Adc(Sensor):
    vref: float
    channels: list[Value]


class Distance(Sensor):
    in_range: bool
    cm: Value


class Button(TypedDict):
    pressed: bool
    presses: int


class Buttons(TypedDict):
    sw1: Button
    sw2: Button


class Leds(TypedDict):
    fault: bool
    output: bool


class Snapshot(TypedDict):
    seq: int
    uptime_s: int
    time: str
    sht31: Sht31
    adc: Adc
    distance: Distance
    buttons: Buttons
    leds: Leds


class DaemonUnavailable(Exception):
    pass


def ask(command: Literal["GET", "LED 0", "LED 1"]) -> Snapshot:
    """Send one command to iogwd and return its JSON reply."""
    try:
        with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM) as connection:
            connection.settimeout(1.0)
            connection.connect(SOCKET)
            connection.sendall(command.encode() + b"\n")
            reply = b""
            while chunk := connection.recv(4096):
                reply += chunk
        return cast(Snapshot, json.loads(reply))
    except (OSError, ValueError) as error:
        raise DaemonUnavailable from error


@app.errorhandler(DaemonUnavailable)
def unavailable(_error: DaemonUnavailable) -> tuple[Response, int]:
    return jsonify(error="daemon unavailable"), 503


@app.get("/api/v1/data")
def data() -> Response:
    return jsonify(ask("GET"))


@app.put("/api/v1/outputs/yellow")
def yellow() -> Response | tuple[Response, int]:
    body: object = request.get_json(silent=True)
    on = cast(dict[str, object], body).get("on") if isinstance(body, dict) else None
    if not isinstance(on, bool):
        return jsonify(error='expected {"on": true} or {"on": false}'), 400
    return jsonify(ask("LED 1" if on else "LED 0"))


if __name__ == "__main__":
    app.run(host="0.0.0.0", port=PORT)
