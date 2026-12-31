#include <gtest/gtest.h>

#include "Fusion/Core.h"

#include <thread>
#include <vector>

using namespace Fusion;

#pragma region FString

TEST(FStringTest, DefaultConstructor)
{
    FString str;
    EXPECT_EQ(str.ByteLength(), 0);
    EXPECT_TRUE(str.IsEmpty());
    EXPECT_STREQ(str.CStr(), "");
}

TEST(FStringTest, ConstructFromCStr)
{
    FString str("Hello");
    EXPECT_EQ(str.ByteLength(), 5);
    EXPECT_FALSE(str.IsEmpty());
    EXPECT_STREQ(str.CStr(), "Hello");
}

TEST(FStringTest, ConstructFromNullCStr)
{
    FString str(nullptr);
    EXPECT_TRUE(str.IsEmpty());
    EXPECT_EQ(str.ByteLength(), 0);
}

TEST(FStringTest, ConstructFromStringView)
{
    std::string_view sv = "Hello";
    FString str(sv);
    EXPECT_EQ(str.ByteLength(), 5);
    EXPECT_STREQ(str.CStr(), "Hello");
}

TEST(FStringTest, ConstructFromStdString)
{
    std::string s = "Hello";
    FString str(s);
    EXPECT_EQ(str.ByteLength(), 5);
    EXPECT_STREQ(str.CStr(), "Hello");
}

TEST(FStringTest, CopyConstructor)
{
    FString a("Hello");
    FString b(a);
    EXPECT_EQ(b.ByteLength(), a.ByteLength());
    EXPECT_STREQ(b.CStr(), "Hello");
}

TEST(FStringTest, MoveConstructor)
{
    FString a("Hello");
    FString b(std::move(a));
    EXPECT_STREQ(b.CStr(), "Hello");
    EXPECT_TRUE(a.IsEmpty());
}

TEST(FStringTest, CopyAssignment)
{
    FString a("Hello");
    FString b;
    b = a;
    EXPECT_STREQ(b.CStr(), "Hello");
    EXPECT_STREQ(a.CStr(), "Hello"); // a unchanged
}

TEST(FStringTest, MoveAssignment)
{
    FString a("Hello");
    FString b;
    b = std::move(a);
    EXPECT_STREQ(b.CStr(), "Hello");
    EXPECT_TRUE(a.IsEmpty());
}

TEST(FStringTest, AssignFromCStr)
{
    FString str;
    str = "World";
    EXPECT_STREQ(str.CStr(), "World");
    EXPECT_EQ(str.ByteLength(), 5);
}

TEST(FStringTest, AssignFromStringView)
{
    FString str;
    str = std::string_view("World");
    EXPECT_STREQ(str.CStr(), "World");
}

// SSO boundary: 15 bytes inline, 16+ goes to heap
TEST(FStringTest, SSOBoundaryInline)
{
    FString str("123456789012345"); // exactly 15 bytes
    EXPECT_EQ(str.ByteLength(), 15);
    EXPECT_STREQ(str.CStr(), "123456789012345");
}

TEST(FStringTest, SSOBoundaryHeap)
{
    FString str("1234567890123456"); // 16 bytes, goes to heap
    EXPECT_EQ(str.ByteLength(), 16);
    EXPECT_STREQ(str.CStr(), "1234567890123456");
}

TEST(FStringTest, AppendOperatorPlusEquals)
{
    FString str("Hello");
    str += " World";
    EXPECT_STREQ(str.CStr(), "Hello World");
    EXPECT_EQ(str.ByteLength(), 11);
}

TEST(FStringTest, AppendOperatorPlus)
{
    FString a("Hello");
    FString b = a + " World";
    EXPECT_STREQ(b.CStr(), "Hello World");
    EXPECT_STREQ(a.CStr(), "Hello"); // a unchanged
}

TEST(FStringTest, AppendCausesSSoToHeapTransition)
{
    FString str("Hello!!");    // 7 bytes, SSO
    str += " This is a long string"; // pushes past 15 bytes, triggers heap
    EXPECT_STREQ(str.CStr(), "Hello!! This is a long string");
}

TEST(FStringTest, EqualityWithFString)
{
    FString a("Hello");
    FString b("Hello");
    FString c("World");
    EXPECT_EQ(a, b);
    EXPECT_NE(a, c);
}

TEST(FStringTest, EqualityWithCStr)
{
    FString str("Hello");
    EXPECT_EQ(str, "Hello");
    EXPECT_NE(str, "World");
}

TEST(FStringTest, EqualityWithStringView)
{
    FString str("Hello");
    EXPECT_EQ(str, std::string_view("Hello"));
    EXPECT_NE(str, std::string_view("World"));
}

TEST(FStringTest, View)
{
    FString str("Hello");
    std::string_view view = str.View();
    EXPECT_EQ(view, "Hello");
    EXPECT_EQ(view.size(), 5);
}

TEST(FStringTest, ToStdString)
{
    FString str("Hello");
    std::string s = str.ToStdString();
    EXPECT_EQ(s, "Hello");
}

// UTF-8: "café" — 4 codepoints, 5 bytes (é is 2 bytes in UTF-8)
TEST(FStringTest, UTF8ByteLengthVsCodepoints)
{
    FString str("café");

    EXPECT_EQ(std::ranges::distance(str.Codepoints()), 4); // 4 codepoints
    EXPECT_EQ(str.ByteLength(), 5);                        // 5 bytes
}

// UTF-8: "こんにちは" — 5 codepoints, 15 bytes (3 bytes each in UTF-8)
TEST(FStringTest, UTF8JapaneseSSoBoundary)
{
    FString str("こんにちは");
    EXPECT_EQ(std::ranges::distance(str.Codepoints()), 5); // 5 codepoints
    EXPECT_EQ(str.ByteLength(), 15);                       // 15 bytes, exactly SSO limit
}

// UTF-8: "こんにちは!" — 6 codepoints, 16 bytes (heap)
TEST(FStringTest, UTF8JapaneseHeap)
{
    FString str("こんにちは!");
    EXPECT_EQ(std::ranges::distance(str.Codepoints()), 6);
    EXPECT_EQ(str.ByteLength(), 16);
}

TEST(FStringTest, UTF8CodepointsDecodeCorrectly)
{
    FString str("café");
    str += " latte";
    EXPECT_EQ(std::ranges::distance(str.Codepoints()), 10); // 4 + 6 codepoints
    EXPECT_EQ(str.ByteLength(), 11);                        // 5 + 6 bytes
}

#pragma endregion FString

#pragma region Ptr

class FTestObject : public FObject
{
    FUSION_CLASS(FTestObject, FObject)
public:
    std::atomic<int> m_Value = 0;
};

TEST(PtrTest, ThreadSafety)
{
    // Shared strong ref — all threads copy from this
    Ref<FTestObject> shared = new FTestObject();

    constexpr int threadCount    = 8;
    constexpr int opsPerThread   = 10000;

    std::vector<std::thread> threads;
    threads.reserve(threadCount * 2);

    // Strong ref threads: repeatedly copy and release Ptr<T>
    for (int i = 0; i < threadCount; ++i)
    {
        threads.emplace_back([&]()
        {
            for (int j = 0; j < opsPerThread; ++j)
            {
                Ref<FTestObject> local = shared;
                if (local)
                    local->m_Value.fetch_add(1, std::memory_order_relaxed);
            }
        });
    }

    // Weak ref threads: repeatedly lock and release WeakPtr<T>
    WeakRef<FTestObject> weak = shared;
    for (int i = 0; i < threadCount; ++i)
    {
        threads.emplace_back([&]()
        {
            for (int j = 0; j < opsPerThread; ++j)
            {
                Ref<FTestObject> locked = weak.Lock();
                if (locked)
                    locked->m_Value.fetch_add(1, std::memory_order_relaxed);
            }
        });
    }

    for (auto& t : threads)
        t.join();

    // Object should still be alive — shared still holds a strong ref
    EXPECT_TRUE(shared.IsValid());
    EXPECT_EQ(shared->m_Value.load(), threadCount * opsPerThread * 2);

    // Release shared — object should be destroyed, weak should be dead
    shared = nullptr;
    EXPECT_FALSE(weak.IsValid());
    EXPECT_EQ(weak.Lock(), nullptr);
}

#pragma endregion Ptr

#pragma region Delegate

class FDelegateTest : public FObject
{
    FUSION_CLASS(FDelegateTest, FObject)
public:

    FDelegateTest()
    {

    }

    int Func1(const FString& str)
    {
        return (int)str.Size();
    }

    void VoidFunc(int value)
    {
        LastValue = value;
    }

    int LastValue = 0;
};

