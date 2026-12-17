"""Thread-safe in-process event publishing for NEXORA.

Callbacks execute synchronously on the thread that calls publish(). No
background threads are created by this module.
"""
from __future__ import annotations

from dataclasses import dataclass
from threading import RLock
from typing import Any, Callable, TypeVar

EventT = TypeVar("EventT")
EventHandler = Callable[[Any], None]


@dataclass(frozen=True, slots=True)
class Subscription:
    """Stable token used to remove one event handler."""

    identifier: int
    event_type: type


class EventBus:
    """Type-based event bus with snapshot dispatch semantics.

    Subscribers added or removed during a publish affect the next publish,
    not the callback snapshot already being dispatched. Handler exceptions
    propagate to the publisher and stop the current dispatch.
    """

    def __init__(self) -> None:
        self._lock = RLock()
        self._next_id = 1
        self._handlers: dict[type, dict[int, EventHandler]] = {}

    def subscribe(
        self,
        event_type: type[EventT],
        handler: Callable[[EventT], None],
    ) -> Subscription:
        if not isinstance(event_type, type):
            raise TypeError("event_type must be a type")
        if not callable(handler):
            raise TypeError("event handler must be callable")
        with self._lock:
            if self._next_id > (1 << 64) - 1:
                raise OverflowError("NEXORA event subscription identifiers exhausted")
            identifier = self._next_id
            self._next_id += 1
            self._handlers.setdefault(event_type, {})[identifier] = handler
            return Subscription(identifier, event_type)

    def unsubscribe(self, subscription: Subscription) -> bool:
        if not isinstance(subscription, Subscription):
            raise TypeError("unsubscribe() expects a Subscription token")
        with self._lock:
            handlers = self._handlers.get(subscription.event_type)
            if handlers is None or subscription.identifier not in handlers:
                return False
            del handlers[subscription.identifier]
            if not handlers:
                del self._handlers[subscription.event_type]
            return True

    def publish(self, event: EventT) -> int:
        with self._lock:
            callbacks = tuple(self._handlers.get(type(event), {}).values())
        for callback in callbacks:
            callback(event)
        return len(callbacks)

    def subscriber_count(self, event_type: type | None = None) -> int:
        with self._lock:
            if event_type is None:
                return sum(len(items) for items in self._handlers.values())
            return len(self._handlers.get(event_type, {}))

    def clear(self) -> None:
        with self._lock:
            self._handlers.clear()

    def close(self) -> None:
        """Alias for clear(); repeated calls are harmless."""
        self.clear()

    def __len__(self) -> int:
        return self.subscriber_count()


__all__ = ["EventBus", "EventHandler", "Subscription"]
