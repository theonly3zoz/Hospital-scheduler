import atexit
import json
import os
import subprocess
import threading


def sanitize_arg(value) -> str:
    """Convert argument to string and strip characters that could break the pipe protocol."""
    if value is None:
        return ""
    text = str(value)
    return text.replace("|", " ").replace("\r", " ").replace("\n", " ")


class SchedulerBridge:
    """Thread-safe bridge to a single persistent `scheduler.exe --cli-api` process."""

    def __init__(self, exe_path: str, data_dir: str = "data") -> None:
        self.exe_path = os.path.abspath(exe_path)
        self.data_dir = os.path.abspath(data_dir)
        os.makedirs(self.data_dir, exist_ok=True)
        self._lock = threading.Lock()
        self._proc: subprocess.Popen | None = None
        self._closed = False
        atexit.register(self.close)
        with self._lock:
            self._ensure_running_locked()

    def _spawn_locked(self) -> None:
        if not os.path.isfile(self.exe_path):
            raise FileNotFoundError(f"Scheduler executable not found: {self.exe_path}")

        self._proc = subprocess.Popen(
            [self.exe_path, "--cli-api", "--data-dir", self.data_dir],
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
            encoding="utf-8",
            bufsize=1,
        )
        # Immediately verify pipe and load data from data_dir
        resp = self._raw_exchange_locked("LOAD")
        if not resp.get("ok"):
            raise RuntimeError(f"Failed to initialize scheduler data: {resp}")

    def _ensure_running_locked(self) -> None:
        if self._closed:
            raise RuntimeError("SchedulerBridge is closed")
        if self._proc is None or self._proc.poll() is not None:
            self._spawn_locked()

    def _raw_exchange_locked(self, line: str) -> dict:
        assert self._proc is not None
        assert self._proc.stdin is not None
        assert self._proc.stdout is not None

        self._proc.stdin.write(line + "\n")
        self._proc.stdin.flush()

        raw = self._proc.stdout.readline()
        if not raw:
            stderr_out = ""
            if self._proc.stderr is not None:
                stderr_out = self._proc.stderr.read()
            raise RuntimeError(f"Scheduler process closed stdout unexpectedly. {stderr_out}".strip())
        return json.loads(raw)

    def send(self, cmd: str, *args, auto_save: bool = False) -> dict:
        clean_parts = [sanitize_arg(cmd)] + [sanitize_arg(a) for a in args]
        line = "|".join(clean_parts)

        with self._lock:
            try:
                self._ensure_running_locked()
                resp = self._raw_exchange_locked(line)
            except (BrokenPipeError, OSError, RuntimeError):
                # Auto-restart once if the child process exited unexpectedly
                self._terminate_proc_locked()
                self._spawn_locked()
                resp = self._raw_exchange_locked(line)

            if auto_save and resp.get("ok"):
                save_resp = self._raw_exchange_locked("SAVE")
                if not save_resp.get("ok"):
                    return save_resp

            return resp

    def _terminate_proc_locked(self) -> None:
        if self._proc is None:
            return
        try:
            if self._proc.poll() is None:
                if self._proc.stdin is not None:
                    try:
                        self._proc.stdin.write("QUIT\n")
                        self._proc.stdin.flush()
                    except OSError:
                        pass
                try:
                    self._proc.wait(timeout=2)
                except subprocess.TimeoutExpired:
                    self._proc.terminate()
                    self._proc.wait(timeout=2)
        except Exception:
            try:
                self._proc.kill()
            except Exception:
                pass
        finally:
            self._proc = None

    def close(self) -> None:
        with self._lock:
            self._closed = True
            self._terminate_proc_locked()
