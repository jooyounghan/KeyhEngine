#include "TestCommon.h"
#include "ReflectPropertyPolicyTest.h"
#include "ReflectPropertyPolicy.h"
#include "StaticBuffer.h"

using namespace keyh;

namespace
{
	static_assert(IsSame_v<reflect_policy_detail::RemoveCvRef_t<const int&>, int>);
	static_assert(reflect_policy_detail::ReflectContainerAdapter<Vector<int>>::is_registered);
	static_assert(reflect_policy_detail::ReflectContainerAdapter<HashSet<int>>::is_registered);
	static_assert(reflect_policy_detail::ReflectContainerAdapter<HashMap<int, int>>::is_registered);
}

void test_ReflectPropertyPolicy_normalizes_const_reference()
{
	printSection("ReflectPropertyPolicy - normalize const ref");

	CHECK(ReflectPropertyPolicy<const int&>::isEqual(3, 3));
	CHECK(ReflectPropertyPolicy<const int&>::isEqual(3, 4) == false);
}

void test_ReflectPropertyPolicy_vector_equality()
{
	printSection("ReflectPropertyPolicy - vector equality");

	Vector<int> lhs;
	lhs.push_back(1);
	lhs.push_back(2);

	Vector<int> rhs;
	rhs.push_back(1);
	rhs.push_back(2);

	Vector<int> different;
	different.push_back(1);
	different.push_back(3);

	CHECK(ReflectPropertyPolicy<Vector<int>>::isEqual(lhs, rhs));
	CHECK(ReflectPropertyPolicy<Vector<int>>::isEqual(lhs, different) == false);
}

void test_ReflectPropertyPolicy_hash_set_equality()
{
	printSection("ReflectPropertyPolicy - hash set equality");

	HashSet<int> lhs;
	lhs.insert(1);
	lhs.insert(7);

	HashSet<int> rhs;
	rhs.insert(7);
	rhs.insert(1);

	HashSet<int> different;
	different.insert(1);
	different.insert(9);

	CHECK(ReflectPropertyPolicy<HashSet<int>>::isEqual(lhs, rhs));
	CHECK(ReflectPropertyPolicy<HashSet<int>>::isEqual(lhs, different) == false);
}

void test_ReflectPropertyPolicy_hash_map_equality()
{
	printSection("ReflectPropertyPolicy - hash map equality");

	HashMap<int, int> lhs;
	lhs.insert(1, 10);
	lhs.insert(7, 70);

	HashMap<int, int> rhs;
	rhs.insert(7, 70);
	rhs.insert(1, 10);

	HashMap<int, int> differentValue;
	differentValue.insert(1, 10);
	differentValue.insert(7, 71);

	HashMap<int, int> missingKey;
	missingKey.insert(1, 10);

	CHECK((ReflectPropertyPolicy<HashMap<int, int>>::isEqual(lhs, rhs)));
	CHECK((ReflectPropertyPolicy<HashMap<int, int>>::isEqual(lhs, differentValue) == false));
	CHECK((ReflectPropertyPolicy<HashMap<int, int>>::isEqual(lhs, missingKey) == false));
}

void test_ReflectPropertyPolicy_vector_json_serialization()
{
	printSection("ReflectPropertyPolicy - vector json");

	Vector<int> value;
	value.push_back(1);
	value.push_back(2);
	value.push_back(3);

	StaticBufferA256Bytes buffer;
	ReflectPropertyPolicy<const Vector<int>&>::serializeToJson(&buffer, value);

	CHECK(std::strcmp(buffer.getBuffer(), "[1,2,3]") == 0);
}
