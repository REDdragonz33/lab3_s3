#if __has_include(<catch2/catch_test_macros.hpp>)
#include <catch2/catch_test_macros.hpp>
#else
#define CATCH_CONFIG_MAIN
#define CATCH_CONFIG_NO_POSIX_SIGNALS
#include <catch2/catch.hpp>
#endif

#include <sstream>

#include "binary_serialization.h"
#include "storage/hash_table.h"
#include "structures/slist.h"

TEST_CASE("Singly linked list round-trips through LR3B") {
    SList source;
    source.insertTail("first");
    source.insertTail("second");
    SList restored;
    restored.insertHead("old");

    std::stringstream binary;
    saveBinary(source, binary);
    REQUIRE(binary.str().substr(0, 4) == "LR3B");
    loadBinary(restored, binary);

    std::ostringstream actual;
    std::ostringstream expected;
    restored.save(actual);
    source.save(expected);
    CHECK(actual.str() == expected.str());
}

TEST_CASE("Both hash table strategies persist their state through LR3B") {
    PersistentHashTable source(4);
    source.chainPut("key", "first");
    source.chainPut("key", "latest");
    source.chainPut("removed", "no");
    source.chainDel("removed");
    REQUIRE(source.cuckooPut("key", "quoted \"value\"\nnext line"));
    REQUIRE(source.cuckooPut("second", "other"));

    std::stringstream binary;
    saveBinary(source, binary);
    PersistentHashTable restored;
    restored.chainPut("old", "previous data");
    loadBinary(restored, binary);

    CHECK(restored.chainGet("key") == "latest");
    CHECK(restored.chainGet("removed") == "EMPTY");
    CHECK(restored.chainGet("old") == "EMPTY");
    CHECK(restored.cuckooGet("key") == "quoted \"value\"\nnext line");
    CHECK(restored.cuckooGet("second") == "other");

    restored.chainPut("new", "after load");
    std::stringstream updated;
    saveBinary(restored, updated);
    PersistentHashTable copy;
    loadBinary(copy, updated);
    CHECK(copy.chainGet("new") == "after load");
    CHECK(copy.cuckooGet("second") == "other");
}
