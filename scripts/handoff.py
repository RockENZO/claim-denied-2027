#!/usr/bin/env python3
"""Serial handoff for agents sharing a Git repository and its linked worktrees."""
import argparse
from datetime import datetime, timezone
import json
from pathlib import Path
import re
import secrets
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
LOCK = "refs/agent-handoff/active"
DOCS = {"AGENT_HANDOFF.md", "BACKLOG.md", "DEVELOPMENT_LOG.md"}


def git(*args, data=None, check=True):
    result = subprocess.run(["git", *args], cwd=ROOT, input=data, text=True,
                            stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if check and result.returncode:
        raise RuntimeError(result.stderr.strip() or "Git command failed: " + args[0])
    return result.stdout.strip()


def active():
    return git("rev-parse", "--verify", "--quiet", LOCK, check=False)


def read_lock(oid):
    return json.loads(git("cat-file", "blob", oid))


def clean_main():
    if git("branch", "--show-current") != "main":
        raise RuntimeError("Use the project main checkout. Do not switch another agent's branch.")
    if git("status", "--porcelain"):
        raise RuntimeError("Uncommitted changes found. Preserve them and inspect ownership.")
    for marker in ("MERGE_HEAD", "CHERRY_PICK_HEAD", "REVERT_HEAD", "rebase-merge", "rebase-apply"):
        if (ROOT / git("rev-parse", "--git-path", marker)).exists():
            raise RuntimeError("Git operation in progress: " + marker)
    return git("rev-parse", "HEAD")


def sync():
    git("fetch", "--no-tags", "origin", "refs/heads/main:refs/remotes/origin/main")
    return git("rev-parse", "origin/main")


def pending():
    text = (ROOT / "BACKLOG.md").read_text(encoding="utf-8")
    return re.findall(r"^\| ([A-Z]+-[0-9]+) \| READY \|", text, re.M)


def claim(agent):
    prior = active()
    if prior:
        raise RuntimeError("BUSY " + str(read_lock(prior)))
    # Git's compare-and-swap creates the ref only if it is still absent.
    info = dict(agent=agent, started=datetime.now(timezone.utc).isoformat(),
                run=secrets.token_hex(12))
    oid = git("hash-object", "-w", "--stdin", data=json.dumps(info))
    git("update-ref", LOCK, oid, "0" * len(oid))
    try:
        base = clean_main()
        latest = sync()
        if latest != base:
            git("merge-base", "--is-ancestor", base, latest)
            if clean_main() != base:
                raise RuntimeError("Checkout changed while fetching.")
            git("merge", "--ff-only", latest)
        if clean_main() != latest:
            raise RuntimeError("Local and remote main differ.")
        tasks = pending()
        if not tasks:
            raise RuntimeError("No READY task. Review the backlog with the user.")
        info.update(task=tasks[0], base=latest)
        claimed = git("hash-object", "-w", "--stdin", data=json.dumps(info))
        git("update-ref", LOCK, claimed, oid)
    except Exception:
        git("update-ref", "-d", LOCK, oid)
        raise
    print(json.dumps(info, ensure_ascii=False))


def end(action, run):
    oid = active()
    if not oid:
        raise RuntimeError("No active session.")
    info = read_lock(oid)
    if info["run"] != run or not info.get("base"):
        raise RuntimeError("Wrong run or incomplete claim. No changes made.")
    head = clean_main()
    if action == "cancel":
        if head != info["base"]:
            raise RuntimeError("Commits exist. Review and finish the handoff.")
    else:
        git("merge-base", "--is-ancestor", info["base"], head)
        changed = set(git("diff", "--name-only", info["base"], head).splitlines())
        if not DOCS.issubset(changed):
            raise RuntimeError("Update and commit all three handoff documents.")
        task = info["task"]
        backlog = (ROOT / "BACKLOG.md").read_text(encoding="utf-8")
        log = git("diff", "-U0", info["base"], head, "--", "DEVELOPMENT_LOG.md")
        if not re.search(r"^\| " + task + r" \| (DONE|BLOCKED) \|", backlog, re.M):
            raise RuntimeError("Record DONE or BLOCKED for " + task)
        if not any(line.startswith("+") and task in line for line in log.splitlines()):
            raise RuntimeError("Missing log entry for " + task)
        if not pending():
            raise RuntimeError("Leave a concrete READY task for the next run.")
        remote = sync()
        if git("merge-base", remote, head) != remote:
            raise RuntimeError("Remote advanced. Inspect before integrating. Lock retained.")
        if active() != oid or clean_main() != head:
            raise RuntimeError("Session or checkout changed.")
        git("push", "origin", head + ":refs/heads/main")
        if git("ls-remote", "origin", "refs/heads/main").split()[0] != head or clean_main() != head:
            raise RuntimeError("Unable to verify the handoff. Lock retained.")
    git("update-ref", "-d", LOCK, oid)
    print(action, info["task"], head)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("status")
    sub.add_parser("claim").add_argument("agent", choices=["codex", "claude"])
    for cmd in ("finish", "cancel"):
        sub.add_parser(cmd).add_argument("run")
    args = parser.parse_args()
    if args.command == "status":
        oid = active()
        print(json.dumps(read_lock(oid) if oid else {"state": "FREE", "local_queue": pending()}))
    elif args.command == "claim":
        claim(args.agent)
    else:
        end(args.command, args.run)


if __name__ == "__main__":
    try:
        main()
    except (RuntimeError, ValueError, OSError, IndexError) as error:
        sys.exit(str(error))
