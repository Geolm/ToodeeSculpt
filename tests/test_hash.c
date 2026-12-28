#include "../third_party/greatest.h"
#include <string.h>
#include "../src/system/hash.h"

TEST hash_fnv_1a_known_vectors(void)
{
    ASSERT_EQ_FMT(0x811c9dc5u, hash_fnv_1a("", 0), "%x");
    ASSERT_EQ_FMT(0xe40c292cu, hash_fnv_1a("a", 1), "%x");
    ASSERT_EQ_FMT(0x1a47e90bu, hash_fnv_1a("abc", 3), "%x");
    ASSERT_EQ_FMT(0x4f9f2cabu, hash_fnv_1a("hello", 5), "%x");
    PASS();
}

TEST hash_jenkins_known_vectors(void)
{
    ASSERT_EQ_FMT(0x0u, hash_jenkins("", 0), "%x");
    ASSERT_EQ_FMT(0xca2e9442u, hash_jenkins("a", 1), "%x");
    ASSERT_EQ_FMT(0xc8fd181bu, hash_jenkins("hello", 5), "%x");
    PASS();
}

TEST hash_jenkins_is_length_sensitive(void)
{
    ASSERT(hash_jenkins("hello", 5) != hash_jenkins("hell", 4));
    ASSERT(hash_fnv_1a("hello", 5) != hash_fnv_1a("hell", 4));
    PASS();
}

SUITE(hash_suite)
{
    RUN_TEST(hash_fnv_1a_known_vectors);
    RUN_TEST(hash_jenkins_known_vectors);
    RUN_TEST(hash_jenkins_is_length_sensitive);
}