TEST(DelegateTest, TargetLifecycle)
{
    FDelegate<int(const FString&)> delegate;

    WeakRef<FDelegateTest> weakRef;

    {
        Ref<FDelegateTest> object = NewObject<FDelegateTest>(nullptr);
        weakRef = object;
        EXPECT_TRUE(weakRef.IsValid());

        delegate.Bind(object, &FDelegateTest::Func1);

        EXPECT_TRUE(delegate.IsBound());

        EXPECT_EQ(delegate("1234"), 4);
    }

#if FUSION_EXCEPTIONS
    EXPECT_THROW(delegate("something"), FException);
#endif

    EXPECT_FALSE(delegate.IsBound());
    EXPECT_TRUE(weakRef.IsNull());
}

TEST(DelegateTest, BindLambda)
{
    FDelegate<int(int, int)> delegate;
    delegate.Bind([](int a, int b) { return a + b; });

    EXPECT_TRUE(delegate.IsBound());
    EXPECT_EQ(delegate(3, 4), 7);
}

TEST(DelegateTest, Unbind)
{
    FDelegate<void()> delegate;
    delegate.Bind([] {});
    EXPECT_TRUE(delegate.IsBound());

    delegate.Unbind();
    EXPECT_FALSE(delegate.IsBound());
}

TEST(DelegateTest, AssignNullptr)
{
    FDelegate<void()> delegate;
    delegate.Bind([] {});
    delegate = nullptr;
    EXPECT_FALSE(delegate.IsBound());
}

TEST(DelegateTest, ExecuteIfBound_WhenBound)
{
    int called = 0;
    FDelegate<void()> delegate;
    delegate.Bind([&] { called++; });

    bool result = delegate.ExecuteIfBound();
    EXPECT_TRUE(result);
    EXPECT_EQ(called, 1);
}

TEST(DelegateTest, ExecuteIfBound_WhenNotBound)
{
    FDelegate<void()> delegate;
    bool result = delegate.ExecuteIfBound();
    EXPECT_FALSE(result);
}

TEST(DelegateTest, BindMemberFunctionViaRef)
{
    Ref<FDelegateTest> object = NewObject<FDelegateTest>(nullptr);
    FDelegate<void(int)> delegate;
    delegate.Bind(object, &FDelegateTest::VoidFunc);

    EXPECT_TRUE(delegate.IsBound());
    delegate(42);
    EXPECT_EQ(object->LastValue, 42);
}

TEST(DelegateTest, BindMemberFunctionViaWeakRef)
{
    Ref<FDelegateTest> object = NewObject<FDelegateTest>(nullptr);
    WeakRef<FDelegateTest> weak = object;

    FDelegate<void(int)> delegate;
    delegate.Bind(weak, &FDelegateTest::VoidFunc);

    EXPECT_TRUE(delegate.IsBound());
    delegate(99);
    EXPECT_EQ(object->LastValue, 99);
}

TEST(DelegateTest, ReBindOverwritesPrevious)
{
    int counter = 0;
    FDelegate<void()> delegate;
    delegate.Bind([&] { counter += 1; });
    delegate.Bind([&] { counter += 10; });

    delegate();
    EXPECT_EQ(counter, 10); // only the second binding fires
}

TEST(DelegateTest, BoolConversion)
{
    FDelegate<void()> delegate;
    EXPECT_FALSE(static_cast<bool>(delegate));

    delegate.Bind([] {});
    EXPECT_TRUE(static_cast<bool>(delegate));
}

#pragma endregion Delegate

#pragma region Signal

class FSignalTest : public FObject
{
    FUSION_CLASS(FSignalTest, FObject)
public:
    int LastValue  = 0;
    int CallCount  = 0;

    void OnValue(int v)
    {
        LastValue = v;
        CallCount++;
    }
};

TEST(SignalTest, AddLambdaAndBroadcast)
{
    FSignal<void(int)> signal;
    int received = 0;

    signal.Add([&](int v) { received = v; });
    signal.Broadcast(42);

    EXPECT_EQ(received, 42);
}

TEST(SignalTest, MultipleListeners)
{
    FSignal<void(int)> signal;
    int a = 0, b = 0, c = 0;

    signal.Add([&](int v) { a = v; });
    signal.Add([&](int v) { b = v * 2; });
    signal.Add([&](int v) { c = v * 3; });

    signal.Broadcast(5);

    EXPECT_EQ(a, 5);
    EXPECT_EQ(b, 10);
    EXPECT_EQ(c, 15);
}

TEST(SignalTest, RemoveByHandle)
{
    FSignal<void(int)> signal;
    int received = 0;

    FSignalHandle handle = signal.Add([&](int v) { received = v; });
    signal.Remove(handle);
    signal.Broadcast(99);

    EXPECT_EQ(received, 0); // never called
    EXPECT_EQ(signal.Count(), 0);
}

TEST(SignalTest, RemoveAll)
{
    FSignal<void()> signal;
    int count = 0;

    signal.Add([&] { count++; });
    signal.Add([&] { count++; });
    signal.Add([&] { count++; });

    signal.RemoveAll();
    signal.Broadcast();

    EXPECT_EQ(count, 0);
    EXPECT_EQ(signal.Count(), 0);
}

TEST(SignalTest, RemoveDuringBroadcast)
{
    FSignal<void()> signal;
    int count = 0;
    FSignalHandle handle;

    handle = signal.Add([&]
    {
        count++;
        signal.Remove(handle); // remove self mid-broadcast
    });

    signal.Broadcast();
    EXPECT_EQ(count, 1);

    // After broadcast the deferred removal should have been swept
    EXPECT_EQ(signal.Count(), 0);

    // Broadcast again — should not fire
    signal.Broadcast();
    EXPECT_EQ(count, 1);
}

TEST(SignalTest, RemoveAllDuringBroadcast)
{
    FSignal<void()> signal;
    int count = 0;

    signal.Add([&]
    {
        count++;
        signal.RemoveAll(); // unbinds all bindings immediately, including the second one
    });
    signal.Add([&] { count++; }); // second listener — unbound before loop reaches it

    signal.Broadcast();

    // First listener fires and calls RemoveAll — second listener is unbound mid-loop
    // and therefore skipped. Only count=1 after the first broadcast.
    EXPECT_EQ(count, 1);
    EXPECT_EQ(signal.Count(), 0);

    // Second broadcast fires nothing
    signal.Broadcast();
    EXPECT_EQ(count, 1);
}

TEST(SignalTest, MemberFunctionListener)
{
    Ref<FSignalTest> obj = NewObject<FSignalTest>(nullptr);
    FSignal<void(int)> signal;

    signal.Add(obj, &FSignalTest::OnValue);
    signal.Broadcast(7);

    EXPECT_EQ(obj->LastValue, 7);
    EXPECT_EQ(obj->CallCount, 1);
}

TEST(SignalTest, DestroyedObjectListenerSkipped)
{
    FSignal<void(int)> signal;
    int outsideCount = 0;

    {
        Ref<FSignalTest> obj = NewObject<FSignalTest>(nullptr);
        signal.Add(obj, &FSignalTest::OnValue);
        signal.Add([&](int) { outsideCount++; });
        // obj destroyed here
    }

    // Binding with dead target should be skipped (IsBound returns false)
    signal.Broadcast(10);
    EXPECT_EQ(outsideCount, 1); // lambda still fires
}

TEST(SignalTest, NoArgLambdaOnParameterizedSignal)
{
    // Signal accepts int but listener ignores it
    FSignal<void(int)> signal;
    int called = 0;

    signal.Add([&] { called++; });
    signal.Broadcast(123);

    EXPECT_EQ(called, 1);
}

TEST(SignalTest, HandleValidityAfterRemove)
{
    FSignalHandle handle = FSignalHandle::Invalid();
    EXPECT_FALSE(handle.IsValid());

    FSignal<void()> signal;
    handle = signal.Add([] {});
    EXPECT_TRUE(handle.IsValid());

    signal.Remove(handle);
    // Handle struct itself is still "valid" (has an ID) — validity means it was issued
    // but the binding is gone from the signal
    EXPECT_EQ(signal.Count(), 0);
}

TEST(SignalTest, CountReflectsBindings)
{
    FSignal<void()> signal;
    EXPECT_EQ(signal.Count(), 0);
    EXPECT_FALSE(signal.IsBound());

    auto h1 = signal.Add([] {});
    EXPECT_EQ(signal.Count(), 1);
    EXPECT_TRUE(signal.IsBound());

    auto h2 = signal.Add([] {});
    EXPECT_EQ(signal.Count(), 2);

    signal.Remove(h1);
    EXPECT_EQ(signal.Count(), 1);

    signal.Remove(h2);
    EXPECT_EQ(signal.Count(), 0);
    EXPECT_FALSE(signal.IsBound());
}

TEST(SignalTest, BroadcastWithNoListeners)
{
    FSignal<void(int)> signal;
    EXPECT_NO_THROW(signal.Broadcast(42));
}

