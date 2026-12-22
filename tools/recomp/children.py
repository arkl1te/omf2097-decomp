"""Programs and folders that must not outlive the tool that made them, even when it is stopped.

Call clean_up_when_stopped() first; then start() instead of subprocess.Popen, run() instead of
subprocess.run, and temporary_folder() instead of tempfile.TemporaryDirectory.
"""
import contextlib
import os
import shutil
import signal
import subprocess
import sys
import tempfile
import threading

_lock = threading.Lock()
_running, _folders = set(), set()


def clean_up_when_stopped():
    for s in (signal.SIGTERM, signal.SIGINT, signal.SIGHUP):
        signal.signal(s, lambda number, frame: threading.Thread(target=_stop, args=(number,)).start())


def _stop(number):
    """Runs in its own thread, so that whoever holds the lock can finish. Never gives it back:
    nothing new may start."""
    _lock.acquire()
    for p in _running:
        p.kill()
    for p in _running:
        with contextlib.suppress(subprocess.TimeoutExpired):
            p.wait(5)
    for folder in _folders:
        shutil.rmtree(folder, ignore_errors=True)
    with contextlib.suppress(OSError):
        sys.stdout.flush()
    os._exit(128 + number)


def start(cmd, **options):
    with _lock:
        _running.difference_update([p for p in _running if p.returncode is not None])
        p = subprocess.Popen(cmd, **options)
        _running.add(p)
    return p


def run(cmd, timeout=None, **options):
    """Returns the program's output and errors (None unless piped)."""
    p = start(cmd, **options)
    try:
        return p.communicate(timeout=timeout)
    finally:
        p.kill()
        p.wait()


@contextlib.contextmanager
def temporary_folder(where=None):
    with _lock:
        folder = tempfile.mkdtemp(dir=where)
        _folders.add(folder)
    try:
        yield folder
    finally:
        shutil.rmtree(folder, ignore_errors=True)
        with _lock:
            _folders.discard(folder)
