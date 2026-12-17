"""Python thread, task, and synchronization primitives for NEXORA.

This module uses Python's standard library and introduces no external runtime
or cloud dependency. Cancellation is cooperative; Python threads are never
forcibly terminated.
"""
from __future__ import annotations

from concurrent.futures import Future, ThreadPoolExecutor
from enum import Enum
from threading import (
    Condition,
    Event,
    Lock,
    RLock,
    Semaphore,
    Thread as _Thread,
    current_thread,
)
from typing import Any, Callable, TypeVar

T = TypeVar("T")


class ThreadState(str, Enum):
    NEW = "new"
    RUNNING = "running"
    FINISHED = "finished"


class Thread:
    """Single-use worker thread with cooperative stop and exception capture.

    When pass_stop_event is true, the worker receives its cancellation Event
    as the first positional argument. Otherwise the target is called with
    exactly the supplied args and kwargs.
    """

    def __init__(
        self,
        target: Callable[..., Any],
        *,
        args: tuple[Any, ...] = (),
        kwargs: dict[str, Any] | None = None,
        name: str | None = None,
        daemon: bool | None = None,
        pass_stop_event: bool = False,
    ) -> None:
        if not callable(target):
            raise TypeError("target must be callable")
        if not isinstance(args, tuple):
            raise TypeError("args must be a tuple")
        if kwargs is not None and not isinstance(kwargs, dict):
            raise TypeError("kwargs must be a dictionary")
        self._target = target
        self._args = args
        self._kwargs = dict(kwargs or {})
        self._name = name
        self._daemon = daemon
        self._pass_stop_event = bool(pass_stop_event)
        self._stop_event = Event()
        self._lock = RLock()
        self._thread: _Thread | None = None
        self._exception: BaseException | None = None
        self._result: Any = None
        self._state = ThreadState.NEW

    @property
    def state(self) -> ThreadState:
        with self._lock:
            if self._thread is not None and self._thread.is_alive():
                return ThreadState.RUNNING
            return self._state

    @property
    def name(self) -> str | None:
        return self._name

    @property
    def ident(self) -> int | None:
        with self._lock:
            return None if self._thread is None else self._thread.ident

    def start(self) -> "Thread":
        with self._lock:
            if self._state is not ThreadState.NEW:
                raise RuntimeError("NEXORA Thread instances can only be started once")
            self._state = ThreadState.RUNNING
            self._thread = _Thread(
                target=self._run,
                name=self._name,
                daemon=self._daemon,
            )
            try:
                self._thread.start()
            except BaseException:
                self._state = ThreadState.NEW
                self._thread = None
                raise
        return self

    def _run(self) -> None:
        try:
            if self._pass_stop_event:
                self._result = self._target(
                    self._stop_event, *self._args, **self._kwargs
                )
            else:
                self._result = self._target(*self._args, **self._kwargs)
        except BaseException as exc:
            self._exception = exc
        finally:
            with self._lock:
                self._state = ThreadState.FINISHED

    def request_stop(self) -> bool:
        was_set = self._stop_event.is_set()
        self._stop_event.set()
        return not was_set

    def stop_requested(self) -> bool:
        return self._stop_event.is_set()

    def join(self, timeout: float | None = None) -> bool:
        if timeout is not None and timeout < 0:
            raise ValueError("timeout must be non-negative or None")
        with self._lock:
            thread = self._thread
        if thread is None:
            raise RuntimeError("cannot join a thread before it is started")
        if thread is current_thread():
            raise RuntimeError("a thread cannot join itself")
        thread.join(timeout)
        return not thread.is_alive()

    def is_alive(self) -> bool:
        with self._lock:
            return self._thread is not None and self._thread.is_alive()

    def result(self) -> Any:
        if self.is_alive():
            raise RuntimeError("thread has not finished")
        with self._lock:
            if self._state is ThreadState.NEW:
                raise RuntimeError("thread has not been started")
            failure = self._exception
            result = self._result
        if failure is not None:
            raise failure
        return result


class TaskScheduler:
    """Fixed-size executor returning standard concurrent.futures.Future objects."""

    def __init__(self, worker_count: int | None = None, *, thread_name_prefix: str = "nexora") -> None:
        if worker_count is not None and (
            not isinstance(worker_count, int)
            or isinstance(worker_count, bool)
            or worker_count <= 0
        ):
            raise ValueError("worker_count must be a positive integer or None")
        self._executor = ThreadPoolExecutor(
            max_workers=worker_count,
            thread_name_prefix=thread_name_prefix,
        )
        self._lock = RLock()
        self._accepting = True
        self._pending: set[Future[Any]] = set()

    def submit(self, function: Callable[..., T], /, *args: Any, **kwargs: Any) -> Future[T]:
        if not callable(function):
            raise TypeError("submitted task must be callable")
        with self._lock:
            if not self._accepting:
                raise RuntimeError("NEXORA TaskScheduler is shut down")
            future = self._executor.submit(function, *args, **kwargs)
            self._pending.add(future)
            future.add_done_callback(self._discard)
            return future

    def _discard(self, future: Future[Any]) -> None:
        with self._lock:
            self._pending.discard(future)

    @property
    def pending_task_count(self) -> int:
        with self._lock:
            return sum(not future.done() for future in self._pending)

    @property
    def is_accepting(self) -> bool:
        with self._lock:
            return self._accepting

    def shutdown(self, *, wait: bool = True, cancel_pending: bool = False) -> None:
        with self._lock:
            if not self._accepting:
                already_shutdown = True
            else:
                self._accepting = False
                already_shutdown = False
        if not already_shutdown:
            self._executor.shutdown(wait=wait, cancel_futures=cancel_pending)
        elif wait:
            self._executor.shutdown(wait=True, cancel_futures=cancel_pending)

    def __enter__(self) -> "TaskScheduler":
        if not self.is_accepting:
            raise RuntimeError("NEXORA TaskScheduler is shut down")
        return self

    def __exit__(self, exc_type: Any, exc: Any, traceback: Any) -> None:
        self.shutdown(wait=True, cancel_pending=False)


__all__ = [
    "Condition",
    "Event",
    "Future",
    "Lock",
    "RLock",
    "Semaphore",
    "TaskScheduler",
    "Thread",
    "ThreadState",
]