TEST(SignalTest, BroadcastMultipleTimes)
{
    FSignal<void(int)> signal;
    int total = 0;

    signal.Add([&](int v) { total += v; });

    signal.Broadcast(1);
    signal.Broadcast(2);
    signal.Broadcast(3);

    EXPECT_EQ(total, 6);
}

TEST(SignalTest, MoveSignal)
{
    FSignal<void(int)> a;
    int received = 0;
    a.Add([&](int v) { received = v; });

    FSignal<void(int)> b = std::move(a);
    b.Broadcast(55);

    EXPECT_EQ(received, 55);
    EXPECT_EQ(b.Count(), 1);
}

#pragma endregion Signal

#pragma region FArray

TEST(FArrayTest, DefaultConstructorEmpty)
{
    TArray<int> arr;
    EXPECT_EQ(arr.Size(), 0);
    EXPECT_TRUE(arr.IsEmpty());
    EXPECT_EQ(arr.Capacity(), 4); // default InlineCapacity
}

TEST(FArrayTest, InitializerList)
{
    TArray<int> arr = { 1, 2, 3 };
    EXPECT_EQ(arr.Size(), 3);
    EXPECT_EQ(arr[0], 1);
    EXPECT_EQ(arr[1], 2);
    EXPECT_EQ(arr[2], 3);
}

TEST(FArrayTest, AddAndAccess)
{
    TArray<int> arr;
    arr.Add(10);
    arr.Add(20);
    arr.Add(30);
    EXPECT_EQ(arr.Size(), 3);
    EXPECT_EQ(arr.First(), 10);
    EXPECT_EQ(arr.Last(), 30);
}

TEST(FArrayTest, EmplaceReturnsRef)
{
    TArray<std::string> arr;
    std::string& ref = arr.Emplace("hello");
    EXPECT_EQ(ref, "hello");
    EXPECT_EQ(arr.Size(), 1);
}

TEST(FArrayTest, Pop)
{
    TArray<int> arr = { 1, 2, 3 };
    arr.Pop();
    EXPECT_EQ(arr.Size(), 2);
    EXPECT_EQ(arr.Last(), 2);
}

TEST(FArrayTest, PopEmpty)
{
    TArray<int> arr;
    EXPECT_THROW(arr.Pop(), FException);
}

TEST(FArrayTest, RemoveAtOrdered)
{
    TArray<int> arr = { 10, 20, 30, 40 };
    arr.RemoveAt(1); // remove 20
    EXPECT_EQ(arr.Size(), 3);
    EXPECT_EQ(arr[0], 10);
    EXPECT_EQ(arr[1], 30);
    EXPECT_EQ(arr[2], 40);
}

TEST(FArrayTest, RemoveAtSwapUnordered)
{
    TArray<int> arr = { 10, 20, 30, 40 };
    arr.RemoveAtSwapLast(1); // swaps 20 with 40
    EXPECT_EQ(arr.Size(), 3);
    EXPECT_EQ(arr[0], 10);
    EXPECT_EQ(arr[1], 40);
    EXPECT_EQ(arr[2], 30);
}

TEST(FArrayTest, RemoveAtSwapLastElement)
{
    TArray<int> arr = { 10, 20, 30 };
    arr.RemoveAtSwapLast(2); // removing last — no swap needed
    EXPECT_EQ(arr.Size(), 2);
    EXPECT_EQ(arr[0], 10);
    EXPECT_EQ(arr[1], 20);
}

TEST(FArrayTest, Clear)
{
    TArray<int> arr = { 1, 2, 3 };
    arr.Clear();
    EXPECT_EQ(arr.Size(), 0);
    EXPECT_TRUE(arr.IsEmpty());
}

TEST(FArrayTest, ReserveDoesNotShrink)
{
    TArray<int> arr;
    arr.Reserve(20);
    EXPECT_GE(arr.Capacity(), 20);
    arr.Reserve(5);
    EXPECT_GE(arr.Capacity(), 20); // should not shrink
}

TEST(FArrayTest, ResizeDefaultValue)
{
    TArray<int> arr;
    arr.Resize(5);
    EXPECT_EQ(arr.Size(), 5);
    for (size_t i = 0; i < arr.Size(); ++i)
        EXPECT_EQ(arr[i], 0);
}

TEST(FArrayTest, ResizeWithValue)
{
    TArray<int> arr;
    arr.Resize(4, 42);
    EXPECT_EQ(arr.Size(), 4);
    for (size_t i = 0; i < arr.Size(); ++i)
        EXPECT_EQ(arr[i], 42);
}

TEST(FArrayTest, ResizeShrink)
{
    TArray<int> arr = { 1, 2, 3, 4, 5 };
    arr.Resize(3);
    EXPECT_EQ(arr.Size(), 3);
    EXPECT_EQ(arr[2], 3);
}

TEST(FArrayTest, Contains)
{
    TArray<int> arr = { 10, 20, 30 };
    EXPECT_TRUE(arr.Contains(20));
    EXPECT_FALSE(arr.Contains(99));
}

TEST(FArrayTest, IndexOf)
{
    TArray<int> arr = { 10, 20, 30 };
    EXPECT_EQ(arr.IndexOf(20), 1);
    EXPECT_EQ(arr.IndexOf(99), TArray<int>::npos);
}

// SBO boundary: inline capacity is 8, adding a 9th element triggers heap growth
TEST(FArrayTest, SBOInlineBoundary)
{
    TArray<int> arr;
    for (int i = 0; i < 8; ++i)
        arr.Add(i);
    EXPECT_EQ(arr.Size(), 8);
    EXPECT_EQ(arr.Capacity(), 8);

    arr.Add(8); // triggers grow
    EXPECT_EQ(arr.Size(), 9);
    EXPECT_GE(arr.Capacity(), 9);

    for (int i = 0; i < 9; ++i)
        EXPECT_EQ(arr[i], i);
}

TEST(FArrayTest, CopyConstructor)
{
    TArray<int> a = { 1, 2, 3 };
    TArray<int> b(a);
    EXPECT_EQ(b.Size(), 3);
    EXPECT_EQ(b[0], 1);
    b[0] = 99;
    EXPECT_EQ(a[0], 1); // deep copy — a unchanged
}

TEST(FArrayTest, MoveConstructorInline)
{
    TArray<int> a = { 1, 2, 3 };
    TArray<int> b(std::move(a));
    EXPECT_EQ(b.Size(), 3);
    EXPECT_EQ(b[0], 1);
    EXPECT_EQ(a.Size(), 0); // a emptied
}

TEST(FArrayTest, MoveConstructorHeap)
{
    TArray<int> a;
    for (int i = 0; i < 16; ++i) // force heap
        a.Add(i);

    TArray<int> b(std::move(a));
    EXPECT_EQ(b.Size(), 16);
    EXPECT_EQ(b[0], 0);
    EXPECT_EQ(b[15], 15);
    EXPECT_EQ(a.Size(), 0);
}

TEST(FArrayTest, CopyAssignment)
{
    TArray<int> a = { 1, 2, 3 };
    TArray<int> b;
    b = a;
    EXPECT_EQ(b.Size(), 3);
    EXPECT_EQ(a.Size(), 3); // a unchanged
}

TEST(FArrayTest, MoveAssignment)
{
    TArray<int> a = { 1, 2, 3 };
    TArray<int> b;
    b = std::move(a);
    EXPECT_EQ(b.Size(), 3);
    EXPECT_EQ(a.Size(), 0);
}

TEST(FArrayTest, RangeFor)
{
    TArray<int> arr = { 1, 2, 3, 4 };
    int sum = 0;
    for (int v : arr)
        sum += v;
    EXPECT_EQ(sum, 10);
}

TEST(FArrayTest, CustomInlineCapacity)
{
    TArray<int, 2> arr;
    EXPECT_EQ(arr.Capacity(), 2);
    arr.Add(1);
    arr.Add(2);
    EXPECT_EQ(arr.Capacity(), 2);
    arr.Add(3); // goes to heap
    EXPECT_GE(arr.Capacity(), 3);
    EXPECT_EQ(arr.Size(), 3);
}

TEST(FArrayTest, ZeroInlineCapacity)
{
    TArray<int, 0> arr;
    EXPECT_EQ(arr.Capacity(), 0);
    arr.Add(1);
    EXPECT_EQ(arr.Size(), 1);
    EXPECT_EQ(arr[0], 1);
}

TEST(FArrayTest, NonTrivialType)
{
    TArray<FString> arr;
    arr.Add(FString("hello"));
    arr.Add(FString("world"));
    EXPECT_EQ(arr.Size(), 2);
    EXPECT_EQ(arr[0], "hello");
    EXPECT_EQ(arr[1], "world");

    arr.RemoveAt(0);
    EXPECT_EQ(arr.Size(), 1);
    EXPECT_EQ(arr[0], "world");
}

#pragma endregion FArray

