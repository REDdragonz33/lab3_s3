#define BOOST_TEST_MODULE Lab3BinaryStorage
#define BOOST_TEST_DYN_LINK
#include <boost/test/unit_test.hpp>

#include <sstream>
#include <stdexcept>
#include <string>

#include "binary_serialization.h"
#include "storage/hash_table.h"
#include "structures/array.h"

BOOST_AUTO_TEST_CASE(TruncatedBinaryHeaderAndPayload) {
    Array target;
    target.insertEnd("keep");
    std::istringstream truncatedSize("LR3B");
    BOOST_CHECK_THROW(loadBinary(target, truncatedSize), std::runtime_error);

    std::string record("LR3B");
    record.append({char(2), 0, 0, 0, 0, 0, 0, 0});
    record += "x";
    std::istringstream truncatedPayload(record);
    BOOST_CHECK_THROW(loadBinary(target, truncatedPayload), std::runtime_error);
    BOOST_CHECK_EQUAL(target.get(0), "keep");
}

BOOST_AUTO_TEST_CASE(HashTableSnapshotValidation) {
    BOOST_CHECK_THROW(PersistentHashTable(0), std::invalid_argument);
    PersistentHashTable table;
    table.chainPut("saved", "yes");
    std::istringstream invalidHeader("HTJ1 0");
    BOOST_CHECK_THROW(table.load(invalidHeader), std::runtime_error);

    std::istringstream invalidOperation("HTJ1 16\nX \"x\" \"y\"");
    BOOST_CHECK_THROW(table.load(invalidOperation), std::runtime_error);

    std::istringstream truncatedOperation("HTJ1 16\nP \"saved\"");
    BOOST_CHECK_THROW(table.load(truncatedOperation), std::runtime_error);
    BOOST_CHECK_EQUAL(table.chainGet("saved"), "yes");
}
