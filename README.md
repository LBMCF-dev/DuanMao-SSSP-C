# A Fast Single-Source Shortest Paths (SSSP)

[![License](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

This is a translation in pure C language of the repository https://github.com/alphastrata/DunMaoSSSP. It is intended to serve as a base to avaluat the algorithm and posssibly implement a library in the future using the algorithm in other languages like Fortran, C/C++ and Python.
Build in Windows but easily portable to Unix-like systems.

PLEASE CHECK THE ORIGINAL REPOSITORY: 
https://github.com/alphastrata/DunMaoSSSP


The original implementation has the following initial comments:

---
A Rust implementation of the breakthrough deterministic algorithm for Single-Source Shortest Paths (SSSP) that breaks the O(m + n log n) sorting barrier on directed graphs. This is based on the paper ["Breaking the Sorting Barrier for Directed Single-Source Shortest Paths"](https://arxiv.org/abs/2504.17033) by Duan, Mao, Mao, Shu, and Yin (2025).

It achieves **O(m log^(2/3) n)** time complexity for SSSP on directed graphs with real non-negative edge weights in the comparison-addition model.

**NOTE:** This is more of a POC than a functional library. The data structures you'd likely want in a Graph's `Node` type etc are not set up here. I implemented this because implementing papers is fun and what I do on my weekends.

---

## When to Use This Algorithm (If you really must.. but you probably shouldn't)

### Use When:
- **Large sparse directed graphs**: n > 10⁵, m ≈ n to n log n
- **Repeated computations**: You solve SSSP frequently on similar graphs  
- **Graph density ratio m/n is low**: Algorithm shines when m ≈ n

### Avoid When:
- **Small graphs**: n < 10³ (Dijkstra ~will likely~ be faster)
- **Dense graphs**: m ≈ n² (benefit diminishes significantly)
- **One-off computations** on moderately sized graphs
- **Implementation time is limited**: Dijkstra is much simpler
- **Need shortest path tree structure**: This algorithm focuses on distances only

### Suggested Decision Framework

```
1. Is n < 1,000?
   → Use Dijkstra's (simpler, likely faster in practice), there's many many many SSSP algos do the reading they all have tradeoffs!

2. Is m > n^1.5?
   → Consider whether theoretical benefit justifies complexity

3. Is this a one-off computation?
   → Stick with Dijkstra's unless n > 10^6, even then you can run a big-ass graph in the time it takes to implement and test something is giving you valid output!

4. Do you solve many similar SSSP problems?
   → Implementation cost amortizes; consider for n > 10^4

5. Research/experimental context?
   → Go work out more of these!
```

**Practical threshold**: Most beneficial when n > 10⁴ and graph is relatively sparse (m ≤ n log n).

## Requirements

Your graph must be:
- **Directed** (required)
- **Non-negative real edge weights** (required)
- **Single-source** (not all-pairs)
---
---


## Usage in C language (This repo):


### Tests
```
\tests\integration_test.exe
\tests\sanity_test.exe
```

### Get benchmark data:
```
# Manually get other datasets:
# LiveJournal (best for seeing improvements)
wget https://snap.stanford.edu/data/soc-LiveJournal1.txt.gz

# Pokec (backup)  
wget https://snap.stanford.edu/data/soc-Pokec-relationships.txt.gz

# YouTube (smaller test)
wget https://snap.stanford.edu/data/com-youtube.ungraph.txt.gz
```

Place datasets in `.\benches\data` directory.

### Run benchmarks (in Powershell):
```
cd benches
./run_benches.ps1
```

## License

MIT

## References

- **Primary Paper**: ["Breaking the Sorting Barrier for Directed Single-Source Shortest Paths"](https://arxiv.org/abs/2504.17033) by Ran Duan, Jiayi Mao, Xiao Mao, Xinkai Shu, Longhui Yin (2025)

