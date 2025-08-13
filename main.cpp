#include "typedfsm.hpp"
int main() {
    using MyStates = States<Idle, Selecting, Dispensing>;
    using MyEvents = Events<InsertCoin, SelectItem, Dispense>;
    
    FSM<MyStates, MyEvents> fsm;
    
    fsm.dispatch(InsertCoin{10});     // Idle -> Selecting
    fsm.dispatch(SelectItem{"Soda"}); // Selecting -> Dispensing
    fsm.dispatch(Dispense{});         // Dispensing -> Idle
    
    // 지원되지 않는 이벤트 테스트
    fsm.dispatch(SelectItem{"Invalid"});  // Unsupported transition
    
    return 0;
}