#!/usr/bin/env python3
import argparse
import socket
import struct
import threading
import time


def send_frame(sock, text: str):
    data = text.encode()
    sock.sendall(struct.pack("!I", len(data)) + data)


def recv_frame(sock):
    hdr = b""
    while len(hdr) < 4:
        chunk = sock.recv(4 - len(hdr))
        if not chunk:
            return None
        hdr += chunk
    n = struct.unpack("!I", hdr)[0]
    body = b""
    while len(body) < n:
        chunk = sock.recv(n - len(body))
        if not chunk:
            return None
        body += chunk
    return body.decode(errors="replace")


def worker(host, port, idx, messages):
    with socket.create_connection((host, port), timeout=5) as s:
        s.settimeout(5)
        recv_frame(s)  # welcome
        send_frame(s, f"LOGIN user{idx}")
        recv_frame(s)
        send_frame(s, "JOIN bench")
        recv_frame(s)
        for i in range(messages):
            send_frame(s, f"MSG hello-{idx}-{i}")
        send_frame(s, "QUIT")


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--host", default="127.0.0.1")
    p.add_argument("--port", type=int, default=5005)
    p.add_argument("--clients", type=int, default=100)
    p.add_argument("--messages", type=int, default=5)
    args = p.parse_args()

    start = time.time()
    threads = []
    for i in range(args.clients):
        t = threading.Thread(target=worker, args=(args.host, args.port, i, args.messages), daemon=True)
        t.start()
        threads.append(t)
    for t in threads:
        t.join()
    cost = time.time() - start
    total = args.clients * args.messages
    print(f"clients={args.clients} messages={total} cost={cost:.3f}s approx_qps={total / cost:.1f}")


if __name__ == "__main__":
    main()
