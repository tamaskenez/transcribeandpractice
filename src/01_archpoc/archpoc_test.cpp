#include <gtest/gtest.h>

#include "App.h"
#include "app_global.h"

TEST(ArchPoc, AlwaysPasses)
{
    EXPECT_TRUE(true);
}

TEST(ArchPoc, create_and_destroy_app)
{
    auto a = make_app_for_cpp(true);
    EXPECT_TRUE(a);
    EXPECT_EQ(&a->app_state(), &get_app_state());
    forget_global_app();
    a.reset();
}
