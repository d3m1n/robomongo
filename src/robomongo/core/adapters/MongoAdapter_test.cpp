// MongoAdapter instance-lifecycle tests.
//
// mongocxx requires exactly ONE driver instance per process, alive for the
// whole process lifetime. Regression D-17: each MongoAdapter constructed its
// own mongocxx::instance, so the SECOND connection failed with
// "cannot create a mongocxx::instance object if one has already been created"
// and every adapter destruction killed the driver under the others.

#include "robomongo/core/adapters/MongoAdapter.h"

#include <gtest/gtest.h>

TEST(MongoAdapter, MultipleAdaptersDoNotThrowOnConstruction)
{
    EXPECT_NO_THROW({
        robomongo::adapters::MongoAdapter first;
        robomongo::adapters::MongoAdapter second;
        robomongo::adapters::MongoAdapter third;
    });
}

TEST(MongoAdapter, AdapterDestroyedThenNewAdapterConstructed)
{
    // The first adapter's destruction must not take the driver instance down
    // with it: a new adapter constructed afterwards must work.
    EXPECT_NO_THROW({
        {
            robomongo::adapters::MongoAdapter first;
        }
        robomongo::adapters::MongoAdapter second;
    });
}
