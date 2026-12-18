// Winter is coming! During the contest
// your first job is to design a standard heater with a fixed warm radius to
// warm all the houses.
//
// Every house can be warmed, as long as the house is within the heater's warm
// radius range.
//
// Given the positions of houses and heaters on a horizontal line,
// return the minimum radius standard of heaters so that those heaters could
// cover all houses.
//
// Notice that all the heaters follow your radius standard, and the warm radius
// will the same.

#[allow(unused)]
struct Solution;

impl Solution {
    #[allow(unused)]
    pub fn find_radius(houses: &[i32], heaters: &[i32]) -> i32 {
        houses
            .iter()
            .map(|house| {
                // The closest heater gives the minimum required radius for this
                // house.
                heaters
                    .iter()
                    .map(|heater| (house - heater).abs())
                    .min()
                    .unwrap_or(i32::MIN)
            })
            // To cover all houses the radius must be the largest minimum
            // distance between any house and its closest heater.
            .max()
            .unwrap_or(i32::MAX)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn case1_test() {
        let houses = [1, 2, 3];
        let heaters = [2];
        let ret = Solution::find_radius(&houses, &heaters);
        assert_eq!(ret, 1);
        // The only heater was placed in the position 2, and if we use the
        // radius 1 standard, then all the houses can be warmed.
    }

    #[test]
    fn case2_test() {
        let houses = [1, 2, 3, 4];
        let heaters = [1, 4];
        let ret = Solution::find_radius(&houses, &heaters);
        assert_eq!(ret, 1);
        // The two heater was placed in the position 1 and 4. We need to use
        // radius 1 standard, then all the houses can be warmed.
    }

    #[test]
    fn case3_test() {
        let houses = [1, 5];
        let heaters = [2];
        let ret = Solution::find_radius(&houses, &heaters);
        assert_eq!(ret, 3);
    }
}
