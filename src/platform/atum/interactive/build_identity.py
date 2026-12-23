"""Static source provenance for the exact self-contained runner, never a live lookup."""
import re
import subprocess
from pathlib import Path


SHA = re.compile(r"[0-9a-f]{40}")


def checkout_identity(root: Path):
    """An archive is unversioned; a modified checkout must not look like CI."""
    def git(*args):
        return subprocess.check_output(
            ["git", "-C", str(root), *args], stderr=subprocess.DEVNULL, text=True
        ).strip()
    try:
        if Path(git("rev-parse", "--show-toplevel")).resolve() != root.resolve():
            return "unknown", "unversioned"
        commit = git("rev-parse", "HEAD")
        if not SHA.fullmatch(commit):
            return "unknown", "unversioned"
        dirty = bool(git("status", "--porcelain", "--untracked-files=normal"))
        return commit, "dirty" if dirty else "clean"
    except (OSError, subprocess.CalledProcessError):
        return "unknown", "unversioned"


def label_text(commit, state):
    if state == "unversioned":
        return "unversioned"
    return commit[:12] + (" (local changes)" if state == "dirty" else "")


def label_markup(commit, state, resolution):
    # Only validated commit/state/resolution values reach the HTML template.
    if state not in ("clean", "dirty", "unversioned"):
        raise ValueError("Invalid build state")
    if state == "unversioned":
        if commit != "unknown":
            raise ValueError("Invalid unversioned build commit")
    elif not SHA.fullmatch(commit):
        raise ValueError("Invalid build commit")
    if resolution not in ("800×480", "1600×960"):
        raise ValueError("Invalid native resolution")
    return (f'<p id="buildIdentity">Build <code id="buildCommit" '
            f'data-source-commit="{commit}" data-build-state="{state}" '
            f'title="{commit}">{label_text(commit, state)}</code> · {resolution}</p>')


def require_public_identity(data, source_commit, resolution):
    """Reject stale, modified or wrong-profile input before writing public files."""
    if not SHA.fullmatch(source_commit):
        raise ValueError("Invalid publication source commit")
    expected = label_markup(source_commit, "clean", resolution).encode("utf-8")
    if data.count(expected) != 1:
        raise ValueError("Runner build identity does not match publication commit/profile")
