"""Wire contract. Integer millimetres, server monotonic milliseconds, no DB."""
import json
import atexit
import ctypes
import sys

INPUT_BYTES = ACK_BYTES = 128
TICK_MS = 100
QUEUE_SIZE = 256


def high_resolution_timer():
    if sys.platform == "win32":
        if ctypes.windll.winmm.timeBeginPeriod(1) != 0:
            raise RuntimeError("timeBeginPeriod(1) failed")
        atexit.register(ctypes.windll.winmm.timeEndPeriod, 1)


def pack(value, size):
    data = json.dumps(value, separators=(",", ":"), ensure_ascii=True).encode()
    if len(data) > size:
        raise ValueError("wire envelope overflow")
    return data + b" " * (size - len(data))


class Player:
    def __init__(self, pid):
        self.pid = pid
        self.x = self.y = self.seq = self.phase = self.fid = self.catches = 0
        self.started = 0
        self.cache = {}

    def advance(self, now):
        if self.phase in (1, 2):
            age = now - self.started
            self.phase = 4 if age > 1000 else (2 if age >= 500 else 1)

    def row(self):
        return [self.pid, self.x, self.y, self.phase, self.fid, self.catches]

    def handle(self, data, now):
        # [sequence, operation, dx, dy, dt_ms, fishing_id]; identical strict validation.
        if (not isinstance(data, list) or len(data) != 6
                or any(type(v) is not int or abs(v) > 1_000_000 for v in data)):
            return pack(["ack", -1, 1, self.x, self.y, self.phase, self.fid, self.catches], ACK_BYTES)
        seq, op, dx, dy, dt, fid = data
        if seq in self.cache:
            return self.cache[seq]
        self.advance(now)
        code = 0
        if seq <= self.seq:
            code = 2
        else:
            self.seq = seq
            if op == 0:
                pass
            elif op == 1:
                if dt < 1 or dt > 200 or dx * dx + dy * dy > (5 * dt) ** 2:
                    code = 3
                elif abs(self.x + dx) > 10000 or abs(self.y + dy) > 10000:
                    code = 4
                else:
                    self.x += dx
                    self.y += dy
            elif op == 2:
                if fid <= self.fid:
                    code = 5
                elif self.phase in (1, 2):
                    code = 6
                else:
                    self.fid, self.started, self.phase = fid, now, 1
            elif op == 3:
                if fid != self.fid or self.phase not in (1, 2):
                    code = 5
                elif self.phase == 1:
                    self.phase, code = 4, 7
                else:
                    self.phase = 3
                    self.catches += 1
            else:
                code = 8
        response = pack(["ack", seq, code, self.x, self.y, self.phase, self.fid, self.catches], ACK_BYTES)
        self.cache[seq] = response
        if len(self.cache) > 128:
            del self.cache[next(iter(self.cache))]
        return response
