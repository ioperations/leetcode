#[allow(unused)]
fn fibonacci(n: u32) -> u32 {
    if n <= 1 {
        1
    } else {
        let mut i = 0;
        let mut sum: i32 = 0;
        let mut last: i32 = 0;
        let mut curr: i32 = 1;
        while i < n - 1 {
            sum = last.checked_add(curr).unwrap_or(last);
            last = curr;
            curr = sum;
            i += 1;
        }
        sum as u32
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use futures::future::join_all;
    extern crate test;

    const BENCH_SIZE: u32 = 1000;

    fn checked_sum(acc: u32, e: u32) -> u32 {
        acc.checked_add(e).unwrap_or(acc)
    }

    fn sum_fibonacci() -> u32 {
        (0..BENCH_SIZE).map(fibonacci).reduce(checked_sum).unwrap()
    }

    #[bench]
    fn bench_sync(b: &mut test::Bencher) {
        let value = sum_fibonacci();
        println!("value is  {value}");

        b.iter(|| {
            let res = sum_fibonacci();
            assert_eq!(res, value);
        });
    }

    use rayon::prelude::*;

    #[bench]
    fn bench_simd_sync(b: &mut test::Bencher) {
        let value: u32 = (0..BENCH_SIZE)
            .into_par_iter()
            .map(fibonacci)
            .reduce(|| 0_u32, checked_sum);
        println!("value is  {value}");

        b.iter(|| {
            let res = (0..BENCH_SIZE)
                .into_par_iter()
                .map(fibonacci)
                .reduce(|| 0_u32, checked_sum);
            assert_eq!(res, value);
        });
    }

    #[bench]
    fn bench_actor(b: &mut test::Bencher) {
        #[allow(unused)]
        use actix::prelude::*;

        struct Fibonacci(pub u32);

        impl Message for Fibonacci {
            type Result = Result<u32, ()>;
        }

        struct SyncActor;

        impl Actor for SyncActor {
            type Context = SyncContext<Self>;
        }

        impl Handler<Fibonacci> for SyncActor {
            type Result = Result<u32, ()>;

            fn handle(
                &mut self,
                msg: Fibonacci,
                _: &mut Self::Context,
            ) -> Self::Result {
                Ok(fibonacci(msg.0))
            }
        }

        {
            let value = sum_fibonacci();

            println!("value is  {value}");
            let system = System::new();
            b.iter(|| {
                system.block_on(async {
                    let addr = SyncArbiter::start(4, || SyncActor);
                    let res = join_all(
                        (0..BENCH_SIZE).map(|i| addr.send(Fibonacci(i))),
                    )
                    .await
                    .into_iter()
                    .map(|v| v.unwrap().unwrap())
                    .reduce(checked_sum)
                    .unwrap();
                    assert_eq!(res, value);
                });
            });
        }
    }
}
