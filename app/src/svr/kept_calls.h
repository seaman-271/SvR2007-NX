// Included nowhere. tools/direct_calls.py and tools/localize_native.py read the addresses in the sources: a function named here
// stays a real call and is not copied into its callers. The speed profile (pgo-inplace/) was recorded with these two that way.
constexpr unsigned kKeptCalls[] = {0x82414380u, 0x82414BB0u};  // sub_82414380, sub_82414BB0
