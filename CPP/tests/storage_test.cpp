#include <gtest/gtest.h>
#include "structures/slist.h"

#include <sstream>
#include <stdexcept>
#include <string>

#include "binary_serialization.h"
#include "storage/hash_table.h"
#include "structures/array.h"
#include "structures/z6_v2_vv1_doublehash.h"

TEST(Storage, TruncatedBinaryHeaderAndPayload) {
    Array target;
    target.insertEnd("keep");
    std::istringstream truncatedSize("LR3B");
    EXPECT_THROW(loadBinary(target, truncatedSize), std::runtime_error);

    std::string record("LR3B");
    record.append({char(2), 0, 0, 0, 0, 0, 0, 0});
    record += "x";
    std::istringstream truncatedPayload(record);
    EXPECT_THROW(loadBinary(target, truncatedPayload), std::runtime_error);
    EXPECT_EQ(target.get(0), "keep");
}

TEST(Storage, HashTableSnapshotValidation) {
    EXPECT_THROW(PersistentHashTable(0), std::invalid_argument);
    PersistentHashTable table;
    table.chainPut("saved", "yes");
    std::istringstream invalidHeader("HTJ1 0");
    EXPECT_THROW(table.load(invalidHeader), std::runtime_error);

    std::istringstream invalidOperation("HTJ1 16\nX \"x\" \"y\"");
    EXPECT_THROW(table.load(invalidOperation), std::runtime_error);

    std::istringstream truncatedOperation("HTJ1 16\nP \"saved\"");
    EXPECT_THROW(table.load(truncatedOperation), std::runtime_error);
    EXPECT_EQ(table.chainGet("saved"), "yes");
}

TEST(Storage, SinglyLinkedListRoundTrip) {
    SList source;
    source.insertTail("first");
    source.insertTail("second");
    SList restored;
    restored.insertHead("old");

    std::stringstream binary;
    saveBinary(source, binary);
    ASSERT_TRUE(binary.str().substr(0, 4) == "LR3B");
    loadBinary(restored, binary);

    std::ostringstream actual;
    std::ostringstream expected;
    restored.save(actual);
    source.save(expected);
    EXPECT_TRUE(actual.str() == expected.str());
}

TEST(Storage, HashTableRoundTrip) {
    PersistentHashTable source(4);
    source.chainPut("key", "first");
    source.chainPut("key", "latest");
    source.chainPut("removed", "no");
    source.chainDel("removed");
    ASSERT_TRUE(source.cuckooPut("key", "quoted \"value\"\nnext line"));
    ASSERT_TRUE(source.cuckooPut("second", "other"));

    std::stringstream binary;
    saveBinary(source, binary);
    PersistentHashTable restored;
    restored.chainPut("old", "previous data");
    loadBinary(restored, binary);

    EXPECT_TRUE(restored.chainGet("key") == "latest");
    EXPECT_TRUE(restored.chainGet("removed") == "EMPTY");
    EXPECT_TRUE(restored.chainGet("old") == "EMPTY");
    EXPECT_TRUE(restored.cuckooGet("key") == "quoted \"value\"\nnext line");
    EXPECT_TRUE(restored.cuckooGet("second") == "other");

    restored.chainPut("new", "after load");
    std::stringstream updated;
    saveBinary(restored, updated);
    PersistentHashTable copy;
    loadBinary(copy, updated);
    EXPECT_TRUE(copy.chainGet("new") == "after load");
    EXPECT_TRUE(copy.cuckooGet("second") == "other");
}

TEST(Storage, StringsRoundTripWithWhitespaceQuotesAndEmptyValues) {
    const std::string complex = "строка \"в кавычках\"\tдальше\n\\";
    Array source;
    source.insertEnd("");
    source.insertEnd(complex);
    source.insertEnd(std::string("a\0b", 3));

    std::stringstream binary;
    saveBinary(source, binary);
    Array restored;
    restored.insertEnd("old");
    loadBinary(restored, binary);

    ASSERT_EQ(3, restored.length());
    EXPECT_EQ("", restored.get(0));
    EXPECT_EQ(complex, restored.get(1));
    EXPECT_EQ(std::string("a\0b", 3), restored.get(2));

    std::istringstream legacy("2 first second");
    restored.load(legacy);
    ASSERT_EQ(2, restored.length());
    EXPECT_EQ("second", restored.get(1));

    std::istringstream incomplete("Q1 2 \"one\"");
    EXPECT_THROW(restored.load(incomplete), std::runtime_error);
    EXPECT_EQ("first", restored.get(0));
    std::istringstream extra("1 one two");
    EXPECT_THROW(restored.load(extra), std::runtime_error);
    std::istringstream negative("-1");
    EXPECT_THROW(restored.load(negative), std::runtime_error);
}

TEST(Storage, NativeHashTablePersistsBothStrategiesAndOverflow) {
    HashTable source(8);
    for (const auto* key : {"a", "A", "!", ":", "%3A"}) {
        source.chainPut(key, key);
        ASSERT_TRUE(source.cuckooPut(key, key));
    }
    source.chainDel("A");
    ASSERT_TRUE(source.cuckooPut("!", "updated"));
    std::stringstream binary;
    saveBinary(source, binary);

    HashTable out;
    out.chainPut("old", "old");
    loadBinary(out, binary);
    EXPECT_EQ("EMPTY", out.chainGet("old"));
    EXPECT_EQ("EMPTY", out.chainGet("A"));
    EXPECT_EQ("A", out.cuckooGet("A"));
    EXPECT_EQ("a", out.cuckooGet("a"));
    EXPECT_EQ("updated", out.cuckooGet("!"));
    EXPECT_EQ(":", out.cuckooGet(":"));
    EXPECT_EQ("%3A", out.cuckooGet("%3A"));
    EXPECT_EQ(":", out.chainGet(":"));
    EXPECT_EQ("%3A", out.chainGet("%3A"));

    for (const auto* invalid : {
        "HT2 8 0 0 0",
        "HT2 8 32 0 0 K",
        "HT2 8 32 0 0 C no_separator",
        "HT2 8 32 0 0 C a:x C a:y",
        "HT2 8 32 0 0 K -1 a:x",
        "HT2 8 32 0 0 O a:x O a:y",
    }) {
        std::istringstream data(invalid);
        EXPECT_THROW(out.load(data), std::runtime_error) << invalid;
        EXPECT_EQ("a", out.chainGet("a"));
    }
}

TEST(Storage, RejectsOversizedLengthAndFailedWrite) {
    Array array;
    std::string oversized = "LR3B";
    oversized.append({0, 0, 0, 8, 0, 0, 0, 0});
    std::istringstream data(oversized);
    EXPECT_THROW(loadBinary(array, data), std::runtime_error);
    std::ostringstream broken;
    broken.setstate(std::ios::badbit);
    EXPECT_THROW(saveBinary(array, broken), std::runtime_error);
}
