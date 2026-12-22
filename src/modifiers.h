#pragma once
#include "jis.h"
#include <cstdint>
namespace jis {
using Time=std::uint64_t;
struct Modifiers {
    unsigned once{}, lock{}, pressed{}, delayed{};
    Time start[16]{}, wheel{};
    bool winTap{};
    void clear(unsigned mask) {
        once &= ~mask; lock &= ~mask; pressed &= ~mask; delayed &= ~mask;
    }
    void tick(Time now) {
        for(unsigned b=1;b<=8;b*=2)
            if((pressed&b) && now-start[b]>=500) {clear(b);lock|=b;}
        if(wheel && now>=wheel) {clear(delayed&once);wheel=0;}
    }
    void scroll(Time now) {wheel=now+500;delayed=once;}
    void event(Op op,unsigned b,Time now) {
        tick(now);
        winTap=false;
        if(op==Op::cancel) {clear(b);return;}
        if(op==Op::up) {
            winTap=b==8 && (pressed&8);
            pressed&=~b;
        } else if(op==Op::down && !(pressed&b)) {
            if(lock&b) clear(b);
            else if(once&b) {
                clear(b);
                if(now-start[b]<=400) lock|=b;
            } else {
                pressed|=b;
                if(b!=8) once|=b;
                start[b]=now;
            }
        }
    }
};
}
