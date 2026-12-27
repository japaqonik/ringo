#!/usr/bin/env python3
"""Local SIP server for testing Ringo without a VoIP provider or a phone number.

It accepts one registration and then calls the device from any made-up number.
Only for a trusted home network. Needs nothing but Python 3.

    python3 tools/sip_test_server.py
    call +48600100200        ring until the device ends the call
    call +48600100200 1      hang up after 1 second
    hidden                   call with a hidden number
    double +48600100200      send the INVITE twice, must give one pulse
    quit
"""
import argparse
import hashlib
import re
import secrets
import socket
import sys
import threading
import time


def md5(text):
    return hashlib.md5(text.encode()).hexdigest()


def parse(data):
    head, _, _ = data.decode("utf-8", "replace").partition("\r\n\r\n")
    lines = head.split("\r\n")
    headers = [(name.strip().lower(), value.strip())
               for name, _, value in (line.partition(":") for line in lines[1:])]
    return lines[0], headers


def get(headers, name):
    return next((value for key, value in headers if key == name), "")


class Server:
    def __init__(self, args):
        self.args = args
        self.sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.sock.bind((args.bind, args.port))
        self.ip = args.ip
        self.nonce = secrets.token_hex(8)
        self.device = None   # Address the device registered from
        self.contact = None
        self.calls = {}
        self.registered = threading.Event()

    def log(self, text):
        print(f"{time.strftime('%H:%M:%S')} {text}", flush=True)

    def send(self, text, address):
        self.sock.sendto(text.encode(), address)

    def reply(self, status, headers, address, extra=""):
        lines = [f"SIP/2.0 {status}"]
        lines += [f"Via: {value}" for key, value in headers if key == "via"]
        lines += [f"From: {get(headers, 'from')}", f"To: {get(headers, 'to')};tag=server",
                  f"Call-ID: {get(headers, 'call-id')}", f"CSeq: {get(headers, 'cseq')}"]
        self.send("\r\n".join(lines) + "\r\n" + extra + "Content-Length: 0\r\n\r\n", address)

    def authorized(self, value):
        fields = {key: quoted or plain
                  for key, quoted, plain in re.findall(r'(\w+)=(?:"([^"]*)"|([^,\s]+))', value)}
        ha1 = md5(f"{self.args.user}:ringo-test:{self.args.password}")
        ha2 = md5(f"REGISTER:{fields.get('uri')}")
        expected = md5(f"{ha1}:{self.nonce}:{fields.get('nc')}:{fields.get('cnonce')}:auth:{ha2}")
        return (fields.get("username") == self.args.user and fields.get("nonce") == self.nonce
                and fields.get("response") == expected)

    def on_register(self, headers, address):
        authorization = get(headers, "authorization")
        if not authorization or not self.authorized(authorization):
            if authorization:
                self.log("REGISTER refused: wrong user or password")
            self.reply("401 Unauthorized", headers, address,
                       'WWW-Authenticate: Digest realm="ringo-test", '
                       f'nonce="{self.nonce}", qop="auth", algorithm=MD5\r\n')
            return
        contact = get(headers, "contact")
        self.contact = re.search(r"<([^>]+)>", contact).group(1)
        self.device = address
        self.reply("200 OK", headers, address, f"Contact: {contact};expires=120\r\n")
        self.log(f"device registered from {address[0]}:{address[1]}")
        self.registered.set()

    def request(self, method, call, cseq=1, to=None, branch=None, extra=""):
        return (f"{method} {self.contact} SIP/2.0\r\n"
                f"Via: SIP/2.0/UDP {self.ip}:{self.args.port};branch={branch or call['branch']};rport\r\n"
                f"Max-Forwards: 70\r\nFrom: {call['from']}\r\nTo: {to or call['to']}\r\n"
                f"Call-ID: {call['id']}\r\nCSeq: {cseq} {method}\r\n"
                f"Contact: <sip:test@{self.ip}:{self.args.port}>\r\n{extra}")

    def call(self, number, hang_up=None, double=False):
        if not self.device:
            self.log("waiting for the device to register, usually up to a minute")
            if not self.registered.wait(120):
                self.log("the device did not register: check the panel and the firewall")
                return
        user = number or "anonymous"
        call = {"id": secrets.token_hex(8), "branch": "z9hG4bK" + secrets.token_hex(6),
                "from": f"<sip:{user}@{self.ip}>;tag={secrets.token_hex(4)}",
                "to": f"<sip:{self.args.user}@{self.ip}>", "start": time.time(),
                "state": "calling", "number": number or "hidden"}
        self.calls[call["id"]] = call
        extra = "" if number else "Privacy: id\r\n"
        sdp = (f"v=0\r\no=- 1 1 IN IP4 {self.ip}\r\ns=-\r\nc=IN IP4 {self.ip}\r\nt=0 0\r\n"
               "m=audio 40000 RTP/AVP 8 0\r\n")
        invite = self.request("INVITE", call, extra=extra + "Content-Type: application/sdp\r\n"
                              f"Content-Length: {len(sdp)}\r\n\r\n{sdp}")
        self.log(f"calling from {call['number']}")
        self.send(invite, self.device)
        if double:
            self.send(invite, self.device)
        threading.Thread(target=self.watch, args=(call, invite, hang_up), daemon=True).start()

    def watch(self, call, invite, hang_up):
        """Repeats a lost INVITE and hangs up when asked to."""
        wait = 0.5
        while call["state"] == "calling" and wait <= 8:
            time.sleep(wait)
            wait *= 2
            if call["state"] == "calling":
                self.send(invite, self.device)
        if call["state"] == "calling":
            self.log("no answer from the device")
        if hang_up is not None:
            time.sleep(max(0, call["start"] + hang_up - time.time()))
            if call["state"] == "ringing":
                self.log("hanging up")
                self.send(self.request("CANCEL", call, extra="Content-Length: 0\r\n\r\n"),
                          self.device)

    def on_response(self, line, headers, address):
        call = self.calls.get(get(headers, "call-id"))
        status = int(line.split()[1])
        if not call or not get(headers, "cseq").endswith("INVITE"):
            return
        after = f"after {time.time() - call['start']:.1f} s"
        if status < 200:
            if call["state"] == "calling":
                call["state"] = "ringing"
                self.log(f"ringing ({line[8:]})")
            return
        branch = None if status >= 300 else "z9hG4bK" + secrets.token_hex(6)
        self.send(self.request("ACK", call, to=get(headers, "to"), branch=branch,
                               extra="Content-Length: 0\r\n\r\n"), address)
        if call["state"] not in ("ended", "answered"):
            call["state"] = "ended" if status >= 300 else "answered"
            self.log(f"call ended by {line[8:]} {after}" if status >= 300 else f"answered {after}")

    def listen(self):
        while True:
            data, address = self.sock.recvfrom(8192)
            if not data.strip():
                continue  # Keep-alive
            line, headers = parse(data)
            if line.startswith("SIP/2.0"):
                self.on_response(line, headers, address)
            elif line.startswith("REGISTER"):
                self.on_register(headers, address)
            elif line.startswith("BYE"):
                self.reply("200 OK", headers, address)
                self.log("device hung up")


