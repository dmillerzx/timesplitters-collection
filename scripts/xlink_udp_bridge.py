"""Multi-platform System Link / XLink Kai Layer-2 UDP Ethernet switch & peer bridge.

Compatible with DirectXbox-Recomp (RECOMP_SYSLINK=udp) and xemu UDP tunnels.
"""

import argparse
import socket
import sys
import time

BROADCAST_MAC = b"\xff\xff\xff\xff\xff\xff"


def parse_host_port(spec: str, default_port: int = 27610) -> tuple[str, int]:
    if ":" in spec:
        h, p = spec.rsplit(":", 1)
        return h or "0.0.0.0", int(p)
    return spec, default_port


class LearningSwitch:
    """In-memory Layer-2 Ethernet switch over UDP (up to 16 consoles)."""

    def __init__(self, ttl: float = 60.0):
        self.ttl = ttl
        self.peers: dict[tuple[str, int], float] = {}
        self.mac_table: dict[bytes, tuple[str, int]] = {}

    def prune(self, now: float) -> None:
        stale = [addr for addr, ts in self.peers.items() if now - ts > self.ttl]
        for addr in stale:
            del self.peers[addr]
        stale_macs = [m for m, addr in self.mac_table.items() if addr not in self.peers]
        for m in stale_macs:
            del self.mac_table[m]

    def route(self, frame: bytes, src_addr: tuple[str, int], now: float) -> list[tuple[str, int]]:
        if len(frame) < 14:
            return []
        self.prune(now)
        self.peers[src_addr] = now
        dst_mac = frame[0:6]
        src_mac = frame[6:12]
        self.mac_table[src_mac] = src_addr

        if dst_mac == BROADCAST_MAC or (dst_mac[0] & 1):
            return [a for a in self.peers if a != src_addr]
        owner = self.mac_table.get(dst_mac)
        if owner and owner != src_addr:
            return [owner]
        return [a for a in self.peers if a != src_addr]


def run_self_test() -> int:
    s_hub = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s_a = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s_b = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        s_hub.bind(("127.0.0.1", 0))
        s_a.bind(("127.0.0.1", 0))
        s_b.bind(("127.0.0.1", 0))
        for s in (s_hub, s_a, s_b):
            s.settimeout(2.0)

        hub_addr = s_hub.getsockname()
        addr_a = s_a.getsockname()
        addr_b = s_b.getsockname()
        mac_a = b"\x00\x50\xf2\x00\x00\x01"
        mac_b = b"\x00\x50\xf2\x00\x00\x02"
        sw = LearningSwitch()

        def pump_one():
            pkt, src = s_hub.recvfrom(4096)
            for dst in sw.route(pkt, src, time.monotonic()):
                s_hub.sendto(pkt, dst)

        # 1. Console B sends broadcast discovery; A hasn't spoken yet so flood learns B.
        bcast_b = BROADCAST_MAC + mac_b + b"\x08\x00" + b"XNET_DISCOVER"
        s_b.sendto(bcast_b, hub_addr)
        pump_one()

        # 2. Console A sends broadcast discovery; switch forwards to B.
        bcast_a = BROADCAST_MAC + mac_a + b"\x08\x00" + b"XNET_DISCOVER"
        s_a.sendto(bcast_a, hub_addr)
        pump_one()
        got_b, _ = s_b.recvfrom(4096)
        assert got_b == bcast_a, "Broadcast from A did not reach B"

        # 3. Console B sends unicast reply to mac_a; switch routes directly to A.
        uni_b_to_a = mac_a + mac_b + b"\x08\x00" + b"XNET_REPLY"
        s_b.sendto(uni_b_to_a, hub_addr)
        targets = None
        pkt, src = s_hub.recvfrom(4096)
        targets = sw.route(pkt, src, time.monotonic())
        assert targets == [addr_a], f"Expected unicast to {addr_a}, got {targets}"
        s_hub.sendto(pkt, targets[0])
        got_a, _ = s_a.recvfrom(4096)
        assert got_a == uni_b_to_a, "Unicast reply did not reach A"

        print("xlink_udp_bridge --self-test: PASS (broadcast flood + MAC learning + unicast verified)")
        return 0
    finally:
        for s in (s_hub, s_a, s_b):
            s.close()


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--mode", choices=["hub", "peer"], default="hub")
    ap.add_argument("--listen", default="0.0.0.0:27610")
    ap.add_argument("--remote", help="Remote host:port for peer mode")
    ap.add_argument("--self-test", action="store_true", help="Run loopback switch verification")
    args = ap.parse_args()

    if args.self_test:
        return run_self_test()

    host, port = parse_host_port(args.listen, 27610)
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    if sys.platform == "win32" and hasattr(socket, "SIO_UDP_CONNRESET"):
        sock.ioctl(socket.SIO_UDP_CONNRESET, False)
    sock.bind((host, port))

    if args.mode == "peer":
        if not args.remote:
            print("error: --remote host:port required in peer mode", file=sys.stderr)
            return 1
        remote_host, remote_port = parse_host_port(args.remote, 27610)
        remote = (socket.gethostbyname(remote_host), remote_port)
        local_client = None
        print(f"XLink UDP peer bridge listening on {host}:{port} <-> {remote[0]}:{remote[1]}", flush=True)
        while True:
            try:
                data, src = sock.recvfrom(4096)
            except OSError:
                continue
            if src == remote:
                if local_client:
                    sock.sendto(data, local_client)
            else:
                local_client = src
                sock.sendto(data, remote)
    else:
        sw = LearningSwitch()
        print(f"XLink UDP learning switch listening on {host}:{port}", flush=True)
        while True:
            try:
                data, src = sock.recvfrom(4096)
            except OSError:
                continue
            for dst in sw.route(data, src, time.monotonic()):
                sock.sendto(data, dst)


if __name__ == "__main__":
    sys.exit(main())
