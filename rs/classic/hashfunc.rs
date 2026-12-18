#[cfg(test)]
mod tests {
    use hashbrown::HashMap as BrownHash;
    use std::collections::HashMap as StdHash;
    extern crate test;
    const BENCH_SIZE: i32 = 10_000;

    #[bench]
    fn bench_std_hash(b: &mut test::Bencher) {
        b.iter(|| {
            let mut hash_map: StdHash<i32, i32> = StdHash::new();
            for i in 0..BENCH_SIZE {
                *hash_map.entry(i).or_default() += 1;
            }
        });
    }

    #[bench]
    fn bench_brown_hash(b: &mut test::Bencher) {
        b.iter(|| {
            let mut hash_map: BrownHash<i32, i32> = BrownHash::new();
            for i in 0..BENCH_SIZE {
                *hash_map.entry(i).or_default() += 1;
            }
        });
    }
}