#pragma region FVec2

TEST(FVec2Test, DefaultConstructor)
{
    FVec2 v;
    EXPECT_EQ(v.x, 0.0f);
    EXPECT_EQ(v.y, 0.0f);
}

TEST(FVec2Test, ScalarConstructor)
{
    FVec2 v(3.0f);
    EXPECT_EQ(v.x, 3.0f);
    EXPECT_EQ(v.y, 3.0f);
}

TEST(FVec2Test, XYConstructor)
{
    FVec2 v(1.0f, 2.0f);
    EXPECT_EQ(v.x, 1.0f);
    EXPECT_EQ(v.y, 2.0f);
}

TEST(FVec2Test, UnionAliases)
{
    FVec2 v(3.0f, 4.0f);
    EXPECT_EQ(v.width,  3.0f);
    EXPECT_EQ(v.height, 4.0f);
    EXPECT_EQ(v.left,   3.0f);
    EXPECT_EQ(v.right,  4.0f);
    EXPECT_EQ(v.top,    3.0f);
    EXPECT_EQ(v.bottom, 4.0f);
    EXPECT_EQ(v.xy[0],  3.0f);
    EXPECT_EQ(v.xy[1],  4.0f);
}

TEST(FVec2Test, StaticConstants)
{
    EXPECT_EQ(FVec2::Zero(), FVec2(0.0f, 0.0f));
    EXPECT_EQ(FVec2::One(),  FVec2(1.0f, 1.0f));
}

TEST(FVec2Test, Arithmetic)
{
    FVec2 a(1.0f, 2.0f);
    FVec2 b(3.0f, 4.0f);

    EXPECT_EQ(a + b, FVec2(4.0f, 6.0f));
    EXPECT_EQ(b - a, FVec2(2.0f, 2.0f));
    EXPECT_EQ(a * b, FVec2(3.0f, 8.0f));
    EXPECT_EQ(a * 2.0f, FVec2(2.0f, 4.0f));
    EXPECT_EQ(2.0f * a, FVec2(2.0f, 4.0f));
    EXPECT_EQ(b / 2.0f, FVec2(1.5f, 2.0f));
    EXPECT_EQ(-a, FVec2(-1.0f, -2.0f));
}

TEST(FVec2Test, CompoundAssignment)
{
    FVec2 v(2.0f, 4.0f);
    v += FVec2(1.0f, 1.0f);
    EXPECT_EQ(v, FVec2(3.0f, 5.0f));
    v -= FVec2(1.0f, 1.0f);
    EXPECT_EQ(v, FVec2(2.0f, 4.0f));
    v *= 2.0f;
    EXPECT_EQ(v, FVec2(4.0f, 8.0f));
    v /= 2.0f;
    EXPECT_EQ(v, FVec2(2.0f, 4.0f));
}

TEST(FVec2Test, Equality)
{
    EXPECT_EQ(FVec2(1.0f, 2.0f), FVec2(1.0f, 2.0f));
    EXPECT_NE(FVec2(1.0f, 2.0f), FVec2(1.0f, 3.0f));
}

TEST(FVec2Test, IndexOperator)
{
    FVec2 v(5.0f, 6.0f);
    EXPECT_EQ(v[0], 5.0f);
    EXPECT_EQ(v[1], 6.0f);
    v[0] = 9.0f;
    EXPECT_EQ(v.x, 9.0f);
}

TEST(FVec2Test, IndexOutOfBounds)
{
    FVec2 v(1.0f, 2.0f);
    EXPECT_THROW(v[2], FException);
}

TEST(FVec2Test, SqrMagnitude)
{
    FVec2 v(3.0f, 4.0f);
    EXPECT_FLOAT_EQ(v.GetSqrMagnitude(), 25.0f);
}

TEST(FVec2Test, Magnitude)
{
    FVec2 v(3.0f, 4.0f);
    EXPECT_FLOAT_EQ(v.GetMagnitude(), 5.0f);
}

TEST(FVec2Test, Normalized)
{
    FVec2 v(3.0f, 0.0f);
    EXPECT_FLOAT_EQ(v.GetNormalized().GetMagnitude(), 1.0f);
}

TEST(FVec2Test, NormalizedZeroVector)
{
    // Zero vector should not crash — returns zero
    EXPECT_EQ(FVec2::Zero().GetNormalized(), FVec2(0.0f, 0.0f));
}

TEST(FVec2Test, Dot)
{
    EXPECT_FLOAT_EQ(FVec2::Dot({ 1.0f, 0.0f }, { 0.0f, 1.0f }), 0.0f); // perpendicular
    EXPECT_FLOAT_EQ(FVec2::Dot({ 1.0f, 0.0f }, { 1.0f, 0.0f }), 1.0f); // parallel
}

TEST(FVec2Test, Distance)
{
    EXPECT_FLOAT_EQ(FVec2::Distance({ 0.0f, 0.0f }, { 3.0f, 4.0f }), 5.0f);
}

TEST(FVec2Test, MinMax)
{
    FVec2 a(1.0f, 5.0f);
    FVec2 b(3.0f, 2.0f);
    EXPECT_EQ(FVec2::Min(a, b), FVec2(1.0f, 2.0f));
    EXPECT_EQ(FVec2::Max(a, b), FVec2(3.0f, 5.0f));
}

TEST(FVec2Test, Lerp)
{
    FVec2 from(0.0f, 0.0f);
    FVec2 to(10.0f, 20.0f);
    EXPECT_EQ(FVec2::Lerp(from, to, 0.5f), FVec2(5.0f, 10.0f));
    EXPECT_EQ(FVec2::Lerp(from, to, 0.0f), from);
    EXPECT_EQ(FVec2::Lerp(from, to, 1.0f), to);
}

#pragma endregion FVec2

#pragma region FVec2i

TEST(FVec2iTest, DefaultConstructor)
{
    FVec2i v;
    EXPECT_EQ(v.x, 0);
    EXPECT_EQ(v.y, 0);
}

TEST(FVec2iTest, XYConstructor)
{
    FVec2i v(3, 7);
    EXPECT_EQ(v.x, 3);
    EXPECT_EQ(v.y, 7);
}

TEST(FVec2iTest, UnionAliases)
{
    FVec2i v(8, 16);
    EXPECT_EQ(v.width,  8);
    EXPECT_EQ(v.height, 16);
    EXPECT_EQ(v.xy[0],  8);
    EXPECT_EQ(v.xy[1],  16);
}

TEST(FVec2iTest, Arithmetic)
{
    FVec2i a(2, 3);
    FVec2i b(4, 5);
    EXPECT_EQ(a + b, FVec2i(6, 8));
    EXPECT_EQ(b - a, FVec2i(2, 2));
    EXPECT_EQ(a * b, FVec2i(8, 15));
    EXPECT_EQ(a * 3, FVec2i(6, 9));
    EXPECT_EQ(3 * a, FVec2i(6, 9));
    EXPECT_EQ(b / 2, FVec2i(2, 2));
    EXPECT_EQ(-a,    FVec2i(-2, -3));
}

TEST(FVec2iTest, IndexOutOfBounds)
{
    FVec2i v(1, 2);
    EXPECT_THROW(v[2], FException);
}

TEST(FVec2iTest, ConversionToFVec2)
{
    FVec2i vi(3, 4);
    FVec2  vf = static_cast<FVec2>(vi);
    EXPECT_FLOAT_EQ(vf.x, 3.0f);
    EXPECT_FLOAT_EQ(vf.y, 4.0f);
}

TEST(FVec2iTest, ConversionFromFVec2Truncates)
{
    FVec2  vf(3.9f, 4.1f);
    FVec2i vi(vf);
    EXPECT_EQ(vi.x, 3);
    EXPECT_EQ(vi.y, 4);
}

TEST(FVec2iTest, MinMax)
{
    FVec2i a(1, 9);
    FVec2i b(5, 3);
    EXPECT_EQ(FVec2i::Min(a, b), FVec2i(1, 3));
    EXPECT_EQ(FVec2i::Max(a, b), FVec2i(5, 9));
}

#pragma endregion FVec2i

#pragma region FRect

TEST(FRectTest, DefaultConstructor)
{
    FRect r;
    EXPECT_EQ(r.left,   0.0f);
    EXPECT_EQ(r.top,    0.0f);
    EXPECT_EQ(r.right,  0.0f);
    EXPECT_EQ(r.bottom, 0.0f);
    EXPECT_TRUE(r.IsEmpty());
}

TEST(FRectTest, ConstructFromLTRB)
{
    FRect r(1.0f, 2.0f, 5.0f, 6.0f);
    EXPECT_EQ(r.left,   1.0f);
    EXPECT_EQ(r.top,    2.0f);
    EXPECT_EQ(r.right,  5.0f);
    EXPECT_EQ(r.bottom, 6.0f);
}

