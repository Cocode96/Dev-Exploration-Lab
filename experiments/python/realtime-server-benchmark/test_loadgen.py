"""Fault injection without a real listening port: scheduled traffic must not wait for ACKs."""
import argparse
import asyncio
import json
import tempfile
import time
import unittest
from pathlib import Path
from unittest.mock import patch

from loadgen import run
from protocol import pack


class FakeSocket:
    def __init__(self, mode):
        self.mode = mode
        self.queue = asyncio.Queue()
        self.closed = False

    def __aiter__(self):
        return self

    async def __anext__(self):
        item = await self.queue.get()
        if item is None:
            raise StopAsyncIteration
        return item

    async def send(self, data):
        if self.closed:
            raise ConnectionError("injected closed peer")
        seq = json.loads(data)[0]
        if self.mode == "ack":
            self.queue.put_nowait(pack(["ack", seq, 0, 0, 0, 0, 0, 0], 128))
        elif self.mode == "close":
            self.closed = True
            self.queue.put_nowait(None)

    async def close(self):
        self.closed = True


class LoadgenAccountingTests(unittest.TestCase):
    def exercise(self, mode):
        async def mock_connect(*args, **kwargs):
            if mode == "connect_error":
                raise ConnectionError("injected connect failure")
            return FakeSocket(mode)

        with tempfile.TemporaryDirectory() as folder:
            output = str(Path(folder) / "result.json")
            args = argparse.Namespace(clients=2, rate=20, room_size=2, scenario="echo",
                                      start=time.perf_counter()+.1, warmup=0, duration=.25,
                                      timeout=.05, cpus=[4,5,6,7], output=output)
            with patch("loadgen.connect", mock_connect):
                asyncio.run(run(args))
            return json.loads(Path(output).read_text())

    def test_replies_complete_every_scheduled_input(self):
        r = self.exercise("ack")
        self.assertEqual((r["sent"], r["completed"], r["missing"]), (10, 10, 0))
        self.assertEqual(r["disconnects"], 0)

    def test_no_replies_does_not_reduce_offered_load(self):
        r = self.exercise("blackhole")
        self.assertEqual((r["target_inputs"], r["sent"], r["completed"], r["timeout_count"]), (10, 10, 0, 10))

    def test_normal_peer_close_is_counted_as_disconnect(self):
        r = self.exercise("close")
        self.assertEqual(r["disconnects"], 2)
        self.assertEqual(r["send_errors"], 2)
        self.assertGreater(r["not_sent"], 0)
        self.assertEqual(r["missing"], r["sent"] - r["completed"])

    def test_connection_failure_does_not_remove_target(self):
        r = self.exercise("connect_error")
        self.assertEqual((r["target_inputs"],r["sent"],r["not_sent"],r["connect_errors"]), (10,0,10,2))


if __name__ == "__main__":
    unittest.main(verbosity=2)
