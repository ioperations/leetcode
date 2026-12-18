#[cfg(test)]
mod tests {
    use std::sync::{Arc, Condvar, Mutex};
    use std::thread;
    use std::time::Duration;

    #[test]
    fn condvar_test() {
        let pair = Arc::new((Mutex::new(false), Condvar::new()));
        let pair2 = Arc::clone(&pair);

        // Inside of our lock, spawn a new thread, and then wait for it to
        // start.
        thread::spawn(move || {
            let (lock, cvar) = &*pair2;
            let mut started = lock.lock().unwrap();
            *started = true;
            // We notify the condvar that the value has changed.
            cvar.notify_one();
        });

        // Wait for the thread to start up.
        let (lock, cvar) = &*pair;
        let mut started = lock.lock().unwrap();
        while !*started {
            started = cvar.wait(started).unwrap();
        }
        println!("condition varialbe ok");
    }

    #[test]
    fn condition_variable_test() {
        let pair = Arc::new((Mutex::new(false), Condvar::new()));

        let pair2 = Arc::clone(&pair);
        println!("here ");
        let job_consumer = thread::spawn(move || {
            let (started, cond) = &*pair2;

            let mut lock = started.lock().unwrap();
            while !*lock {
                lock = cond.wait(lock).unwrap();
            }
            println!("get condition true");
        });

        let job_producer = thread::spawn(move || {
            let (started, cond) = &*pair;
            println!("before sleep ...");
            thread::sleep(Duration::from_millis(1));
            println!("after sleep ...");

            let mut started = started.lock().unwrap();
            *started = true;
            cond.notify_one();
        });

        job_consumer.join().unwrap();
        println!("consumer exit");
        job_producer.join().unwrap();
    }

    #[derive(Debug, PartialEq)]
    #[allow(unused)]
    struct Protocol {
        ok: bool,
        id: i32,
        type_str: &'static str,
        message: String,
    }

    impl Protocol {
        #[allow(unused)]
        fn new() -> Self {
            Self {
                ok: false,
                id: 0,
                type_str: "",
                message: String::new(),
            }
        }
    }

    #[test]
    fn communication_through_condition_variable() {
        let pair = Arc::new((Mutex::new(Protocol::new()), Condvar::new()));

        let pair2 = Arc::clone(&pair);
        let job_consumer = thread::spawn(move || {
            let (started, cond) = &*pair2;
            let mut lock = started.lock().unwrap();
            while !lock.ok {
                lock = cond.wait(lock).unwrap();
            }
            let mut obj = Protocol::new();
            obj.ok = true;
            obj.id = 1;
            obj.type_str = "hello";
            obj.message = String::from("world");
            assert_eq!(*lock, obj);
            println!("Protocol is {:?}", *lock);
            println!("get condition true");
        });
        let job_producer = thread::spawn(move || {
            let (started, cond) = &*pair;
            println!("before sleep");
            thread::sleep(Duration::from_millis(1));
            println!("after sleep");
            let mut started = started.lock().unwrap();
            started.ok = true;
            started.id = 1;
            started.type_str = "hello";
            started.message = String::from("world");
            cond.notify_one();
        });
        job_consumer.join().unwrap();
        println!("consumer exit ok");
        job_producer.join().unwrap();
    }

    #[test]
    fn new_test() {
        let pair = Arc::new((Mutex::new(false), Condvar::new()));
        let pair2 = Arc::clone(&pair);
        let job_cosumer = thread::spawn(move || {
            let (started, cond) = &*pair2;
            let mut lock = started.lock().unwrap();

            while !*lock {
                lock = cond.wait(lock).unwrap();
            }
            println!("get condition true");
        });
        let job_producer = thread::spawn(move || {
            let (started, cond) = &*pair;
            println!(" before sleep ...");
            thread::sleep(Duration::from_millis(1));
            println!("after sleep ...");
            let mut started = started.lock().unwrap();
            *started = true;
            cond.notify_one();
        });
        job_cosumer.join().unwrap();
        println!("consumer exit");
        job_producer.join().unwrap();
    }
}
