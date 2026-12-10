# Results of `hooks_checker`

Machine: laptop with an Intel Core i7-1360P and 32 GB of memory (Section 8(a) of the paper).

System: Windows 11, g++ 14.2 from MSYS2. 

Run time: about 2 hours.

`counterexamples=0` on every line means that the vector (H_2, ..., H_n) distinguishes the
rooted trees of that order, which is Conjecture 6.9 of the paper for order n. The `trees=`
values add up to 8,991,343,381, the number of rooted trees with at most 26 vertices quoted in
Section 6 of the paper.

## Trees of order $\leq$ 26

    ./build/hooks_checker --max-order 26    

```text
max_order=26 min_order=1 scale=26771144400 cache_order=18 threads=16 stream_from=22 prefix=4
n=1 trees=1 candidate_pairs=0 counterexamples=0 seconds=0.0008484
n=2 trees=1 candidate_pairs=0 counterexamples=0 seconds=0.0001461
n=3 trees=2 candidate_pairs=0 counterexamples=0 seconds=0.0001617
n=4 trees=4 candidate_pairs=0 counterexamples=0 seconds=0.0001646
n=5 trees=9 candidate_pairs=0 counterexamples=0 seconds=0.0001549
n=6 trees=20 candidate_pairs=0 counterexamples=0 seconds=0.0001644
n=7 trees=48 candidate_pairs=0 counterexamples=0 seconds=0.0002297
n=8 trees=115 candidate_pairs=0 counterexamples=0 seconds=0.0002932
n=9 trees=286 candidate_pairs=0 counterexamples=0 seconds=0.0007367
n=10 trees=719 candidate_pairs=0 counterexamples=0 seconds=0.0009816
n=11 trees=1842 candidate_pairs=0 counterexamples=0 seconds=0.0018183
n=12 trees=4766 candidate_pairs=0 counterexamples=0 seconds=0.0037202
n=13 trees=12486 candidate_pairs=0 counterexamples=0 seconds=0.007198
n=14 trees=32973 candidate_pairs=0 counterexamples=0 seconds=0.0163189
n=15 trees=87811 candidate_pairs=1 counterexamples=0 seconds=0.0459063
n=16 trees=235381 candidate_pairs=0 counterexamples=0 seconds=0.127625
n=17 trees=634847 candidate_pairs=0 counterexamples=0 seconds=0.370243
n=18 trees=1721159 candidate_pairs=0 counterexamples=0 seconds=1.14136
n=19 trees=4688676 candidate_pairs=0 counterexamples=0 seconds=1.12207
n=20 trees=12826228 candidate_pairs=0 counterexamples=0 seconds=3.94749
n=21 trees=35221832 candidate_pairs=0 counterexamples=0 seconds=13.751
n=22 trees=97055181 candidate_pairs=0 counterexamples=0 seconds=48.6626
n=23 trees=268282855 candidate_pairs=0 counterexamples=0 seconds=151.677
n=24 trees=743724984 candidate_pairs=0 counterexamples=0 seconds=483.364
n=25 trees=2067174645 candidate_pairs=0 counterexamples=0 seconds=1593.11
n=26 trees=5759636510 candidate_pairs=0 counterexamples=0 seconds=4602.35
total_seconds=6899.71
```
