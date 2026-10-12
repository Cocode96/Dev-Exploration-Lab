"""Additive player-control ABI; the old single-bot environment remains supported."""
import ctypes as C
import numpy as np
from environment import Environment


class LeagueEnvironment(Environment):
    def __init__(self, index=0):
        super().__init__(index)
        fp, ip = C.POINTER(C.c_float), C.POINTER(C.c_int)
        self.dll.arena_league_version.restype = C.c_int
        if self.dll.arena_league_version() != 1:
            raise RuntimeError("Unsupported league ABI; rebuild with build.cmd")
        self.dll.arena_player_observe.argtypes = [C.c_int, fp]
        self.dll.arena_league_step.argtypes = [C.c_int, C.c_int, C.c_int, fp, ip, fp, fp]
        self.player_x = (C.c_float * 32)()

    def player_observation(self):
        if self.dll.arena_player_observe(self.index, self.player_x):
            raise RuntimeError("Player observation failed")
        return np.array(self.player_x, dtype=np.float32)

    def advance(self, boss_action, player_action):
        if self.dll.arena_league_step(self.index, boss_action, player_action,
                                      self.x, self.mask, self.player_x, self.result):
            raise RuntimeError("League step failed or illegal action")
        x, mask = self.observation()
        r, done, seconds, win, loss, decision = self.result
        return x, mask, np.array(self.player_x, dtype=np.float32), float(r), bool(done), float(seconds), bool(win), bool(loss), bool(decision)


def player_mask(x):
    mask = np.ones(18, dtype=bool)
    mask[9:] = x[12] <= 0  # identical dodge cooldown to the human player
    return mask