def local_ip():
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
        probe.connect(("192.0.2.1", 9))  # Sends nothing, only picks the interface
        return probe.getsockname()[0]


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--port", type=int, default=5060)
    parser.add_argument("--bind", default="0.0.0.0")
    parser.add_argument("--ip", help="address the device should use, detected by default")
    parser.add_argument("--user", default="ringo")
    parser.add_argument("--password", default="ringo-test")
    args = parser.parse_args()
    args.ip = args.ip or local_ip()
    server = Server(args)
    threading.Thread(target=server.listen, daemon=True).start()
    print(f"Set in the panel: server {args.ip}, port {args.port}, "
          f"login {args.user}, password {args.password}", flush=True)
    for line in sys.stdin:
        words = line.split()
        if not words:
            continue
        if words[0] == "quit":
            break
        if words[0] == "call" and len(words) in (2, 3):
            server.call(words[1], float(words[2]) if len(words) == 3 else None)
        elif words[0] == "double" and len(words) == 2:
            server.call(words[1], double=True)
        elif words[0] == "hidden":
            server.call(None)
        elif words[0] == "wait" and len(words) == 2:  # For scripted tests
            time.sleep(float(words[1]))
        else:
            print("commands: call <number> [seconds] | double <number> | hidden | quit", flush=True)


if __name__ == "__main__":
    main()
