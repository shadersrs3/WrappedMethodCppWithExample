// do whatever the fuck you want with it
#include <cstdio>
#include <tuple>
#include <cstring>

struct EventData {
    int numArguments;
    int argumentSize;
};

template<typename C, typename T, T f>
struct ClassEventDataWrapper;

template<typename C, typename ... Args, void (C::*f)(Args...)>
struct ClassEventDataWrapper<C, void (C::*)(Args...), f> {
private:
    template<int Start, int End>
    static void SetValueForArguments(std::tuple<Args...>& args, EventData *data, int offset = 0) {
        if constexpr (Start < End) {
            if (data) {
                typename std::remove_reference<decltype(std::get<Start>(args))>::type tupData;
                std::memcpy(&tupData, ((uint8_t *) data + 8) + offset, sizeof(tupData));
                std::get<Start>(args) = tupData;
                return SetValueForArguments<Start + 1, End>(args, data, offset + sizeof(tupData));
            }
        }
    }
public:
    static void WrapClassMethod(uintptr_t _this, EventData *eventData) {
        if constexpr (sizeof ... (Args) != 0) {
            std::tuple<Args...> args;
            SetValueForArguments<0, sizeof...(Args)>(args, eventData, 0);
            std::apply([_this](auto&&... args) {
                (((C *)_this)->*f)(std::forward<decltype(args)>(args)...);
            }, std::move(args));
        } else {
            (((C *)_this)->*f)();
        }
    }
};

#define WRAP_EVENT_METHOD(CLASS, METHOD) ClassEventDataWrapper<CLASS, decltype(&CLASS::METHOD), &CLASS::METHOD>::WrapClassMethod

// example
struct Test {
    void test() {
        printf("ello sir you called with no args?\n");
    }

    void test2(int x, int y) {
        printf("values x: %08x y: %08x", x, y);
    }
};

enum EventDataClassBelonging : int {
    MyStruct,
};

struct EventWrappedMethodCallStruct {
    const char *methodName;
    EventDataClassBelonging classBelonging;
    void (*WrappedMethod)(uintptr_t, EventData *);
};

EventWrappedMethodCallStruct WrappedMethods[] = {
    { "MyStruct_test_MethodWithNoArgs", MyStruct, WRAP_EVENT_METHOD(Test, test) },
    { "MyStruct_test2_MethodWithArgs", MyStruct, WRAP_EVENT_METHOD(Test, test2) }
};

template<typename T>
inline void CallEventMethod(EventWrappedMethodCallStruct *_struct, T *ptr, EventData *data) {
    printf("Calling %s\n", _struct->methodName);
    _struct->WrappedMethod((uintptr_t) ptr, data);
}

struct TwoArgs : public EventData {
    int x = 0xDEADBEEF;
    int y = 0xB000B1E5;
};

int main() {
    Test p;
    TwoArgs args;
    CallEventMethod(&WrappedMethods[0], &p, nullptr);
    CallEventMethod(&WrappedMethods[1], &p, &args);
    return 0;
}