TEST(FRectTest, ConstructFromMinMax)
{
    FRect r(FVec2(1.0f, 2.0f), FVec2(5.0f, 6.0f));
    EXPECT_EQ((FVec2{r.left, r.top}),    FVec2(1.0f, 2.0f));
    EXPECT_EQ((FVec2{r.right, r.bottom}), FVec2(5.0f, 6.0f));
}

TEST(FRectTest, MinMaxConstructorSetsLTRB)
{
    FRect r(FVec2(1.0f, 2.0f), FVec2(5.0f, 6.0f));
    EXPECT_EQ(r.left,   1.0f);
    EXPECT_EQ(r.top,    2.0f);
    EXPECT_EQ(r.right,  5.0f);
    EXPECT_EQ(r.bottom, 6.0f);
}

TEST(FRectTest, FromSize)
{
    FRect r = FRect::FromSize(FVec2(1.0f, 2.0f), FVec2(4.0f, 6.0f));
    EXPECT_EQ(r.left,   1.0f);
    EXPECT_EQ(r.top,    2.0f);
    EXPECT_EQ(r.right,  5.0f);
    EXPECT_EQ(r.bottom, 8.0f);
}

TEST(FRectTest, FromSizeFloats)
{
    FRect r = FRect::FromSize(1.0f, 2.0f, 4.0f, 6.0f);
    EXPECT_EQ(r.right,  5.0f);
    EXPECT_EQ(r.bottom, 8.0f);
}

TEST(FRectTest, GetSizeAndCenter)
{
    FRect r(2.0f, 4.0f, 8.0f, 10.0f);
    EXPECT_EQ(r.GetSize(),   FVec2(6.0f, 6.0f));
    EXPECT_EQ(r.GetWidth(),  6.0f);
    EXPECT_EQ(r.GetHeight(), 6.0f);
    EXPECT_EQ(r.GetCenter(), FVec2(5.0f, 7.0f));
    EXPECT_FLOAT_EQ(r.GetArea(), 36.0f);
}

TEST(FRectTest, IsEmpty)
{
    EXPECT_TRUE(FRect(0.0f, 0.0f, 0.0f, 0.0f).IsEmpty());  // degenerate
    EXPECT_TRUE(FRect(5.0f, 0.0f, 3.0f, 1.0f).IsEmpty());  // inverted X
    EXPECT_FALSE(FRect(0.0f, 0.0f, 1.0f, 1.0f).IsEmpty());
}

TEST(FRectTest, ContainsPoint)
{
    FRect r(0.0f, 0.0f, 10.0f, 10.0f);
    EXPECT_TRUE(r.Contains({ 5.0f, 5.0f }));
    EXPECT_TRUE(r.Contains({ 0.0f, 0.0f }));   // border — inside
    EXPECT_TRUE(r.Contains({ 10.0f, 10.0f })); // border — inside
    EXPECT_FALSE(r.Contains({ 11.0f, 5.0f }));
}

TEST(FRectTest, Overlaps)
{
    FRect a(0.0f, 0.0f, 5.0f, 5.0f);
    FRect b(3.0f, 3.0f, 8.0f, 8.0f);
    FRect c(6.0f, 6.0f, 9.0f, 9.0f);
    EXPECT_TRUE(a.Overlaps(b));
    EXPECT_FALSE(a.Overlaps(c));
}

TEST(FRectTest, Translate)
{
    FRect r(1.0f, 2.0f, 4.0f, 6.0f);
    FRect t = r.Translate({ 1.0f, 2.0f });
    EXPECT_EQ(t.left,   2.0f);
    EXPECT_EQ(t.top,    4.0f);
    EXPECT_EQ(t.right,  5.0f);
    EXPECT_EQ(t.bottom, 8.0f);
}

TEST(FRectTest, Expand)
{
    FRect r(2.0f, 3.0f, 8.0f, 9.0f);
    FRect e = r.Expand(1.0f);
    EXPECT_EQ(e.left,   1.0f);
    EXPECT_EQ(e.top,    2.0f);
    EXPECT_EQ(e.right,  9.0f);
    EXPECT_EQ(e.bottom, 10.0f);
}

TEST(FRectTest, EncapsulatePoint)
{
    FRect r(1.0f, 1.0f, 5.0f, 5.0f);
    FRect e = r.Encapsulate(FVec2{ 8.0f, 0.0f });
    EXPECT_EQ(e.left,   1.0f);
    EXPECT_EQ(e.top,    0.0f);
    EXPECT_EQ(e.right,  8.0f);
    EXPECT_EQ(e.bottom, 5.0f);
}

TEST(FRectTest, EncapsulateRect)
{
    FRect a(0.0f, 0.0f, 4.0f, 4.0f);
    FRect b(2.0f, 2.0f, 8.0f, 8.0f);
    FRect e = a.Encapsulate(b);
    EXPECT_EQ(e, FRect(0.0f, 0.0f, 8.0f, 8.0f));
}

TEST(FRectTest, Union)
{
    FRect a(0.0f, 0.0f, 4.0f, 4.0f);
    FRect b(2.0f, 2.0f, 8.0f, 8.0f);
    FRect u = FRect::Union(a, b);
    EXPECT_EQ(u, FRect(0.0f, 0.0f, 8.0f, 8.0f));
}

TEST(FRectTest, UnionWithEmpty)
{
    FRect a(1.0f, 1.0f, 5.0f, 5.0f);
    FRect empty;
    EXPECT_EQ(FRect::Union(a, empty), a);
    EXPECT_EQ(FRect::Union(empty, a), a);
}

TEST(FRectTest, Intersection)
{
    FRect a(0.0f, 0.0f, 6.0f, 6.0f);
    FRect b(3.0f, 3.0f, 9.0f, 9.0f);
    FRect i = FRect::Intersection(a, b);
    EXPECT_EQ(i, FRect(3.0f, 3.0f, 6.0f, 6.0f));
}

TEST(FRectTest, IntersectionNoOverlap)
{
    FRect a(0.0f, 0.0f, 3.0f, 3.0f);
    FRect b(5.0f, 5.0f, 9.0f, 9.0f);
    EXPECT_TRUE(FRect::Intersection(a, b).IsEmpty());
}

TEST(FRectTest, Equality)
{
    EXPECT_EQ(FRect(1.0f, 2.0f, 3.0f, 4.0f), FRect(1.0f, 2.0f, 3.0f, 4.0f));
    EXPECT_NE(FRect(1.0f, 2.0f, 3.0f, 4.0f), FRect(1.0f, 2.0f, 3.0f, 5.0f));
}

#pragma endregion FRect

#pragma region FColor

TEST(FColorTest, DefaultConstructor)
{
    FColor c;
    EXPECT_EQ(c.r, 0.0f);
    EXPECT_EQ(c.g, 0.0f);
    EXPECT_EQ(c.b, 0.0f);
    EXPECT_EQ(c.a, 0.0f);
}

TEST(FColorTest, RGBAConstructor)
{
    FColor c(0.1f, 0.2f, 0.3f, 0.4f);
    EXPECT_FLOAT_EQ(c.r, 0.1f);
    EXPECT_FLOAT_EQ(c.g, 0.2f);
    EXPECT_FLOAT_EQ(c.b, 0.3f);
    EXPECT_FLOAT_EQ(c.a, 0.4f);
}

TEST(FColorTest, DefaultAlphaIsOne)
{
    FColor c(1.0f, 0.0f, 0.0f);
    EXPECT_FLOAT_EQ(c.a, 1.0f);
}

TEST(FColorTest, MemoryLayoutIsABGR)
{
    // Verify in-memory order is [a][b][g][r]
    FColor c(1.0f, 0.0f, 0.0f, 1.0f); // red, full alpha
    EXPECT_FLOAT_EQ(c.abgr[0], 1.0f); // a
    EXPECT_FLOAT_EQ(c.abgr[1], 0.0f); // b
    EXPECT_FLOAT_EQ(c.abgr[2], 0.0f); // g
    EXPECT_FLOAT_EQ(c.abgr[3], 1.0f); // r
}

TEST(FColorTest, IndexOperatorIsRGBAOrdered)
{
    FColor c(0.1f, 0.2f, 0.3f, 0.4f);
    EXPECT_FLOAT_EQ(c[0], 0.1f); // r
    EXPECT_FLOAT_EQ(c[1], 0.2f); // g
    EXPECT_FLOAT_EQ(c[2], 0.3f); // b
    EXPECT_FLOAT_EQ(c[3], 0.4f); // a
}

TEST(FColorTest, IndexOutOfBounds)
{
    FColor c;
    EXPECT_THROW(c[4], FException);
}

