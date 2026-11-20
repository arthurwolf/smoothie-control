#pragma once
#include "storage.hpp"
#include "executor.hpp"
#include <driver/i2s_std.h>
namespace smoothie_control::platform {
class Audio {
    Board& board_;Volume& store_;Executor& executor_;
    i2s_chan_handle_t channel_=nullptr;bool mode_ready_=false,enabled_=false;
    std::atomic<bool> busy_{false},muted_{true};std::atomic<float> volume_{0.0f};
    Status initialize();
    Status pcm(const std::shared_ptr<Operation>&,const int16_t*,size_t,unsigned,unsigned);
public:
    Audio(Board& b,Volume& s,Executor& e):board_(b),store_(s),executor_(e){}
    ~Audio(){retain_until_detached([this]{return shutdown();});}
    void preferences(bool enabled,double volume);
    // Reads one sound file on the audio worker (the owner resolves the interface path; plan Task 1.5).
    using Reader=std::function<Status(FileInfo&,const Operation*)>;
    Status play(RequestKey,std::optional<AssetReference>,std::optional<Tone>,Reader,
                std::function<void(Result<JsonValue>)>);
    void cancel(RequestKey key){executor_.cancel({key.session_id,key.request_id});}
    Status shutdown();
};
}
