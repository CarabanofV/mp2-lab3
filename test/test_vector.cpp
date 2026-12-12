#include "translator.h"
#include <gtest.h>

TEST(Vector, can_create_empty_vector) {
    Vector<int> vec;
    EXPECT_EQ(0, vec.size());
    EXPECT_TRUE(vec.is_empty());
}

TEST(Vector, can_create_vector_with_zero_size) {
    Vector<int> vec(0);
    EXPECT_EQ(0, vec.size());
    EXPECT_TRUE(vec.is_empty());
}

TEST(Vector, can_create_vector_with_positive_size) {
    Vector<int> vec(5);
    EXPECT_EQ(5, vec.size());
    EXPECT_GE(vec.get_capacity(), vec.size());
    EXPECT_FALSE(vec.is_empty());
}

TEST(Vector, initializes_numeric_elements_with_zero) {
    Vector<int> vec(5);
    for (size_t idx = 0; idx < vec.size(); ++idx)
        EXPECT_EQ(0, vec[idx]);
}

TEST(Vector, rejects_too_large_size) {
    EXPECT_THROW(Vector<int> vec(MAX_VECTOR_SIZE + 1), std::out_of_range);
}

TEST(Vector, rejects_negative_size) {
    EXPECT_THROW(Vector<int> vec(static_cast<size_t>(-1)), std::out_of_range);
}

TEST(Vector, can_read_and_change_elements) {
    Vector<int> vec(3);
    vec[0] = 42;
    vec[2] = -7;
    EXPECT_EQ(42, vec[0]);
    EXPECT_EQ(-7, vec[2]);
}

TEST(Vector, checks_indices_including_const_access) {
    Vector<int> vec(3);
    const Vector<int>& const_vec = vec;
    EXPECT_THROW(vec[3], std::out_of_range);
    EXPECT_THROW(vec[static_cast<size_t>(-1)], std::out_of_range);
    EXPECT_THROW(const_vec[3], std::out_of_range);
    EXPECT_EQ(0, const_vec[0]);
}

TEST(Vector, appends_many_elements_and_saves_order) {
    Vector<int> vec;
    for (int idx = 0; idx < 1000; ++idx)
        vec.push_back(idx);
    ASSERT_EQ(1000, vec.size());
    for (int idx = 0; idx < 1000; ++idx)
        EXPECT_EQ(idx, vec[idx]);
}

TEST(Vector, extends_when_current_storage_is_full) {
    Vector<int> vec(2);
    vec[0] = 10;
    vec[1] = 20;
    const size_t previous_capacity = vec.get_capacity();
    while (vec.size() < previous_capacity)
        vec.push_back(30);
    vec.push_back(40);
    EXPECT_GT(vec.get_capacity(), previous_capacity);
    EXPECT_EQ(10, vec[0]);
    EXPECT_EQ(20, vec[1]);
    EXPECT_EQ(40, vec.top());
}

TEST(Vector, can_append_own_element_during_reallocation) {
    Vector<int> vec;
    vec.push_back(1);
    while (vec.size() < vec.get_capacity())
        vec.push_back(2);
    vec.push_back(vec[0]);
    EXPECT_EQ(1, vec.top());
}

TEST(Vector, top_returns_last_element_without_removing_it) {
    Vector<int> vec;
    vec.push_back(10);
    vec.push_back(20);
    const Vector<int>& const_vec = vec;
    EXPECT_EQ(20, const_vec.top());
    EXPECT_EQ(2, const_vec.size());
    EXPECT_EQ(20, vec.top());
    EXPECT_EQ(2, vec.size());
}

TEST(Vector, top_of_empty_vector_throws) {
    Vector<int> vec;
    EXPECT_THROW(vec.top(), std::out_of_range);
}

TEST(Vector, pop_removes_last_element) {
    Vector<int> vec;
    vec.push_back(10);
    vec.push_back(20);
    EXPECT_EQ(2, vec.size());
    EXPECT_EQ(20, vec.top());
    vec.pop_back();
    EXPECT_EQ(1, vec.size());
    EXPECT_EQ(10, vec.top());
}

TEST(Vector, pop_of_empty_vector_throws) {
    Vector<int> vec;
    EXPECT_TRUE(vec.is_empty());
    EXPECT_THROW(vec.pop_back(), std::out_of_range);
    EXPECT_TRUE(vec.is_empty());
}

TEST(Vector, can_reuse_vector_after_removing_all_elements) {
    Vector<int> vec(3);
    while (!vec.is_empty())
        vec.pop_back();
    vec.push_back(99);
    EXPECT_EQ(1, vec.size());
    EXPECT_EQ(99, vec.top());
}

TEST(Vector, copied_vector_has_independent_storage) {
    Vector<std::string> source(2);
    source[0] = "original";
    Vector<std::string> copied(source);
    copied[0] = "copy";
    copied.pop_back();
    EXPECT_EQ("original", source[0]);
    EXPECT_EQ(2, source.size());
    EXPECT_EQ(1, copied.size());
}

TEST(Vector, copy_survives_after_source_destruction) {
    Vector<int> copied;
    {
        Vector<int> source(2);
        source[1] = 1;
        copied = source;
    }
    ASSERT_EQ(2, copied.size());
    EXPECT_EQ(1, copied[1]);
}

TEST(Vector, assignment_replaces_size_and_copies_elements) {
    Vector<int> source(3), target(1);
    source[2] = 42;
    target = source;
    ASSERT_EQ(3, target.size());
    EXPECT_EQ(42, target[2]);
    target[2] = 99;
    EXPECT_EQ(42, source[2]);
}

TEST(Vector, can_assign_empty_vector_and_then_reuse_it) {
    Vector<int> vec(3), empty_vec;
    vec = empty_vec;
    EXPECT_TRUE(vec.is_empty());
    vec.push_back(7);
    EXPECT_EQ(7, vec.top());
}

TEST(Vector, self_assignment_saves_contents) {
    Vector<int> vec(2);
    vec[1] = 17;
    Vector<int>& alias = vec;
    vec = alias;
    EXPECT_EQ(2, vec.size());
    EXPECT_EQ(17, vec[1]);
}

TEST(Vector, pop_and_destruction_release_owned_elements) {
    std::shared_ptr<int> ptr = std::make_shared<int>(42);
    {
        Vector<std::shared_ptr<int>> vec;
        vec.push_back(ptr);
        vec.push_back(ptr);
        EXPECT_EQ(3, ptr.use_count());
        vec.pop_back();
        EXPECT_EQ(2, ptr.use_count());
    }
    EXPECT_EQ(1, ptr.use_count());
}