TEST(FColorTest, RGBA8)
{
    FColor c = FColor::RGBA8(255, 128, 0, 255);
    EXPECT_FLOAT_EQ(c.r, 1.0f);
    EXPECT_NEAR(c.g, 128.0f / 255.0f, 1e-5f);
    EXPECT_FLOAT_EQ(c.b, 0.0f);
    EXPECT_FLOAT_EQ(c.a, 1.0f);
}

TEST(FColorTest, RGBHex)
{
    FColor c = FColor::RGBHex(0xFF8800);
    EXPECT_FLOAT_EQ(c.r, 1.0f);
    EXPECT_NEAR(c.g, 0x88 / 255.0f, 1e-5f);
    EXPECT_FLOAT_EQ(c.b, 0.0f);
    EXPECT_FLOAT_EQ(c.a, 1.0f);
}

TEST(FColorTest, RGBAHex)
{
    FColor c = FColor::RGBAHex(0xFF8800FF);
    EXPECT_FLOAT_EQ(c.r, 1.0f);
    EXPECT_NEAR(c.g, 0x88 / 255.0f, 1e-5f);
    EXPECT_FLOAT_EQ(c.b, 0.0f);
    EXPECT_FLOAT_EQ(c.a, 1.0f);
}

TEST(FColorTest, ToU32RoundTrip)
{
    FColor  original = FColor::RGBA8(255, 128, 64, 200);
    uint32_t packed  = original.ToU32();

    EXPECT_EQ((packed & 0xFF),         255u); // R
    EXPECT_EQ(((packed >> 8)  & 0xFF), 128u); // G
    EXPECT_EQ(((packed >> 16) & 0xFF),  64u); // B
    EXPECT_EQ(((packed >> 24) & 0xFF), 200u); // A
}

TEST(FColorTest, WithAlpha)
{
    FColor c = FColors::Red.WithAlpha(0.5f);
    EXPECT_FLOAT_EQ(c.r, 1.0f);
    EXPECT_FLOAT_EQ(c.a, 0.5f);
}

TEST(FColorTest, MultiplyByScalar)
{
    FColor c(1.0f, 0.5f, 0.25f, 1.0f);
    FColor result = c * 0.5f;
    EXPECT_FLOAT_EQ(result.r, 0.5f);
    EXPECT_FLOAT_EQ(result.g, 0.25f);
    EXPECT_FLOAT_EQ(result.b, 0.125f);
    EXPECT_FLOAT_EQ(result.a, 0.5f);
}

TEST(FColorTest, Equality)
{
    EXPECT_EQ(FColors::Red, FColor(1.0f, 0.0f, 0.0f, 1.0f));
    EXPECT_NE(FColors::Red, FColors::Blue);
}

TEST(FColorTest, Lerp)
{
    FColor result = FColor::Lerp(FColors::Black, FColors::White, 0.5f);
    EXPECT_FLOAT_EQ(result.r, 0.5f);
    EXPECT_FLOAT_EQ(result.g, 0.5f);
    EXPECT_FLOAT_EQ(result.b, 0.5f);
    EXPECT_FLOAT_EQ(result.a, 1.0f);
}

TEST(FColorTest, HSV)
{
    // Pure red in HSV is (0, 1, 1)
    FColor c = FColor::HSV(0.0f, 1.0f, 1.0f);
    EXPECT_NEAR(c.r, 1.0f, 1e-5f);
    EXPECT_NEAR(c.g, 0.0f, 1e-5f);
    EXPECT_NEAR(c.b, 0.0f, 1e-5f);
}

TEST(FColorTest, PredefinedColors)
{
    EXPECT_EQ(FColors::White, FColor(1.0f, 1.0f, 1.0f, 1.0f));
    EXPECT_EQ(FColors::Black, FColor(0.0f, 0.0f, 0.0f, 1.0f));
    EXPECT_EQ(FColors::Clear, FColor(0.0f, 0.0f, 0.0f, 0.0f));
}

#pragma endregion FColor

#pragma region FStableDynamicArray

TEST(FStableDynamicArrayTest, DefaultConstructor)
{
    TStableGrowthArray<int> arr;
    EXPECT_TRUE(arr.IsEmpty());
    EXPECT_EQ(arr.Size(), 0);
    EXPECT_EQ(arr.Capacity(), 0);
    EXPECT_EQ(arr.Data(), nullptr);
}

TEST(FStableDynamicArrayTest, InsertAndCount)
{
    TStableGrowthArray<int> arr;
    arr.Insert(1);
    arr.Insert(2);
    arr.Insert(3);
    EXPECT_EQ(arr.Size(), 3);
    EXPECT_FALSE(arr.IsEmpty());
    EXPECT_EQ(arr[0], 1);
    EXPECT_EQ(arr[1], 2);
    EXPECT_EQ(arr[2], 3);
}

TEST(FStableDynamicArrayTest, GrowthIncrement)
{
    TStableGrowthArray<int, 4> arr;
    arr.Insert(1);
    arr.Insert(2);
    arr.Insert(3);
    arr.Insert(4);
    EXPECT_EQ(arr.Capacity(), 4);
    // Inserting beyond capacity triggers Grow()
    arr.Insert(5);
    EXPECT_GE(arr.Capacity(), 5);
    EXPECT_EQ(arr.Size(), 5);
    EXPECT_EQ(arr[4], 5);
}

TEST(FStableDynamicArrayTest, FirstAndLast)
{
    TStableGrowthArray<int> arr;
    arr.Insert(10);
    arr.Insert(20);
    arr.Insert(30);
    EXPECT_EQ(arr.First(), 10);
    EXPECT_EQ(arr.Last(), 30);
}

TEST(FStableDynamicArrayTest, Clear)
{
    TStableGrowthArray<int> arr;
    arr.Insert(1);
    arr.Insert(2);
    arr.Clear();
    EXPECT_EQ(arr.Size(), 0);
    EXPECT_TRUE(arr.IsEmpty());
    // Capacity is retained
    EXPECT_GT(arr.Capacity(), 0);
}

TEST(FStableDynamicArrayTest, RemoveAt)
{
    TStableGrowthArray<int> arr;
    arr.Insert(1);
    arr.Insert(2);
    arr.Insert(3);
    arr.RemoveAt(1);
    EXPECT_EQ(arr.Size(), 2);
    EXPECT_EQ(arr[0], 1);
    EXPECT_EQ(arr[1], 3);
}

TEST(FStableDynamicArrayTest, RemoveAtFirst)
{
    TStableGrowthArray<int> arr;
    arr.Insert(10);
    arr.Insert(20);
    arr.Insert(30);
    arr.RemoveAt(0);
    EXPECT_EQ(arr.Size(), 2);
    EXPECT_EQ(arr[0], 20);
    EXPECT_EQ(arr[1], 30);
}

TEST(FStableDynamicArrayTest, RemoveAtOutOfBounds)
{
    TStableGrowthArray<int> arr;
    arr.Insert(1);
    arr.RemoveAt(5); // should not crash, no-op
    EXPECT_EQ(arr.Size(), 1);
}

TEST(FStableDynamicArrayTest, RemoveLast)
{
    TStableGrowthArray<int> arr;
    arr.Insert(1);
    arr.Insert(2);
    arr.Insert(3);
    arr.RemoveLast();
    EXPECT_EQ(arr.Size(), 2);
    EXPECT_EQ(arr.Last(), 2);
}

TEST(FStableDynamicArrayTest, InsertRange)
{
    TStableGrowthArray<int> arr;
    arr.Insert(3, 42);
    EXPECT_EQ(arr.Size(), 3);
    EXPECT_EQ(arr[0], 42);
    EXPECT_EQ(arr[1], 42);
    EXPECT_EQ(arr[2], 42);
}

TEST(FStableDynamicArrayTest, InsertMultipleValues)
{
    TStableGrowthArray<int> arr;
    int values[] = { 5, 10, 15 };
    arr.InsertRange(values, 3);
    EXPECT_EQ(arr.Size(), 3);
    EXPECT_EQ(arr[0], 5);
    EXPECT_EQ(arr[1], 10);
    EXPECT_EQ(arr[2], 15);
}

TEST(FStableDynamicArrayTest, ByteSize)
{
    TStableGrowthArray<int> arr;
    arr.Insert(1);
    arr.Insert(2);
    EXPECT_EQ(arr.ByteSize(), 2 * sizeof(int));
}

TEST(FStableDynamicArrayTest, CopyConstructor)
{
    TStableGrowthArray<int> a;
    a.Insert(1);
    a.Insert(2);
    a.Insert(3);

    TStableGrowthArray<int> b(a);
    EXPECT_EQ(b.Size(), 3);
    EXPECT_EQ(b[0], 1);
    EXPECT_EQ(b[1], 2);
    EXPECT_EQ(b[2], 3);

    // Ensure deep copy — modifying b doesn't affect a
    b.RemoveAt(0);
    EXPECT_EQ(a.Size(), 3);
}

