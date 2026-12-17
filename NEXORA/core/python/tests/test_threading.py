import threading
import time
import unittest

from nexora.threading import TaskScheduler, Thread, ThreadState


class ThreadTests(unittest.TestCase):
    def test_thread_returns_result_and_state(self):
        worker = Thread(lambda value: value * 2, args=(21,))
        self.assertEqual(worker.state, ThreadState.NEW)
        worker.start()
        self.assertTrue(worker.join(2))
        self.assertEqual(worker.result(), 42)
        self.assertEqual(worker.state, ThreadState.FINISHED)
        with self.assertRaises(RuntimeError):
            worker.start()

    def test_cooperative_stop_event(self):
        started = threading.Event()

        def work(stop_event):
            started.set()
            stop_event.wait(2)
            return stop_event.is_set()

        worker = Thread(work, pass_stop_event=True).start()
        self.assertTrue(started.wait(1))
        self.assertTrue(worker.request_stop())
        self.assertFalse(worker.request_stop())
        self.assertTrue(worker.join(2))
        self.assertTrue(worker.result())

    def test_worker_exception_is_rethrown_by_result(self):
        def fail():
            raise ValueError("worker failed")

        worker = Thread(fail).start()
        self.assertTrue(worker.join(2))
        with self.assertRaisesRegex(ValueError, "worker failed"):
            worker.result()

    def test_join_before_start_is_rejected(self):
        with self.assertRaises(RuntimeError):
            Thread(lambda: None).join()

    def test_join_timeout_reports_incomplete(self):
        release = threading.Event()
        worker = Thread(lambda: release.wait(2)).start()
        self.assertFalse(worker.join(0.01))
        release.set()
        self.assertTrue(worker.join(2))


class TaskSchedulerTests(unittest.TestCase):
    def test_submit_returns_future_results(self):
        with TaskScheduler(worker_count=2) as scheduler:
            futures = [scheduler.submit(lambda value: value * value, i) for i in range(5)]
            self.assertEqual([future.result(timeout=2) for future in futures],
                             [0, 1, 4, 9, 16])
        self.assertFalse(scheduler.is_accepting)

    def test_task_exception_is_preserved_in_future(self):
        with TaskScheduler(worker_count=1) as scheduler:
            future = scheduler.submit(lambda: 1 / 0)
            with self.assertRaises(ZeroDivisionError):
                future.result(timeout=2)

    def test_submit_after_shutdown_is_rejected(self):
        scheduler = TaskScheduler(worker_count=1)
        scheduler.shutdown()
        with self.assertRaises(RuntimeError):
            scheduler.submit(lambda: None)

    def test_invalid_worker_count_is_rejected(self):
        with self.assertRaises(ValueError):
            TaskScheduler(worker_count=0)


if __name__ == "__main__":
    unittest.main()
