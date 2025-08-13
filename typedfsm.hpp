#include <variant>
#include <iostream>
#include <string>
#include <utility>      // std::in_place_index
#include <type_traits>  // std::decay_t
#include <concepts>     // C++20 concepts
​
// C++20 Concepts 정의
template <typename T>
concept StateType = requires(T t) {
    { t.enter() } -> std::same_as<void>;
};
​
template <typename T>
concept EventType = std::default_initializable<T> && requires(T t) {
    { t.process() } -> std::same_as<void>;
};
​
// 상태 타입 정의 (StateType concept 준수, enter()를 const로)
struct Idle { void enter() const { std::cout << "Entered Idle state\n"; } };
struct Selecting { void enter() const { std::cout << "Entered Selecting state\n"; } };
struct Dispensing { void enter() const { std::cout << "Entered Dispensing state\n"; } };
​
// 이벤트 타입 정의 (EventType concept 준수, process() 추가)
struct InsertCoin {
    int amount;
    void process() const { std::cout << "Processing InsertCoin with amount: " << amount << "\n"; }
};
struct SelectItem {
    std::string item;
    void process() const { std::cout << "Processing SelectItem: " << item << "\n"; }
};
struct Dispense {
    void process() const { std::cout << "Processing Dispense event\n"; }
};
​
// Variadic templates를 위한 래퍼 구조체 (concepts 적용)
template <typename... StateTypes>
    requires (StateType<StateTypes> && ...)
struct States {
    using Variant = std::variant<StateTypes...>;
};
​
template <typename... EventTypes>
    requires (EventType<EventTypes> && ...)
struct Events {
    using Variant = std::variant<EventTypes...>;
};
​
// Partial specialization 기반 패턴 매칭 모듈 (상태 전이 테이블, concepts 적용)
template <typename CurrentState, typename Event>
    requires StateType<CurrentState> && EventType<Event>
struct Transition {
    using NextState = CurrentState;  // 기본: 상태 변경 없음
    static void action() { std::cout << "Unsupported transition\n"; }
};
​
// Partial specialization 예시
template <>
struct Transition<Idle, InsertCoin> {
    using NextState = Selecting;
    static void action() { std::cout << "Coin inserted, selecting item\n"; }
};
​
template <>
struct Transition<Selecting, SelectItem> {
    using NextState = Dispensing;
    static void action() { std::cout << "Item selected, dispensing\n"; }
};
​
template <>
struct Transition<Dispensing, Dispense> {
    using NextState = Idle;
    static void action() { std::cout << "Item dispensed, back to idle\n"; }
};
​
// Overload 헬퍼 (lambda 패턴 매칭을 위해)
template <typename... Lambdas>
struct Overload : Lambdas... { using Lambdas::operator()...; };
template <typename... Lambdas> Overload(Lambdas...) -> Overload<Lambdas...>;
​
// FSM 클래스 (Monad 제거, dispatch만 유지)
template <typename StatePack, typename EventPack>
class FSM {
private:
    typename StatePack::Variant currentState{std::in_place_index<0>};  // 초기 상태: 첫 번째 상태 (Idle)
​
public:
    void dispatch(const typename EventPack::Variant& event) {
        std::visit(Overload{
            [](const auto& evt) { evt.process(); }  // 이벤트 process() 호출
        }, event);
        
        currentState = std::visit(Overload{
            [](const auto& state, const auto& evt) -> typename StatePack::Variant {
                using Current = std::decay_t<decltype(state)>;
                using Evt = std::decay_t<decltype(evt)>;
                
                // Partial specialization 기반 전이 적용
                Transition<Current, Evt>::action();
                using Next = typename Transition<Current, Evt>::NextState;
                
                Next nextState;
                nextState.enter();
                return nextState;
            }
        }, currentState, event);
    }
};
​