TEST(FStableDynamicArrayTest, CopyAssignment)
{
    TStableGrowthArray<int> a;
    a.Insert(10);
    a.Insert(20);

    TStableGrowthArray<int> b;
    b.Insert(99);
    b = a;

    EXPECT_EQ(b.Size(), 2);
    EXPECT_EQ(b[0], 10);
    EXPECT_EQ(b[1], 20);
    EXPECT_EQ(a.Size(), 2); // a unchanged
}

TEST(FStableDynamicArrayTest, MoveConstructor)
{
    TStableGrowthArray<int> a;
    a.Insert(1);
    a.Insert(2);

    TStableGrowthArray<int> b(std::move(a));
    EXPECT_EQ(b.Size(), 2);
    EXPECT_EQ(b[0], 1);
    EXPECT_TRUE(a.IsEmpty());
    EXPECT_EQ(a.Data(), nullptr);
}

TEST(FStableDynamicArrayTest, MoveAssignment)
{
    TStableGrowthArray<int> a;
    a.Insert(1);
    a.Insert(2);

    TStableGrowthArray<int> b;
    b = std::move(a);
    EXPECT_EQ(b.Size(), 2);
    EXPECT_TRUE(a.IsEmpty());
    EXPECT_EQ(a.Data(), nullptr);
}

TEST(FStableDynamicArrayTest, SelfCopyAssignment)
{
    TStableGrowthArray<int> a;
    a.Insert(1);
    a = a;
    EXPECT_EQ(a.Size(), 1);
    EXPECT_EQ(a[0], 1);
}

TEST(FStableDynamicArrayTest, SelfMoveAssignment)
{
    TStableGrowthArray<int> a;
    a.Insert(1);
    a = std::move(a);
    EXPECT_EQ(a.Size(), 1);
}

TEST(FStableDynamicArrayTest, RangeBasedFor)
{
    TStableGrowthArray<int> arr;
    arr.Insert(10);
    arr.Insert(20);
    arr.Insert(30);

    int sum = 0;
    for (int v : arr)
        sum += v;
    EXPECT_EQ(sum, 60);
}

TEST(FStableDynamicArrayTest, Free)
{
    TStableGrowthArray<int> arr;
    arr.Insert(1);
    arr.Insert(2);
    arr.Free();
    EXPECT_TRUE(arr.IsEmpty());
    EXPECT_EQ(arr.Size(), 0);
    EXPECT_EQ(arr.Capacity(), 0);
    EXPECT_EQ(arr.Data(), nullptr);
}

TEST(FStableDynamicArrayTest, InsertAfterFree)
{
    TStableGrowthArray<int> arr;
    arr.Insert(1);
    arr.Free();
    arr.Insert(2);
    EXPECT_EQ(arr.Size(), 1);
    EXPECT_EQ(arr[0], 2);
}

#pragma endregion FStableDynamicArray

#pragma region FStringView

TEST(FStringViewTest, DefaultConstructor)
{
    FStringView sv;
    EXPECT_EQ(sv.ByteLength(), 0);
    EXPECT_TRUE(sv.IsEmpty());
    EXPECT_EQ(sv.Data()[0], '\0');
}

TEST(FStringViewTest, ConstructFromCStr)
{
    FStringView sv("Hello");
    EXPECT_EQ(sv.ByteLength(), 5);
    EXPECT_FALSE(sv.IsEmpty());
    EXPECT_EQ(sv[0], 'H');
    EXPECT_EQ(sv[4], 'o');
}

TEST(FStringViewTest, ConstructFromNullCStr)
{
    FStringView sv(nullptr);
    EXPECT_TRUE(sv.IsEmpty());
    EXPECT_EQ(sv.ByteLength(), 0);
}

TEST(FStringViewTest, ConstructFromPtrAndLength)
{
    const char* buf = "HelloWorld";
    FStringView sv(buf, 5);
    EXPECT_EQ(sv.ByteLength(), 5);
    EXPECT_EQ(sv[0], 'H');
    EXPECT_EQ(sv[4], 'o');
}

TEST(FStringViewTest, ConstructFromStdStringView)
{
    std::string_view stdSv = "Hello";
    FStringView sv(stdSv);
    EXPECT_EQ(sv.ByteLength(), 5);
    EXPECT_EQ(sv[0], 'H');
}

TEST(FStringViewTest, ConstructFromFString)
{
    FString str("Hello");
    FStringView sv(str);
    EXPECT_EQ(sv.ByteLength(), 5);
    EXPECT_EQ(sv[0], 'H');
}

TEST(FStringViewTest, SizeAndLength)
{
    FStringView sv("abc");
    EXPECT_EQ(sv.Size(),   3);
    EXPECT_EQ(sv.Length(), 3);
}

TEST(FStringViewTest, IndexOperatorValid)
{
    FStringView sv("Hello");
    EXPECT_EQ(sv[0], 'H');
    EXPECT_EQ(sv[4], 'o');
}

TEST(FStringViewTest, IndexOperatorOutOfBounds)
{
    FStringView sv("Hello");
    EXPECT_THROW(sv[5], FException);
}

TEST(FStringViewTest, View)
{
    FStringView sv("Hello");
    std::string_view stdSv = sv.View();
    EXPECT_EQ(stdSv, "Hello");
    EXPECT_EQ(stdSv.size(), 5);
}

TEST(FStringViewTest, ToString)
{
    FStringView sv("Hello");
    FString str = sv.ToString();
    EXPECT_EQ(str, "Hello");
    EXPECT_EQ(str.ByteLength(), 5);
}

TEST(FStringViewTest, ToStdString)
{
    FStringView sv("Hello");
    std::string s = sv.ToStdString();
    EXPECT_EQ(s, "Hello");
}

TEST(FStringViewTest, UTF8ASCIICodepoints)
{
    FStringView sv("Hello");
    int count = 0;
    for (char32_t cp : sv.Codepoints())
    {
        (void)cp;
        count++;
    }
    EXPECT_EQ(count, 5);
}

// "café" — 4 codepoints, 5 bytes
TEST(FStringViewTest, UTF8MultiByteCodepoints)
{
    FStringView sv("café");
    EXPECT_EQ(sv.ByteLength(), 5);
    EXPECT_EQ(std::ranges::distance(sv.Codepoints()), 4);
}

// "こんにちは" — 5 codepoints, 15 bytes
TEST(FStringViewTest, UTF8JapaneseCodepoints)
{
    FStringView sv("こんにちは");
    EXPECT_EQ(sv.ByteLength(), 15);
    EXPECT_EQ(std::ranges::distance(sv.Codepoints()), 5);
}

TEST(FStringViewTest, SubstrNormal)
{
    FStringView sv("Hello World");
    FStringView sub = sv.Substr(6, 5);
    EXPECT_EQ(sub.ByteLength(), 5);
    EXPECT_EQ(sub[0], 'W');
    EXPECT_EQ(sub[4], 'd');
}

TEST(FStringViewTest, SubstrNposLength)
{
    FStringView sv("Hello World");
    FStringView sub = sv.Substr(6);
    EXPECT_EQ(sub.ByteLength(), 5);
    EXPECT_EQ(sub[0], 'W');
}

TEST(FStringViewTest, SubstrOffsetAtEnd)
{
    FStringView sv("Hello");
    FStringView sub = sv.Substr(5);
    EXPECT_TRUE(sub.IsEmpty());
    EXPECT_EQ(sub.ByteLength(), 0);
}

TEST(FStringViewTest, SubstrOffsetBeyondEnd)
{
    FStringView sv("Hello");
    FStringView sub = sv.Substr(100);
    EXPECT_TRUE(sub.IsEmpty());
}

TEST(FStringViewTest, SubstrClampedLength)
{
    FStringView sv("Hello");
    FStringView sub = sv.Substr(3, 100);
    EXPECT_EQ(sub.ByteLength(), 2);
    EXPECT_EQ(sub[0], 'l');
    EXPECT_EQ(sub[1], 'o');
}

TEST(FStringViewTest, TrimLeftRemovesLeadingWhitespace)
{
    FStringView sv("   Hello");
    FStringView trimmed = sv.TrimLeft();
    EXPECT_EQ(trimmed.ByteLength(), 5);
    EXPECT_EQ(trimmed[0], 'H');
}

TEST(FStringViewTest, TrimRightRemovesTrailingWhitespace)
{
    FStringView sv("Hello   ");
    FStringView trimmed = sv.TrimRight();
    EXPECT_EQ(trimmed.ByteLength(), 5);
    EXPECT_EQ(trimmed[4], 'o');
}

TEST(FStringViewTest, TrimBothSides)
{
    FStringView sv("  Hello  ");
    FStringView trimmed = sv.Trim();
    EXPECT_EQ(trimmed.ByteLength(), 5);
    EXPECT_EQ(trimmed[0], 'H');
    EXPECT_EQ(trimmed[4], 'o');
}

