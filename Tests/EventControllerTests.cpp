#include <gtest/gtest.h>
#include "../EventController.h"
#include <chrono>
#include <thread>
#include <future>

// Test event types
struct TestEvent {
    int value;
    std::string message;
};

struct AnotherEvent {
    float data;
    bool flag;
};

// Test fixture for EventController tests
class EventControllerTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Reset any static state if needed
    }

    void TearDown() override {
        // Clean up after each test
    }

    EventController eventController;
};

// Helper function to run a test with timeout
template<typename Func>
bool runWithTimeout(Func func, std::chrono::seconds timeout) {
    auto future = std::async(std::launch::async, func);
    if (future.wait_for(timeout) == std::future_status::timeout) {
        return false; // Timeout
    }
    future.get(); // Get the result or exception
    return true; // Completed successfully
}

// Test subscribing to and receiving an event
TEST_F(EventControllerTest, SubscribeAndEmit) {
    auto testFunc = [this]() {
        bool callbackCalled = false;
        TestEvent receivedEvent;
        
        auto callback = [&](const TestEvent& event) {
            callbackCalled = true;
            receivedEvent = event;
        };
        
        eventController.Subscribe<TestEvent>(callback);
        
        TestEvent testEvent{42, "Hello World"};
        eventController.Emit(testEvent);
        
        EXPECT_TRUE(callbackCalled);
        EXPECT_EQ(receivedEvent.value, 42);
        EXPECT_EQ(receivedEvent.message, "Hello World");
    };
    
    ASSERT_TRUE(runWithTimeout(testFunc, std::chrono::seconds(5))) << "Test timed out";
}

// Test that Unsubscribed callbacks don't receive events
TEST_F(EventControllerTest, Unsubscribe) {
    auto testFunc = [this]() {
        int callbackCallCount = 0;
        
        auto callback = [&](const TestEvent&) {
            callbackCallCount++;
        };
        
        auto id = eventController.Subscribe<TestEvent>(callback);
        eventController.Unsubscribe<TestEvent>(id);
        
        TestEvent testEvent{1, "Test"};
        eventController.Emit(testEvent);
        
        EXPECT_EQ(callbackCallCount, 0);
    };
    
    ASSERT_TRUE(runWithTimeout(testFunc, std::chrono::seconds(5))) << "Test timed out";
}

// Test multiple Subscribers for the same event
TEST_F(EventControllerTest, MultipleSubscribers) {
    auto testFunc = [this]() {
        int firstCallbackCount = 0;
        int secondCallbackCount = 0;
        
        auto firstCallback = [&](const TestEvent&) {
            firstCallbackCount++;
        };
        
        auto secondCallback = [&](const TestEvent&) {
            secondCallbackCount++;
        };
        
        eventController.Subscribe<TestEvent>(firstCallback);
        eventController.Subscribe<TestEvent>(secondCallback);
        
        TestEvent testEvent{1, "Test"};
        eventController.Emit(testEvent);
        
        EXPECT_EQ(firstCallbackCount, 1);
        EXPECT_EQ(secondCallbackCount, 1);
    };
    
    ASSERT_TRUE(runWithTimeout(testFunc, std::chrono::seconds(5))) << "Test timed out";
}

// Test that events don't interfere with each other
TEST_F(EventControllerTest, DifferentEventsDontInterfere) {
    auto testFunc = [this]() {
        int testEventCount = 0;
        int anotherEventCount = 0;
        
        auto testEventCallback = [&](const TestEvent&) {
            testEventCount++;
        };
        
        auto anotherEventCallback = [&](const AnotherEvent&) {
            anotherEventCount++;
        };
        
        eventController.Subscribe<TestEvent>(testEventCallback);
        eventController.Subscribe<AnotherEvent>(anotherEventCallback);
        
        TestEvent testEvent{1, "Test"};
        AnotherEvent anotherEvent{3.14f, true};
        
        // Emit TestEvent - only testEventCallback should be called
        eventController.Emit(testEvent);
        EXPECT_EQ(testEventCount, 1);
        EXPECT_EQ(anotherEventCount, 0);
        
        // Emit AnotherEvent - only anotherEventCallback should be called
        eventController.Emit(anotherEvent);
        EXPECT_EQ(testEventCount, 1);
        EXPECT_EQ(anotherEventCount, 1);
    };
    
    ASSERT_TRUE(runWithTimeout(testFunc, std::chrono::seconds(5))) << "Test timed out";
}

