use std::{sync::mpsc, thread, time::Duration};

#[allow(unused)]
pub fn panic_after<T, F>(d: Duration, f: F) -> T
where
    T: Send + 'static,
    F: FnOnce() -> T,
    F: Send + 'static,
{
    let (done_tx, done_rx) = mpsc::channel();
    let handle = thread::spawn(move || {
        let val = f();
        done_tx.send(()).expect("Unable to send completion signal");
        val
    });

    match done_rx.recv_timeout(d) {
        Ok(()) => handle.join().expect("Thread panicked"),
        Err(mpsc::RecvTimeoutError::Timeout) => {
            panic!("Thread took too long")
        }
        Err(mpsc::RecvTimeoutError::Disconnected) => {
            handle.join().expect("Thread panicked")
        }
    }
}

#[cfg(test)]
mod test {
    use super::*;

    #[should_panic(expected = "Thread took too long")]
    #[test]
    fn test_panic() {
        let test = || thread::sleep(Duration::from_secs(10));

        panic_after(Duration::from_secs(2), test);
    }
}
