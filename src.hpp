// Buddy Allocator implementation for Problem 089
// Provides the required allocator APIs to be included by the OJ driver.
// No STL containers are used; only static arrays and simple utilities.

#ifndef SRC_HPP_BUDDY_ALLOCATOR
#define SRC_HPP_BUDDY_ALLOCATOR

#include <cstdint>
#include <cstring>

// States for each node in the buddy tree
// FREE: whole block free and not split
// SPLIT: block has been split; children carry states
// FULL: block fully allocated (no free capacity)
static const uint8_t STATE_FREE  = 0;
static const uint8_t STATE_SPLIT = 1;
static const uint8_t STATE_FULL  = 2;

// Upper bound: ram_size <= 3e5, min_block_size in {1,2,4}
// So N = ram_size/min_block_size <= 300000. Since N is power of two, max N = 262144 = 2^18.
// Nodes in a complete tree <= 2^(L+1)-1 where L<=18 => < 2^19.
// We allocate a safe capacity of 1<<20 nodes.
static const int MAX_NODES = 1 << 20; // 1,048,576 nodes

static uint8_t g_state[MAX_NODES];
static int g_min_block = 1;
static int g_ram_size = 0;
static int g_L = 0; // top level index (block size = min_block * 2^L)

// Utility: compute integer log2 for positive power-of-two x
static int ilog2_u32(uint32_t x) {
    int r = 0;
    while (x > 1u) {
        x >>= 1u;
        ++r;
    }
    return r;
}

// Initialize allocator
// ram_size and min_block_size are guaranteed: ram_size = min_block_size * 2^k
inline void init(int ram_size, int min_block_size) {
    if (ram_size <= 0) ram_size = 0;
    if (min_block_size <= 0) min_block_size = 1;
    g_ram_size = ram_size;
    g_min_block = min_block_size;

    // Compute L so that min_block * 2^L == ram_size
    int N = (min_block_size > 0) ? (ram_size / min_block_size) : 0;
    g_L = (N > 0) ? ilog2_u32((uint32_t)N) : 0;

    // Reset states; set root to FREE
    // Note: we only use nodes up to index (1<<(g_L+1))
    std::memset(g_state, 0xFF, sizeof(g_state)); // 0xFF as uninitialized marker (not used)
    g_state[1] = STATE_FREE; // root at index 1
}

// Compute level from size; returns -1 if size invalid
static int level_from_size(int size) {
    if (size <= 0) return -1;
    if (size % g_min_block != 0) return -1;
    int q = size / g_min_block;
    // q must be power of two
    if ((q & (q - 1)) != 0) return -1;
    return ilog2_u32((uint32_t)q);
}

// Helpers to ensure children initialized when splitting a FREE node
static inline void ensure_children_free(int node) {
    int lc = node << 1;
    int rc = lc | 1;
    g_state[lc] = STATE_FREE;
    g_state[rc] = STATE_FREE;
}

static inline void pull_up(int node) {
    if (g_state[node] != STATE_SPLIT) return;
    int lc = node << 1;
    int rc = lc | 1;
    uint8_t ls = g_state[lc];
    uint8_t rs = g_state[rc];
    if (ls == STATE_FREE && rs == STATE_FREE) {
        g_state[node] = STATE_FREE;
    } else if (ls == STATE_FULL && rs == STATE_FULL) {
        g_state[node] = STATE_FULL;
    } else {
        // remains split
    }
}

// Internal recursive allocation: leftmost block at target level
static bool alloc_leftmost_rec(int node, int lvl, int target_lvl, int base_addr, int &out_addr) {
    uint8_t st = g_state[node];
    if (st == STATE_FULL) return false;

    if (lvl == target_lvl) {
        if (st == STATE_FREE) {
            g_state[node] = STATE_FULL;
            out_addr = base_addr;
            return true;
        } else {
            // Cannot allocate here (already split or full); leaf should not be split
            return false;
        }
    }

    // lvl > target_lvl
    if (st == STATE_FREE) {
        // split to go deeper
        g_state[node] = STATE_SPLIT;
        ensure_children_free(node);
        st = STATE_SPLIT;
    }
    if (st == STATE_SPLIT) {
        int half = (g_min_block << (lvl - 1));
        int lc = node << 1;
        int rc = lc | 1;
        // Try left child (smaller address)
        if (alloc_leftmost_rec(lc, lvl - 1, target_lvl, base_addr, out_addr)) {
            pull_up(node);
            return true;
        }
        // Then right child
        if (alloc_leftmost_rec(rc, lvl - 1, target_lvl, base_addr + half, out_addr)) {
            pull_up(node);
            return true;
        }
        // No allocation; possibly coalesce back if both children free
        pull_up(node);
        return false;
    }
    return false;
}