// Test unsubscribing one Subscriber doesn't affect others
TEST_F(EventControllerTest, UnsubscribeOneOfMany) {
    auto testFunc = [this]() {
        int firstCallbackCount = 0;
        int secondCallbackCount = 0;
        
        auto firstCallback = [&](const TestEvent&) {
            firstCallbackCount++;
        };
        
        auto secondCallback = [&](const TestEvent&) {
            secondCallbackCount++;
        };
        
        auto firstId = eventController.Subscribe<TestEvent>(firstCallback);
        eventController.Subscribe<TestEvent>(secondCallback);
        
        // Unsubscribe first callback
        eventController.Unsubscribe<TestEvent>(firstId);
        
        TestEvent testEvent{1, "Test"};
        eventController.Emit(testEvent);
        
        EXPECT_EQ(firstCallbackCount, 0);
        EXPECT_EQ(secondCallbackCount, 1);
    };
    
    ASSERT_TRUE(runWithTimeout(testFunc, std::chrono::seconds(5))) << "Test timed out";
}

// Test Emitting event with no Subscribers
TEST_F(EventControllerTest, EmitWithNoSubscribers) {
    auto testFunc = [this]() {
        // This should not crash or throw any exceptions
        TestEvent testEvent{1, "Test"};
        EXPECT_NO_THROW(eventController.Emit(testEvent));
    };
    
    ASSERT_TRUE(runWithTimeout(testFunc, std::chrono::seconds(5))) << "Test timed out";
}

// Test unsubscribing from event with no Subscribers
TEST_F(EventControllerTest, UnsubscribeFromNonexistent) {
    auto testFunc = [this]() {
        // This should not crash or throw any exceptions
        EXPECT_NO_THROW(eventController.Unsubscribe<TestEvent>(999));
    };
    
    ASSERT_TRUE(runWithTimeout(testFunc, std::chrono::seconds(5))) << "Test timed out";
}

// Test that callback IDs are unique
TEST_F(EventControllerTest, UniqueCallbackIDs) {
    auto testFunc = [this]() {
        auto callback1 = [](const TestEvent&) {};
        auto callback2 = [](const TestEvent&) {};
        auto callback3 = [](const TestEvent&) {};
        
        auto id1 = eventController.Subscribe<TestEvent>(callback1);
        auto id2 = eventController.Subscribe<TestEvent>(callback2);
        auto id3 = eventController.Subscribe<TestEvent>(callback3);
        
        EXPECT_NE(id1, id2);
        EXPECT_NE(id1, id3);
        EXPECT_NE(id2, id3);
    };
    
    ASSERT_TRUE(runWithTimeout(testFunc, std::chrono::seconds(5))) << "Test timed out";
}

// Test that events can be modified in callbacks and the changes don't affect other callbacks
TEST_F(EventControllerTest, EventDataIsImmutableAcrossCallbacks) {
    auto testFunc = [this]() {
        std::vector<int> receivedValues;
        
        auto callback1 = [&](const TestEvent& event) {
            receivedValues.push_back(event.value);
        };
        
        auto callback2 = [&](const TestEvent& event) {
            receivedValues.push_back(event.value + 10);  // Modify for this callback only
        };
        
        eventController.Subscribe<TestEvent>(callback1);
        eventController.Subscribe<TestEvent>(callback2);
        
        TestEvent testEvent{5, "Test"};
        eventController.Emit(testEvent);
        
        // Both callbacks should receive the original event data
        EXPECT_EQ(receivedValues.size(), 2);
        EXPECT_EQ(receivedValues[0], 5);  // First callback gets original value
        EXPECT_EQ(receivedValues[1], 15); // Second callback adds 10 to the original value
    };
    
    ASSERT_TRUE(runWithTimeout(testFunc, std::chrono::seconds(5))) << "Test timed out";
}

// Main function to run all tests
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}