import threading
import unittest

from nexora.events import EventBus, Subscription


class Started:
    def __init__(self, name):
        self.name = name


class Stopped:
    pass


class EventBusTests(unittest.TestCase):
    def test_subscribe_publish_and_unsubscribe(self):
        bus = EventBus()
        received = []
        token = bus.subscribe(Started, lambda event: received.append(event.name))
        self.assertIsInstance(token, Subscription)
        self.assertEqual(bus.publish(Started("runtime")), 1)
        self.assertEqual(received, ["runtime"])
        self.assertTrue(bus.unsubscribe(token))
        self.assertFalse(bus.unsubscribe(token))
        self.assertEqual(bus.publish(Started("again")), 0)

    def test_event_types_are_isolated(self):
        bus = EventBus()
        received = []
        bus.subscribe(Started, lambda event: received.append("started"))
        bus.subscribe(Stopped, lambda event: received.append("stopped"))
        self.assertEqual(bus.publish(Started("x")), 1)
        self.assertEqual(received, ["started"])

    def test_dispatch_uses_callback_snapshot(self):
        bus = EventBus()
        received = []
        second = None

        def first(event):
            received.append("first")
            bus.unsubscribe(second)

        bus.subscribe(Started, first)
        second = bus.subscribe(Started, lambda event: received.append("second"))
        bus.publish(Started("snapshot"))
        self.assertEqual(received, ["first", "second"])
        received.clear()
        bus.publish(Started("next"))
        self.assertEqual(received, ["first"])

    def test_callback_exception_propagates(self):
        bus = EventBus()
        bus.subscribe(Started, lambda event: (_ for _ in ()).throw(ValueError("bad")))
        with self.assertRaisesRegex(ValueError, "bad"):
            bus.publish(Started("x"))

    def test_concurrent_publish_and_subscription(self):
        bus = EventBus()
        count = 0
        count_lock = threading.Lock()

        def handler(event):
            nonlocal count
            with count_lock:
                count += 1

        token = bus.subscribe(Started, handler)
        threads = [
            threading.Thread(target=lambda: [bus.publish(Started("x")) for _ in range(100)])
            for _ in range(4)
        ]
        for thread in threads:
            thread.start()
        for thread in threads:
            thread.join()
        self.assertEqual(count, 400)
        self.assertTrue(bus.unsubscribe(token))
        self.assertEqual(len(bus), 0)

    def test_invalid_inputs(self):
        bus = EventBus()
        with self.assertRaises(TypeError):
            bus.subscribe("Started", lambda event: None)
        with self.assertRaises(TypeError):
            bus.subscribe(Started, None)
        with self.assertRaises(TypeError):
            bus.unsubscribe(1)


if __name__ == "__main__":
    unittest.main()
