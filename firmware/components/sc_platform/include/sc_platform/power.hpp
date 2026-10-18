#pragma once
#include "board.hpp"
namespace smoothie_control::platform {
struct PowerPolicy {uint64_t idle_dim_ms=0;unsigned brightness_percent=100,dim_percent=10;};
class Power {
    Board& board_;PowerPolicy policy_;bool timer_owned_=false,owned_=false,dimmed_=false,wake_reset_=false;
    uint64_t last_input_=0,wake_suppression_until_=0;
    Status brightness(unsigned);
public:
    explicit Power(Board& board):board_(board){}
    ~Power(){retain_until_detached([this]{return shutdown();});}
    Status initialize(PowerPolicy);
    // Live policy change from the settings store; same bounds as initialize. Scheduler turn only.
    Status apply(PowerPolicy);
    // Wake gestures restore visibility and are consumed, never replayed later.
    bool input(const InputEvent&);
    void tick(uint64_t);
    bool take_wake_reset(){const bool value=wake_reset_;wake_reset_=false;return value;}
    Status can_deep_sleep(bool authorized,bool services_drained)const;
    Status shutdown();
};
}
