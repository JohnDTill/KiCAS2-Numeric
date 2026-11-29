# Static Canonicalisation

The benefits to having some nodes available at compile-time are:
* Direct use in math functions, e.g. `sin(π) ⇒ -1`
* Faster memoisation from simple lookup instead of full dictionary lookup
* Use 1 space of program memory instead of n spaces of instance memory

For instance, integers within a certain range are statically memoised. Memoising an integer value within that range is as simple as getting the statically memoised node at the value offset from statically memoised 0. The benchmarks show this is effective. Furthermore, we expect these to be the most commonly used integers. The range has to be traded off with memory use, e.g. statically memoising integers with magnitude less than 2⁸ has negligible memory requirements, 2¹⁶ is substantial but feasible, and 2³² would result in an unacceptable program size on current hardware. The fact that integers outside this range are more expensive to memoise is okay; there is already an inherent cost from the transition to big nums.

The story with rational numbers is the same, except with a numerator and denominator, the relationship between the max statically memoised fraction term magnitude N and the program memory size is O(N²). This means while we could represent term magnitudes up to 2⁸ within the memory budget, the transition to dynamic memoisation will occur fairly quickly.

The case is straightforward for integer and rational nodes, but it gets more complicated for other values. What values could we want?

| From        | To          |
| ----------- | ----------- |
| cos(π/6)    | √(3)/2      |
| cos(π/4)    | 1/√2        |
| cos(π/3)    | 1/2         |

This does leads to some decisions about how to implement something like this:
1. Nodes could be dynamically memoised
2. Nodes could be included in the dynamic memoisation map
3. There could be a scheme for simple mapping as for integers and rationals

The downside of option 1 is that we dynamically pay to memoise a statically known result, but perhaps that is okay since this operation is not common.

The downside of options 2 is the dynamic memoisation map needs some initialisation for each instance. With the right map data structure, this could perform the hashing statically and be a pure copy.

The downside of option 3 is that it would introduce a check on every relatated memoisation to know if it qualifies for the simple map. This could be negligible.

It is a difficult tradeoff to navigate. Option 3 sounds like the best, if the benchmarks support it.
