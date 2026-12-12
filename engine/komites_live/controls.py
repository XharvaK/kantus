"""One voice's Komites Live controls: every protocol field, mapped to what the port's
`Voice.set_controls(**kw)` takes, plus the conditioning row count.

Pure Python (no torch): the mapping is testable without a GPU. The style-token arithmetic
follows HelloA2A's `styleTokens()` in host.js; the defaults follow the protocol and the port's
DEFAULT_CONTROLS."""
from komites_live.style import at_levels

ROLE_NAMES = ("bass", "drums", "other", "bass+drums", "bass+other", "drums+other", "bass+drums+other")

LEVELS = 12


class VoiceControls:
    def __init__(self):
        self.role = None
        self.tokens = None
        self.styleLevels = 6
        self.cfgStyle = 1.4
        self.cfgAudio = 0.6
        self.cfgRole = 3.6
        self.temperature = 1.0
        self.topK = 30
        self.mirror = 0.0
        self.mirrorMode = "guided"
        self.mirrorObeysRole = False
        self.tighterStyle = False
        self.coarseStyle = -0.7
        self.fineStyle = -0.7
        self.cutoff = 3.0
        self.styleLink = False
        self.memory = 1.0
        self.styleNudge = [0, 0, 0]
        self.wander = 0.0
        self.listenFirstFrames = 0
        self.tacet = False
        self.live_tokens = None
        self._seed = None
        self._wander_acc = 0.0

    def apply(self, msg):
        if "role" in msg:
            role = msg["role"]
            if role is not None and role not in ROLE_NAMES:
                raise ValueError("unknown role %r" % (role,))
            self.role = role
        if "styleTokens" in msg:
            self.tokens = [int(t) for t in msg["styleTokens"]][:LEVELS]
        if "styleLevels" in msg:
            self.styleLevels = int(msg["styleLevels"])
        if "cfgStyle" in msg:
            self.cfgStyle = msg["cfgStyle"]
        if "cfgAudio" in msg:
            self.cfgAudio = msg["cfgAudio"]
        if "cfgRole" in msg:
            self.cfgRole = msg["cfgRole"]
        if "temperature" in msg:
            self.temperature = msg["temperature"]
        if "topK" in msg:
            self.topK = int(msg["topK"])
        if "mirror" in msg:
            m = msg["mirror"]
            self.mirror = (1.0 if m else 0.0) if isinstance(m, bool) else float(m)
        if "mirrorMode" in msg:
            mode = msg["mirrorMode"]
            if mode not in ("guided", "classic"):
                raise ValueError("mirrorMode must be guided or classic")
            self.mirrorMode = mode
        if "mirrorObeysRole" in msg:
            self.mirrorObeysRole = bool(msg["mirrorObeysRole"])
        if "tighterStyle" in msg:
            self.tighterStyle = bool(msg["tighterStyle"])
        if "styleLink" in msg:
            self.styleLink = bool(msg["styleLink"])
        if "coarseStyle" in msg or "fineStyle" in msg:
            if self.styleLink and "coarseStyle" in msg and "fineStyle" not in msg:
                self.fineStyle = msg["coarseStyle"]
                self.coarseStyle = msg["coarseStyle"]
            elif self.styleLink and "fineStyle" in msg and "coarseStyle" not in msg:
                self.coarseStyle = msg["fineStyle"]
                self.fineStyle = msg["fineStyle"]
            else:
                if "coarseStyle" in msg:
                    self.coarseStyle = msg["coarseStyle"]
                if "fineStyle" in msg:
                    self.fineStyle = msg["fineStyle"]
        if "cutoff" in msg:
            self.cutoff = float(msg["cutoff"])
        if "memory" in msg:
            self.memory = float(msg["memory"])
        if "styleNudge" in msg:
            n = list(self.styleNudge)
            for i, x in enumerate(msg["styleNudge"][:3]):
                n[i] = int(x) % 1024
            self.styleNudge = n
        if "wander" in msg:
            self.wander = max(0.0, float(msg["wander"]))
            self._wander_acc = 0.0
        if "listenFirstFrames" in msg:
            self.listenFirstFrames = int(msg["listenFirstFrames"])
        if "tacet" in msg:
            self.tacet = bool(msg["tacet"])
        if "seed" in msg and msg["seed"] is not None:
            self._seed = int(msg["seed"])

    def set_live_tokens(self, tokens):
        self.live_tokens = None if tokens is None else [int(t) for t in tokens][:LEVELS]

    def tick(self, seconds):
        if self.wander <= 0:
            return False
        self._wander_acc += seconds
        changed = False
        while self._wander_acc >= self.wander:
            self._wander_acc -= self.wander
            self.styleNudge[2] = (self.styleNudge[2] + 1) % 1024
            changed = True
        return changed

    def rows(self):
        if self.mirrorMode != "guided":
            return 1
        return 2 if (self.tighterStyle or self.mirror != 0.0) else 1

    def needs_live_style(self):
        return self.rows() == 2 or (self.mirrorMode == "classic" and self.mirror >= 0.5)

    def take_seed(self):
        seed, self._seed = self._seed, None
        return seed

    def _style(self):
        base = self.tokens
        if self.mirrorMode == "classic" and self.live_tokens is not None:
            if base is None or self.mirror >= 0.5:
                return list(self.live_tokens)
        if base is None:
            return None
        n0, n1, n2 = self.styleNudge
        tweaked = []
        for i in range(LEVELS):
            if i >= len(base) or base[i] < 0:
                tweaked.append(-1)
                continue
            o = 0
            if i >= 1:
                o += n0
            if i >= 2:
                o += n1
            if i >= 3:
                o += n2
            tweaked.append((base[i] + o) % 1024)
        return tweaked

    def port_controls(self):
        style_tokens = self._style()
        live = None if self.live_tokens is None else at_levels(self.live_tokens, self.styleLevels)
        rows = self.rows()
        if self.mirrorMode == "classic":
            coarse = fine = 0.0
        elif self.mirror != 0.0:
            coarse = fine = self.mirror
        else:
            coarse, fine = self.coarseStyle, self.fineStyle
        return {
            "style": None if style_tokens is None else at_levels(style_tokens, self.styleLevels),
            "live_style": live,
            "role": None if self.role is None else ROLE_NAMES.index(self.role),
            "mirror_obeys_role": self.mirrorObeysRole,
            "cfg_musiccoca": self.cfgStyle,
            "cfg_audio": self.cfgAudio,
            "cfg_role": self.cfgRole,
            "temperature": self.temperature,
            "top_k": self.topK,
            "dad_alpha": self.memory,
            "logit_guidance": rows == 2,
            "coarse_style": coarse,
            "fine_style": fine,
            "cutoff": self.cutoff,
            "forced_silence_frames": self.listenFirstFrames,
            "force_silence": self.tacet,
        }
