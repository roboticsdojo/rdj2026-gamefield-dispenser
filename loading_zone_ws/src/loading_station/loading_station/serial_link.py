"""Line-based serial link to the loadingStation Arduino Mega."""
import queue
import threading
import time
from typing import Callable, Optional

import serial


class SerialLink:
    def __init__(self, port: str, baud: int = 115200, logger=None):
        self._port = port
        self._baud = baud
        self._log = logger
        self._ser: Optional[serial.Serial] = None
        self._thread: Optional[threading.Thread] = None
        self._stop = threading.Event()
        self._failed = False
        self._rx: "queue.Queue[str]" = queue.Queue()
        self._write_lock = threading.Lock()
        self.ready = threading.Event()  # set when the READY banner is seen

    # ------------------------------------------------------------ logging
    def _warn(self, msg):
        if self._log:
            self._log.warning(msg)

    def _debug(self, msg):
        if self._log:
            self._log.debug(msg)

    # --------------------------------------------------------- connection
    @property
    def is_open(self) -> bool:
        return (self._ser is not None and self._ser.is_open
                and not self._failed
                and self._thread is not None and self._thread.is_alive())

    def open(self, boot_timeout: float = 5.0) -> bool:
        self.close()
        try:
            self._ser = serial.Serial(self._port, self._baud, timeout=0.1)
        except (serial.SerialException, OSError) as exc:
            self._warn(f'cannot open {self._port}: {exc}')
            self._ser = None
            return False

        self._stop.clear()
        self._failed = False
        self.ready.clear()
        self.flush_rx()
        self._thread = threading.Thread(target=self._reader, daemon=True)
        self._thread.start()

        # Opening the port normally resets the Mega, so wait for its banner.
        if not self.ready.wait(boot_timeout):
            self._warn('no READY banner from the Arduino (continuing anyway)')
        self.flush_rx()
        return True

    def close(self):
        self._stop.set()
        if self._thread is not None and self._thread.is_alive():
            self._thread.join(timeout=1.0)
        if self._ser is not None:
            try:
                self._ser.close()
            except (serial.SerialException, OSError):
                pass
        self._ser = None
        self._thread = None
        self._failed = False

    # ---------------------------------------------------------------- I/O
    def _reader(self):
        buf = bytearray()
        while not self._stop.is_set():
            try:
                chunk = self._ser.read(64)
            except (serial.SerialException, OSError, TypeError, AttributeError):
                self._failed = True
                return
            if not chunk:
                continue
            buf.extend(chunk)
            while b'\n' in buf:
                raw, _, rest = bytes(buf).partition(b'\n')
                buf = bytearray(rest)
                line = raw.decode('ascii', errors='replace').strip()
                if not line:
                    continue
                self._debug(f'rx: {line}')
                if line.startswith('READY'):
                    self.ready.set()
                self._rx.put(line)

    def send(self, text: str) -> bool:
        with self._write_lock:
            if not self.is_open:
                return False
            try:
                self._debug(f'tx: {text}')
                self._ser.write((text + '\n').encode('ascii'))
                self._ser.flush()
                return True
            except (serial.SerialException, OSError):
                self._failed = True
                return False

    def flush_rx(self):
        while True:
            try:
                self._rx.get_nowait()
            except queue.Empty:
                return

    def wait_for(self, match: Callable[[str], bool], timeout: float) -> Optional[str]:
        """Return the first received line for which match(line) is true."""
        deadline = time.monotonic() + timeout
        while True:
            remaining = deadline - time.monotonic()
            if remaining <= 0:
                return None
            try:
                line = self._rx.get(timeout=remaining)
            except queue.Empty:
                return None
            if match(line):
                return line
            self._debug(f'ignoring: {line}')