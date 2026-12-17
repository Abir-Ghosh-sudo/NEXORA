# Python Events API

`nexora.events.EventBus` is a thread-safe, in-process, type-based event bus.
It has no network or cloud dependency.

```python
from dataclasses import dataclass
from nexora.events import EventBus

@dataclass(frozen=True)
class WorkspaceOpened:
    path: str

bus = EventBus()
subscription = bus.subscribe(
    WorkspaceOpened,
    lambda event: print("Opened:", event.path),
)
bus.publish(WorkspaceOpened("/work/project"))
bus.unsubscribe(subscription)
```

## Semantics

- Events are matched by their exact Python type.
- `subscribe(event_type, handler)` returns a stable `Subscription` token.
- `unsubscribe(token)` returns false if the token is no longer active.
- `publish(event)` takes a callback snapshot while holding the lock, then
  invokes callbacks outside the lock on the publishing thread.
- Subscription changes made during dispatch affect the next publish, not the
  dispatch already in progress.
- Callback exceptions propagate to the publisher and stop the current dispatch.
- `clear()` and `close()` remove all handlers; both are safe to call repeatedly.
- No worker thread is created and no asynchronous execution is implied.

Because handlers execute synchronously, long-running callbacks block the
publisher. Use the Task API when asynchronous work is required.
