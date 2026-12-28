#!/usr/bin/env python3
"""Render and check the booth lines listed in Unreal/Source/Claims/Commentary.h.

Development tool. The game ships only the WAV files and never runs a model.
  uv run --offline --no-project --python 3.12 --with mlx-audio --with mlx-whisper \\
      python scripts/booth.py render [clip ...]   # missing clips, or the named ones
      python scripts/booth.py check               # transcribe every host line and compare
Loudness uses ffmpeg. Both models are read from the local Hugging Face cache.
"""
import difflib
import json
from pathlib import Path
import re
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "Assets/Booth"
TTS = "mlx-community/Qwen3-TTS-12Hz-1.7B-CustomVoice-4bit"
ASR = "mlx-community/whisper-large-v3-turbo"
STYLE = {
    "Ryan": "Energetic game show host, gleeful about other people's bad decisions. Brisk pace, crisp punchline.",
    "Aiden": "Deadpan late-night commentary. Dry, unimpressed, natural pace, tiny pause before the punchline.",
    "Crew": "A stagehand on a windy rooftop shouting a warning at the top of his voice, alarmed, fast, projecting far.",
    "Cast": "A man screaming in terror as he falls off a cliff, one long open-mouthed yell.",
}
# Counting in has 0.7 s a number, so these are clipped short.
COUNT = "Film set announcer counting in a take: one short, loud, excited word."
SPEAKER = {"Crew": "Eric", "Cast": "Eric"}   # other built-in voices, so nobody sounds like the hosts
TARGET, CEILING = -17.0, -1.5   # LUFS, dBTP


def script():
    text = (ROOT / "Unreal/Source/Claims/Commentary.h").read_text(encoding="utf-8")
    return re.findall(r'\{"([\w-]+)",(Ryan|Aiden|Crew|Cast),"([^"]+)"\}', text)


def loudness(path):
    log = subprocess.run(["ffmpeg", "-hide_banner", "-nostats", "-i", str(path), "-af",
                          "loudnorm=print_format=json", "-f", "null", "-"], capture_output=True, text=True).stderr
    data = json.loads(log[log.rindex("{"):log.rindex("}") + 1])
    return float(data["input_i"]), float(data["input_tp"])


def master(source, target, extra=""):
    """Trim silence, then one gain for the whole line. The limiter only catches stray peaks."""
    trim = ("silenceremove=start_periods=1:start_threshold=-46dB:start_silence=0.04,areverse,"
            "silenceremove=start_periods=1:start_threshold=-46dB:start_silence=0.12,areverse") + extra
    with tempfile.TemporaryDirectory() as folder:
        cut = Path(folder) / "cut.wav"
        subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", str(source), "-af", trim, "-ar", "24000", "-ac", "1", str(cut)], check=True)
        gain = 0.0
        for _ in range(4):
            done = Path(folder) / "done.wav"
            subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", str(cut), "-af",
                            f"volume={gain}dB,aresample=96000,alimiter=limit={10 ** (CEILING / 20)}:level=0:attack=2:release=40,aresample=24000",
                            "-c:a", "pcm_s16le", "-bitexact", str(done)], check=True)
            level, _ = loudness(done)
            if abs(level - TARGET) < .2:
                break
            gain += TARGET - level
        target.write_bytes(done.read_bytes())


def words(text):
    # Whisper may spell the golf timer as digits.
    text = re.sub(r"\b90\b", "ninety", text)
    for digit, word in (("3", "three"), ("2", "two"), ("1", "one")):
        text = re.sub(rf"\b{digit}\b", word, text)
    return re.sub(r"[^a-z0-9 ]", "", text.lower().replace("’", "").replace("-", " ")).split()


def listen(path):
    import mlx_whisper
    return mlx_whisper.transcribe(str(path), path_or_hf_repo=ASR, language="en")["text"].strip()


def match(text, heard):
    return difflib.SequenceMatcher(None, words(text), words(heard)).ratio()


def render(names):
    import mlx.core as mx
    import numpy as np
    import wave
    from mlx_audio.tts.utils import load_model
    model = load_model(TTS)
    for clip, host, text in script():
        target = OUT / f"{clip}.wav"
        if names and clip not in names or not names and target.exists():
            continue
        best = None
        for seed in [2028] if host == "Cast" else range(2027, 2033):   # nobody can transcribe a yell: this one was picked by its pitch track
            mx.random.seed(seed)
            audio = np.concatenate([np.array(r.audio) for r in model.generate_custom_voice(
                text=text.replace("’", "'"), speaker=SPEAKER.get(host, host), language="English", instruct=COUNT if clip.startswith("count-") else STYLE[host], max_tokens=40 if host == "Cast" else 160)])
            with tempfile.TemporaryDirectory() as folder:
                raw = Path(folder) / "raw.wav"
                with wave.open(str(raw), "wb") as f:
                    f.setnchannels(1); f.setsampwidth(2); f.setframerate(24000)
                    f.writeframes((np.clip(audio, -1, 1) * 32767).astype("<i2").tobytes())
                done = Path(folder) / "done.wav"
                # He draws breath before he yells, and runs out of it.
                master(raw, done, ",atrim=0.23:1.10,asetpts=PTS-STARTPTS,afade=in:d=0.02,afade=out:st=0.6:d=0.27" if host == "Cast" else "")
                heard, seconds = listen(done), (done.stat().st_size - 44) / 48000
                # Prefer exact words, then a comfortable 2.2 to 3.4 words per second.
                pace = len(words(text)) / seconds
                score = match(text, heard) - .15 * max(0, 2.2 - pace, pace - 3.4)
                if "?" in heard and "?" not in text:   # a rising read spoils a flat punchline
                    score -= .2
                if best is None or score > best[0]:
                    best = (score, seed, heard, seconds, done.read_bytes())
            if best[0] > .999:
                break
        target.write_bytes(best[4])
        print(f"{clip:18} {host:5} seed {best[1]} {best[3]:.2f}s  score {best[0]:.2f}  {best[2]}", flush=True)


def check():
    bad = 0
    for clip, host, text in script():
        path = OUT / f"{clip}.wav"
        level, peak = loudness(path)
        heard = listen(path)
        ok = (host == "Cast" or match(text, heard) > .999) and abs(level - TARGET) < 1 and peak < -.9
        bad += not ok
        print(f"{'ok ' if ok else 'BAD'} {clip:18} {level:6.1f} LUFS {peak:5.1f} dBTP  {heard}", flush=True)
    sys.exit(bool(bad))


if __name__ == "__main__":
    command = sys.argv[1] if len(sys.argv) > 1 else ""
    if command == "render":
        render(sys.argv[2:])
    elif command == "master":   # re-level existing clips in place
        for name in sys.argv[2:]:
            master(OUT / f"{name}.wav", OUT / f"{name}.wav")
    elif command == "check":
        check()
    else:
        sys.exit(__doc__)
