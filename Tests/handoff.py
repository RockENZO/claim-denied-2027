"""Run the collaboration protocol against a disposable local remote."""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import json
import shutil
import subprocess
import sys
import tempfile

with tempfile.TemporaryDirectory() as temp:
    root = Path(temp)
    repo = root / "game checkout"
    remote = root / "origin.git"

    def git(*args, cwd=repo):
        return subprocess.run(["git", *args], cwd=cwd, check=True, capture_output=True,
                              text=True).stdout.strip()

    def agent(*args, cwd=repo, ok=True):
        result = subprocess.run([sys.executable, "scripts/handoff.py", *args],
                                cwd=cwd, capture_output=True, text=True)
        if ok is not None:
            assert (result.returncode == 0) == ok, result.stderr
        return result

    def state(cwd=repo):
        return json.loads(agent("status", cwd=cwd).stdout)

    def commit(message, cwd=repo):
        git("add", ".", cwd=cwd)
        git("-c", "user.name=Test", "-c", "user.email=test@example.invalid",
            "commit", "-m", message, cwd=cwd)

    git("init", "-b", "main", "--bare", str(remote), cwd=root)
    git("init", "-b", "main", str(repo), cwd=root)
    git("remote", "add", "origin", str(remote))
    (repo / "scripts").mkdir()
    shutil.copy(Path(__file__).resolve().parents[1] / "scripts/handoff.py", repo / "scripts")
    queue = repo / "BACKLOG.md"
    queue.write_text("| AA-01 | READY |\n| BB-02 | READY |\n")
    log = repo / "DEVELOPMENT_LOG.md"
    notes = repo / "AGENT_HANDOFF.md"
    log.write_text("Start\n")
    notes.write_text("First\n")
    commit("baseline")
    git("push", "origin", "main")
    other = root / "linked"
    git("worktree", "add", "--detach", str(other))
    with ThreadPoolExecutor(max_workers=2) as pool:
        results = list(pool.map(lambda name: agent("claim", name, ok=None), ["codex", "claude"]))
    assert sum(r.returncode == 0 for r in results) == 1
    current = state()
    assert current == state(other) and current["task"] == "AA-01"
    run = current["run"]
    agent("cancel", "wrong-run", ok=False)
    agent("finish", run, ok=False)
    assert state() == current
    agent("cancel", run)
    notes.write_text("Uncommitted user work\n")
    agent("claim", "claude", ok=False)
    assert state()["state"] == "FREE" and notes.read_text().startswith("Uncommitted")
    notes.write_text("First\n")
    run = json.loads(agent("claim", "claude").stdout)["run"]
    queue.write_text(queue.read_text().replace("AA-01 | READY", "AA-01 | DONE"))
    log.write_text("AA-01 tested\n")
    notes.write_text("Next BB-02\n")
    commit("handoff")
    agent("cancel", run, ok=False)
    agent("finish", run)
    assert git("rev-parse", "HEAD") == git("rev-parse", "main", cwd=remote)
    assert state()["local_queue"] == ["BB-02"]
    peer = root / "separate clone"
    git("clone", str(remote), str(peer))
    (peer / "latest").write_text("peer update")
    commit("other update", peer)
    git("push", "origin", "main", cwd=peer)
    current = json.loads(agent("claim", "codex").stdout)
    assert current["task"] == "BB-02" and (repo / "latest").is_file()
    (peer / "latest").write_text("concurrent peer update")
    commit("advance remote", peer)
    git("push", "origin", "main", cwd=peer)
    queue.write_text("| BB-02 | BLOCKED |\n| CC-03 | READY |\n")
    log.write_text("BB-02 blocked\n" + log.read_text())
    notes.write_text("Next CC-03\n")
    commit("local progress")
    assert "Remote advanced" in agent("finish", current["run"], ok=False).stderr
    assert state() == current and git("rev-parse", "HEAD", cwd=peer) == git("rev-parse", "main", cwd=remote)
    git("-c", "user.name=Test", "-c", "user.email=test@example.invalid",
        "merge", "--no-edit", "origin/main")
    agent("finish", current["run"])
    assert state()["state"] == "FREE" and (repo / "latest").read_text() == "concurrent peer update"
    print("PASS: concurrent claims, shared worktree lock, wrong owner, dirty tree, release, fast-forward and remote conflict")
