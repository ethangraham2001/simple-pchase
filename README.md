# Basic pchase implementation for cache size estimation

The goal of this program is to use the pointer-chasing algorithm (pchase) to
estimate the size of the different levels of a CPUs cache hierarchy.

The idea is to, for some number of cache lines `N`:

- Initialize a shuffed pointer-chain with `N` nodes, where each node is
  cacheline-aligned.
- Repeatedly iterate through these.

As the number of nodes grows, so does the working set. When the working set
exceeds the size of a given cache level, it is expected that the average
latency per chase (reported in nanoseconds per access) grows.

## Sample Output

The sample output was measured with an AMD Ryzen Pro 7840U, with the following
cache sizes:

```
L1d cache:                               256 KiB (8 instances)
L1i cache:                               256 KiB (8 instances)
L2 cache:                                8 MiB (8 instances)
L3 cache:                                16 MiB (1 instance)
```

```
131072         3
262144         2
524288         4   << Working set too large to fit in L1.
1048576        6
2097152        8
4194304        10
8388608        10
16777216       20  << Working set too large to fit in L2.
33554432       114 << Working set too large to fit in L3.
67108864       123
134217728      132
268435456      141
536870912      141
1073741824     138
2147483648     145
```
