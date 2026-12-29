#include "sc_platform/audio_pcm.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>

using namespace smoothie_control;
using namespace smoothie_control::platform;

static Bytes wav() {
    return {'R','I','F','F',40,0,0,0,'W','A','V','E',
        'f','m','t',' ',16,0,0,0,1,0,1,0,0x44,0xac,0,0,0x88,0x58,1,0,2,0,16,0,
        'd','a','t','a',4,0,0,0,0,0x80,0xff,0x7f};
}
int main() {
    auto tone = make_tone_pcm(Tone{440, 100});
    assert(tone.ok && tone.value.rate == 22050 && tone.value.channels == 1 && tone.value.frames == 2205);
    assert(tone.value.samples[0] == 0);
    assert(!make_tone_pcm(Tone{19, 100}).ok);
    assert(!make_tone_pcm(Tone{440, 3001}).ok);
    assert(!make_tone_pcm(Tone{std::numeric_limits<double>::quiet_NaN(), 1}).ok);
    assert(!make_tone_pcm(Tone{440, 0.001}).ok);
    auto bytes = wav();
    auto decoded = decode_wav_pcm(bytes);
    assert(decoded.ok && decoded.value.rate == 44100 && decoded.value.frames == 2);
    assert(decoded.value.samples[0] == -32768 && decoded.value.samples[1] == 32767);
    bytes.pop_back();
    assert(!decode_wav_pcm(bytes).ok);
    bytes = wav(); bytes[20] = 3;
    assert(!decode_wav_pcm(bytes).ok);
    bytes = wav(); bytes[22] = 3;
    assert(!decode_wav_pcm(bytes).ok);
    bytes = wav(); bytes[44] = 0;
    bytes[40] = 3; bytes.pop_back(); bytes[4] = 39;
    assert(!decode_wav_pcm(bytes).ok);
    bytes = wav();
    bytes.insert(bytes.end(), {'d','a','t','a',0,0,0,0}); bytes[4] = 48;
    assert(!decode_wav_pcm(bytes).ok);
    bytes = wav(); bytes[28] = 0; bytes[29] = 0; bytes[30] = 0; bytes[31] = 0;
    assert(decode_wav_pcm(bytes).ok); // Derived duration uses sample count and rate, not byte-rate metadata.
    std::puts("audio PCM tests passed");
}
