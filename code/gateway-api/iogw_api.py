#!/usr/bin/env python3
"""REST API of the IO gateway. All data comes from iogwd over its Unix socket."""

import json
import os
import socket

from flask import Flask, jsonify, request

SOCKET = os.environ.get("IOGW_SOCKET", "/run/iogw/iogw.sock")
PORT = int(os.environ.get("IOGW_PORT", "8080"))

app = Flask(__name__)
app.json.sort_keys = False


class DaemonUnavailable(Exception):
    pass


def ask(command):
    """Send one command to iogwd and return its JSON reply."""
    try:
        with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM) as connection:
            connection.settimeout(1.0)
            connection.connect(SOCKET)
            connection.sendall(command.encode() + b"\n")
            reply = b""
            while chunk := connection.recv(4096):
                reply += chunk
        return json.loads(reply)
    except (OSError, ValueError) as error:
        raise DaemonUnavailable from error


@app.errorhandler(DaemonUnavailable)
def unavailable(_error):
    return jsonify(error="daemon unavailable"), 503


@app.get("/api/v1/data")
def data():
    return jsonify(ask("GET"))


@app.put("/api/v1/outputs/yellow")
def yellow():
    body = request.get_json(silent=True)
    if not isinstance(body, dict) or not isinstance(body.get("on"), bool):
        return jsonify(error='expected {"on": true} or {"on": false}'), 400
    return jsonify(ask("LED 1" if body["on"] else "LED 0"))


if __name__ == "__main__":
    app.run(host="0.0.0.0", port=PORT)
