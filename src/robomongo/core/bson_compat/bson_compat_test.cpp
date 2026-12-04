// Unit tests for the BSON compat shim's field access semantics.
//
// Legacy contract (original mongo::BSONObj::getField): a MISSING field returns
// an end-of-object BSONElement — it must NEVER throw. The modernization shim
// violated this by calling bsoncxx element::get_value() inside the BSONElement
// constructor for unset elements, surfacing "view is invalid: unset
// document::element" crashes instead of graceful defaults (defect D-16).

#include "robomongo/core/bson_compat/bson_compat.h"

#include <bsoncxx/json.hpp>

#include <gtest/gtest.h>

namespace
{
    mongo::BSONObj makeReply(const std::string &json)
    {
        // bsoncxx from_json builds the reply exactly as the wire path does.
        return mongo::BSONObj(bsoncxx::from_json(json).view());
    }
}

TEST(BsonCompat, GetFieldOnMissingFieldReturnsEooElement)
{
    auto reply = makeReply(R"({"ok" : 1, "version" : "7.0.0"})");

    mongo::BSONElement missing = reply.getField("doesNotExist");
    EXPECT_TRUE(missing.eoo());
    EXPECT_FALSE(missing.ok());
}

TEST(BsonCompat, GetFieldOnMissingFieldDoesNotThrow)
{
    auto reply = makeReply(R"({"ok" : 1})");
    EXPECT_NO_THROW(reply.getField("version"));
    EXPECT_NO_THROW(reply.getField("users"));
    EXPECT_NO_THROW(reply.getField("storageEngine"));
}

TEST(BsonCompat, GetFieldOnPresentFieldReturnsElement)
{
    auto reply = makeReply(R"({"ok" : 1, "version" : "7.0.0"})");
    mongo::BSONElement version = reply.getField("version");
    EXPECT_FALSE(version.eoo());
    EXPECT_EQ("7.0.0", version.getValue<std::string>().value_or(""));
}

// NOTE: BsonUtils::getField<mongo::String> on missing fields degrades through
// BsonUtils::detail::bsonelement_cast (returns the default value when the
// element is eoo) — covered by the shim contract above; BsonUtils.cpp itself
// is not linked into the unit-test target.