TEST(FStringViewTest, TrimNoWhitespace)
{
    FStringView sv("Hello");
    FStringView trimmed = sv.Trim();
    EXPECT_EQ(trimmed.ByteLength(), 5);
}

TEST(FStringViewTest, TrimAllWhitespace)
{
    FStringView sv("   \t\n  ");
    FStringView trimmed = sv.Trim();
    EXPECT_TRUE(trimmed.IsEmpty());
}

TEST(FStringViewTest, StartsWithTrue)
{
    FStringView sv("Hello World");
    EXPECT_TRUE(sv.StartsWith("Hello"));
}

TEST(FStringViewTest, StartsWithFalse)
{
    FStringView sv("Hello World");
    EXPECT_FALSE(sv.StartsWith("World"));
}

TEST(FStringViewTest, StartsWithEmpty)
{
    FStringView sv("Hello");
    EXPECT_TRUE(sv.StartsWith(""));
}

TEST(FStringViewTest, StartsWithLongerThanSelf)
{
    FStringView sv("Hi");
    EXPECT_FALSE(sv.StartsWith("Hello"));
}

TEST(FStringViewTest, EndsWithTrue)
{
    FStringView sv("Hello World");
    EXPECT_TRUE(sv.EndsWith("World"));
}

TEST(FStringViewTest, EndsWithFalse)
{
    FStringView sv("Hello World");
    EXPECT_FALSE(sv.EndsWith("Hello"));
}

TEST(FStringViewTest, EndsWithEmpty)
{
    FStringView sv("Hello");
    EXPECT_TRUE(sv.EndsWith(""));
}

TEST(FStringViewTest, EndsWithLongerThanSelf)
{
    FStringView sv("Hi");
    EXPECT_FALSE(sv.EndsWith("Hello World"));
}

TEST(FStringViewTest, EqualityWithFStringView)
{
    FStringView a("Hello");
    FStringView b("Hello");
    FStringView c("World");
    EXPECT_TRUE(a == b);
    EXPECT_FALSE(a == c);
}

TEST(FStringViewTest, EqualityWithFString)
{
    FStringView sv("Hello");
    FString str("Hello");
    FString other("World");
    EXPECT_TRUE(sv == str);
    EXPECT_FALSE(sv == other);
}

TEST(FStringViewTest, EqualityWithCStr)
{
    FStringView sv("Hello");
    EXPECT_TRUE(sv == "Hello");
    EXPECT_FALSE(sv == "World");
}

TEST(FStringViewTest, EqualityWithNullCStr)
{
    FStringView sv;
    EXPECT_TRUE(sv == nullptr);

    FStringView nonEmpty("Hi");
    EXPECT_FALSE(nonEmpty == nullptr);
}

TEST(FStringViewTest, EqualityWithStdStringView)
{
    FStringView sv("Hello");
    EXPECT_TRUE(sv == std::string_view("Hello"));
    EXPECT_FALSE(sv == std::string_view("World"));
}

TEST(FStringViewTest, InequalityOperators)
{
    FStringView a("Hello");
    FStringView b("World");
    EXPECT_TRUE(a != b);
    EXPECT_FALSE(a != FStringView("Hello"));
}

TEST(FStringViewTest, GetHashConsistency)
{
    FStringView a("Hello");
    FStringView b("Hello");
    FStringView c("World");
    EXPECT_EQ(a.GetHash(), b.GetHash());
    EXPECT_NE(a.GetHash(), c.GetHash());
}

TEST(FStringViewTest, GetHashEmptyView)
{
    FStringView a;
    FStringView b;
    EXPECT_EQ(a.GetHash(), b.GetHash());
}

#pragma endregion FStringView

// ----------------------------------------------------------------
// FObject ownership
// ----------------------------------------------------------------

class FOwnershipTest : public FObject
{
    FUSION_CLASS(FOwnershipTest, FObject)
public:
    int attachCount = 0;
    int detachCount = 0;

protected:
    void OnAttachToOuter() override { attachCount++; }
    void OnDetachFromOuter() override { detachCount++; }
};

TEST(FObjectOwnershipTest, AttachMovesFromPreviousOuter)
{
    Ref<FOwnershipTest> a = NewObject<FOwnershipTest>(nullptr);
    Ref<FOwnershipTest> b = NewObject<FOwnershipTest>(nullptr);
    Ref<FOwnershipTest> child = NewObject<FOwnershipTest>(a.Get());

    b->AttachSubobject(child);

    EXPECT_EQ(a->GetSubobjectCount(), 0u);
    EXPECT_EQ(b->GetSubobjectCount(), 1u);
    EXPECT_TRUE(child->GetOuter().Get() == b.Get());
    EXPECT_EQ(child->attachCount, 2);
    EXPECT_EQ(child->detachCount, 1);
}

TEST(FObjectOwnershipTest, DetachAfterMoveFreesObject)
{
    Ref<FOwnershipTest> a = NewObject<FOwnershipTest>(nullptr);
    Ref<FOwnershipTest> b = NewObject<FOwnershipTest>(nullptr);
    Ref<FOwnershipTest> child = NewObject<FOwnershipTest>(a.Get());
    WeakRef<FOwnershipTest> weak = child;

    b->AttachSubobject(child);
    b->DetachSubobject(child);
    EXPECT_TRUE(child->GetOuter().Get() == nullptr);

    child = nullptr;
    EXPECT_TRUE(weak.Lock().Get() == nullptr);
}

TEST(FObjectOwnershipTest, AttachTwiceToSameOuterDoesNothing)
{
    Ref<FOwnershipTest> a = NewObject<FOwnershipTest>(nullptr);
    Ref<FOwnershipTest> child = NewObject<FOwnershipTest>(a.Get());

    a->AttachSubobject(child);

    EXPECT_EQ(a->GetSubobjectCount(), 1u);
    EXPECT_EQ(child->attachCount, 1);
    EXPECT_EQ(child->detachCount, 0);
}

#pragma region TLazyOptional

static_assert(sizeof(TLazyOptional<FString>) == sizeof(void*));
static_assert(!std::is_copy_constructible_v<TLazyOptional<int>> && !std::is_copy_assignable_v<TLazyOptional<int>>);
static_assert(std::is_same_v<decltype(*std::declval<const TLazyOptional<int>&>()), const int&>);

TEST(TLazyOptionalTest, StartsEmpty)
{
    TLazyOptional<int> optional;
    EXPECT_FALSE(optional.HasValue());
    EXPECT_FALSE(optional);
}

TEST(TLazyOptionalTest, HoldsTheAssignedValue)
{
    TLazyOptional<FString> optional;
    const FString text = "Hello";

    optional = text;
    ASSERT_TRUE(optional.HasValue());
    EXPECT_EQ(*optional, text);
    EXPECT_EQ(optional.Get(), text);
    EXPECT_EQ(optional->ByteLength(), 5);
}

TEST(TLazyOptionalTest, ADefaultValueIsStillAValue)
{
    TLazyOptional<int> optional;
    optional = 0;
    ASSERT_TRUE(optional.HasValue());
    EXPECT_EQ(*optional, 0);
}

TEST(TLazyOptionalTest, AssigningAgainReusesTheAllocation)
{
    TLazyOptional<int> optional;
    optional = 1;
    const int* address = &*optional;

    optional = 2;
    EXPECT_EQ(*optional, 2);
    EXPECT_EQ(&*optional, address);

    optional = *optional;
    EXPECT_EQ(*optional, 2);
}

TEST(TLazyOptionalTest, ResetDestroysTheValue)
{
    std::shared_ptr<int> shared = std::make_shared<int>(1);
    TLazyOptional<std::shared_ptr<int>> optional;
    optional = shared;
    EXPECT_EQ(shared.use_count(), 2);

    optional.Reset();
    EXPECT_FALSE(optional.HasValue());
    EXPECT_EQ(shared.use_count(), 1);

    optional = shared;
    EXPECT_TRUE(optional.HasValue());
}

TEST(TLazyOptionalTest, MovingEmptiesTheSource)
{
    TLazyOptional<int> a;
    a = 5;

    TLazyOptional<int> b = std::move(a);
    EXPECT_FALSE(a.HasValue());
    EXPECT_EQ(*b, 5);

    a = std::move(b);
    EXPECT_FALSE(b.HasValue());
    EXPECT_EQ(*a, 5);
}

TEST(TLazyOptionalTest, HoldsMoveOnlyValues)
{
    TLazyOptional<std::unique_ptr<int>> optional;
    optional = std::make_unique<int>(7);
    EXPECT_EQ(**optional, 7);
}

TEST(TLazyOptionalTest, AccessWhileEmptyAsserts)
{
    TLazyOptional<int> optional;
    EXPECT_THROW(optional.Get(), FNullPointerException);
    EXPECT_THROW(*optional, FNullPointerException);
}

#pragma endregion TLazyOptional