// Internal recursive allocation at specific address
static bool alloc_at_rec(int node, int lvl, int target_lvl, int base_addr, int target_addr) {
    uint8_t st = g_state[node];
    if (st == STATE_FULL) return false;

    if (lvl == target_lvl) {
        if (st == STATE_FREE) {
            g_state[node] = STATE_FULL;
            return true;
        } else {
            return false;
        }
    }
    if (st == STATE_FREE) {
        g_state[node] = STATE_SPLIT;
        ensure_children_free(node);
        st = STATE_SPLIT;
    }
    if (st == STATE_SPLIT) {
        int half = (g_min_block << (lvl - 1));
        int mid = base_addr + half;
        int lc = node << 1;
        int rc = lc | 1;
        bool ok;
        if (target_addr < mid) {
            ok = alloc_at_rec(lc, lvl - 1, target_lvl, base_addr, target_addr);
        } else {
            ok = alloc_at_rec(rc, lvl - 1, target_lvl, mid, target_addr);
        }
        if (ok) pull_up(node);
        else pull_up(node); // attempt coalesce if both free
        return ok;
    }
    return false;
}

// Internal recursive free
static void free_at_rec(int node, int lvl, int target_lvl, int base_addr, int target_addr) {
    if (lvl == target_lvl) {
        // Should be FULL
        g_state[node] = STATE_FREE;
        return;
    }
    // Ensure we can descend: if FREE, split to two FREE children;
    // if FULL, split to two FULL children to preserve occupancy state.
    if (g_state[node] == STATE_FREE) {
        g_state[node] = STATE_SPLIT;
        ensure_children_free(node);
    } else if (g_state[node] == STATE_FULL) {
        g_state[node] = STATE_SPLIT;
        int lc = node << 1;
        int rc = lc | 1;
        g_state[lc] = STATE_FULL;
        g_state[rc] = STATE_FULL;
    }
    int half = (g_min_block << (lvl - 1));
    int mid = base_addr + half;
    int lc = node << 1;
    int rc = lc | 1;
    if (target_addr < mid) {
        free_at_rec(lc, lvl - 1, target_lvl, base_addr, target_addr);
    } else {
        free_at_rec(rc, lvl - 1, target_lvl, mid, target_addr);
    }
    // After freeing, coalesce if possible
    pull_up(node);
}

// API: allocate a block of given size; returns start address or -1
inline int malloc(int size) {
    if (g_ram_size == 0) return -1;
    int lvl = level_from_size(size);
    if (lvl < 0 || lvl > g_L) return -1;
    int addr = -1;
    if (alloc_leftmost_rec(1, g_L, lvl, 0, addr)) return addr;
    return -1;
}

// API: allocate at exact address if available; returns addr or -1
inline int malloc_at(int addr, int size) {
    if (g_ram_size == 0) return -1;
    if (addr < 0 || addr >= g_ram_size) return -1;
    if (addr % size != 0) return -1; // must align to size
    int lvl = level_from_size(size);
    if (lvl < 0 || lvl > g_L) return -1;
    // Quick reject: ensure addr is multiple of min_block * 2^lvl relative to base 0
    int block_size = (g_min_block << lvl);
    if ((addr % block_size) != 0) return -1;
    bool ok = alloc_at_rec(1, g_L, lvl, 0, addr);
    return ok ? addr : -1;
}

// API: free a previously allocated block at addr with given size
inline void free_at(int addr, int size) {
    if (g_ram_size == 0) return;
    if (addr < 0 || addr >= g_ram_size) return;
    int lvl = level_from_size(size);
    if (lvl < 0 || lvl > g_L) return;
    int block_size = (g_min_block << lvl);
    if ((addr % block_size) != 0) return;
    free_at_rec(1, g_L, lvl, 0, addr);
}

#endif // SRC_HPP_BUDDY_ALLOCATOR
