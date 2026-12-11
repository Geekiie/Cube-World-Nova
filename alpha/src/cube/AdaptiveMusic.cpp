// The adaptive soundtrack's stem mixer (2.2.12; 2.2.14 hardening). See include/cube/AdaptiveMusic.h,
// notes2212\music-engine.md and notes2214\music-fixes.md.
//
// 2.2.14 (the player: "when a track looped the whole game froze and the music went silent for a bit, it faded
// out and back in instead of looping ... it restarts randomly ... it happens a lot when tabbed out"):
// - The mixer no longer fades out when the game thread stops cueing for 1.5 s. A frame hitch, a fullscreen
//   device reset while tabbed out (main.cpp spins in Reset until the window returns) or any freeze used
//   to fade the music out, close every file and start the track again from its top. The music now only
//   follows what the game asks (an empty track is the explicit silence); it plays on through hitches.
// - Stems are read whole into memory on a loader thread and decoded from there, so the mixer thread never
//   touches the disk: a loop's seek is a memory seek (sample-accurate and gapless, well under 1 ms) and a
//   slow or busy drive cannot starve the voice. The queue holds 384 ms instead of 128 ms.
// - A track asked for again within three minutes (a town left and re-entered, the surface after a dive)
//   resumes where it was, instead of from its top.
// - Battle (independent tracks) starts the pair at the explore stem's time (the player: "if the regular music is
//   30 seconds in it should start the battle music 30 seconds in"), crossfades equal-power, and explore's
//   weight is exactly 0 (and it is no longer decoded) once the pair is fully in.
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>
#include "XAudio2_7.h"
#include <vorbis/vorbisfile.h>
#include "cube/AdaptiveMusic.h"

namespace cube {
namespace {
constexpr int Rate = 48000;        // the mixer's (and the voice's) rate
constexpr int BlockFrames = 2048;  // one submitted buffer, 42.7 ms
constexpr int Buffers = 10;        // a ring; at most Buffers-1 (384 ms) are queued, so the one written is free
constexpr int Slice = 256;         // fades and gains step every 5.3 ms
constexpr int NativeChunk = 256;   // frames decoded at a time for a resampled track
constexpr float HalfPi = 1.57079633f;
constexpr unsigned long long ResumeMs = 180000; // a track heard again within this resumes where it left
constexpr unsigned long long RetryMs = 30000;   // a track whose files failed is tried again after this
constexpr long long MaxStemBytes = 64ll << 20;

void trace(const std::string &line) { OutputDebugStringA(("[nova music] " + line + "\n").c_str()); }
// NOVA_MUSIC_TRACE=<file>: the game side logs contexts to <file>; the mixer logs its own rare events (opens,
// loops, battle entries, underruns) to <file>.mixer.tsv. Called from the mixer thread only.
void mixTrace(const std::string &line) {
    static const wchar_t *path = _wgetenv(L"NOVA_MUSIC_TRACE");
    if (!path || !*path) return;
    static FILE *out = _wfopen((std::wstring(path) + L".mixer.tsv").c_str(), L"ab");
    if (!out) return;
    std::fprintf(out, "%llu\t%s\n", (unsigned long long)GetTickCount64(), line.c_str());
    std::fflush(out);
}
std::string narrow(const std::wstring &w) {
    if (w.empty()) return std::string();
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), int(w.size()), nullptr, 0, nullptr, nullptr);
    std::string out(size_t(n > 0 ? n : 0), '\0');
    if (n > 0) WideCharToMultiByte(CP_UTF8, 0, w.c_str(), int(w.size()), &out[0], n, nullptr, nullptr);
    return out;
}
float smooth(float x) { x = (std::max)(0.f, (std::min)(1.f, x)); return x * x * (3.f - 2.f * x); }
float toward(float value, float target, float step) {
    return value < target ? (std::min)(target, value + step) : (std::max)(target, value - step);
}

// ------------------------------------------------------------------ stems in memory
using Bytes = std::shared_ptr<const std::vector<unsigned char>>;
struct Memory {
    Bytes bytes;
    size_t at = 0;
};
size_t memoryRead(void *ptr, size_t size, size_t count, void *source) {
    auto *m = static_cast<Memory *>(source);
    const size_t total = m->bytes ? m->bytes->size() : 0;
    if (!size || m->at >= total) return 0;
    const size_t n = (std::min)(count, (total - m->at) / size);
    if (n) std::memcpy(ptr, m->bytes->data() + m->at, n * size);
    m->at += n * size;
    return n;
}
int memorySeek(void *source, ogg_int64_t offset, int whence) {
    auto *m = static_cast<Memory *>(source);
    const long long total = m->bytes ? (long long)m->bytes->size() : 0;
    const long long base = whence == SEEK_SET ? 0 : whence == SEEK_CUR ? (long long)m->at : total;
    const long long to = base + (long long)offset;
    if (to < 0 || to > total) return -1;
    m->at = size_t(to);
    return 0;
}
int memoryClose(void *) { return 0; }
long memoryTell(void *source) { return long(static_cast<Memory *>(source)->at); }
const ov_callbacks MemoryCallbacks = {memoryRead, memorySeek, memoryClose, memoryTell};

Bytes readWhole(const std::wstring &path) {
    FILE *f = _wfopen(path.c_str(), L"rb");
    if (!f) return nullptr;
    std::shared_ptr<std::vector<unsigned char>> out;
    if (_fseeki64(f, 0, SEEK_END) == 0) {
        const long long size = _ftelli64(f);
        if (size > 0 && size <= MaxStemBytes && _fseeki64(f, 0, SEEK_SET) == 0) {
            out = std::make_shared<std::vector<unsigned char>>(size_t(size));
            if (std::fread(out->data(), 1, size_t(size), f) != size_t(size)) out.reset();
        }
    }
    std::fclose(f);
    return out;
}

// A track's files, read on a loader thread so the mixer never waits on the disk.
struct Load {
    AdaptiveMusic::Track track;
    Bytes bytes[3];
    std::atomic<bool> done{false};
};
std::shared_ptr<Load> startLoad(const AdaptiveMusic::Track &track) {
    auto job = std::make_shared<Load>();
    job->track = track;
    std::thread([job] {
        for (int s = 0; s < 3; ++s)
            if (!job->track.stems[s].empty()) job->bytes[s] = readWhole(job->track.stems[s]);
        job->done = true;
    }).detach();
    return job;
}

// One Ogg Vorbis stem, decoded to float from memory.
struct Stem {
    OggVorbis_File file{};
    Memory memory; // the decoder keeps a pointer to it: a Stem never moves (decks are fixed members)
    bool open = false;
    int channels = 0;
    long rate = 0;
    long long total = 0;
    bool start(const Bytes &bytes, const std::wstring &path) {
        stop();
        if (!bytes || bytes->empty()) return false;
        memory.bytes = bytes;
        memory.at = 0;
        if (ov_open_callbacks(&memory, &file, nullptr, 0, MemoryCallbacks) < 0) {
            memory.bytes.reset();
            trace("not an Ogg Vorbis file: " + narrow(path));
            return false;
        }
        open = true;
        const vorbis_info *info = ov_info(&file, -1);
        if (!info || info->channels < 1 || info->channels > 2 || info->rate <= 0) {
            trace("stem is not mono or stereo: " + narrow(path));
            stop();
            return false;
        }
        channels = info->channels;
        rate = info->rate;
        total = ov_pcm_total(&file, -1);
        if (total <= 0) { trace("stem is not seekable or empty: " + narrow(path)); stop(); return false; }
        return true;
    }
    void stop() {
        if (open) ov_clear(&file);
        open = false;
        memory.bytes.reset();
        memory.at = 0;
        channels = 0; rate = 0; total = 0;
    }
    // Adds `frames` frames times `weight` into dst (interleaved stereo). Every stem of a group is decoded
    // even at weight 0, which is what keeps the group in lockstep; a stem that ends early pads silence.
    void mix(float *dst, int frames, float weight) {
        int got = 0, holes = 0;
        while (got < frames && open) {
            float **pcm = nullptr;
            int section = 0;
            const long n = ov_read_float(&file, &pcm, frames - got, &section);
            if (n == OV_HOLE && ++holes < 4) continue;
            if (n <= 0) break;
            if (weight > 0.f) {
                const float *l = pcm[0], *r = channels > 1 ? pcm[1] : pcm[0];
                float *out = dst + 2 * got;
                for (long i = 0; i < n; ++i) {
                    out[2 * i] += l[i] * weight;
                    out[2 * i + 1] += r[i] * weight;
                }
            }
            got += int(n);
        }
    }
    void seek(long long frame) {
        if (open && ov_pcm_seek(&file, frame) != 0) trace("seek failed");
    }
};

// A stem group: the stems that share one clock (one play position, one loop, one tempo grid).
struct Group {
    long long pos = 0, loopStart = 0, loopEnd = 0;
    float bpm = 0.f, beatsPerBar = 4.f, firstBeat = 0.f;
};

// One track: its three stems in one group (lockstep) or two (independent: explore alone, combat and
// boss as a lockstep pair), and the deck's crossfade.
struct Deck {
    std::string id;
    Stem stem[3];
    bool has[3] = {};
    int groupOf[3] = {0, 0, 0};
    Group group[2];
    bool lockstep = true;
    long rate = 0;
    float gain = 1.f;
    std::string sync; // patch 739: Track::sync
    float fade = 0.f, fadeTarget = 0.f, fadeRate = 1.f, lastAmp = 0.f;
    // Independent tracks: the explore <-> pair crossfade (0 explore, 1 pair), whether the pair is
    // running, and the output frames until it starts (-1: not armed).
    float battle = 0.f;
    bool battleOn = false;
    long long battleDelay = -1;
    std::vector<float> native;
    int nativeCount = 0;
    double phase = 0.;

    bool live() const { return !id.empty(); }
    void close() {
        for (auto &s : stem) s.stop();
        for (bool &h : has) h = false;
        id.clear(); sync.clear();
        fade = fadeTarget = lastAmp = 0.f;
        battle = 0.f; battleOn = false; battleDelay = -1;
        nativeCount = 0; phase = 0.;
    }
    static void clock(Group &g, const AdaptiveMusic::Timing &t, long long total) {
        g.loopEnd = t.loopEnd > 0 ? (std::min)(t.loopEnd, total) : total;
        g.loopStart = t.loopStart > 0 && t.loopStart < g.loopEnd ? t.loopStart : 0;
        g.bpm = t.bpm; g.beatsPerBar = t.beatsPerBar; g.firstBeat = t.firstBeat;
        g.pos = 0;
    }
    bool open(const Load &job) {
        close();
        const AdaptiveMusic::Track &t = job.track;
        for (int s = 0; s < 3; ++s) {
            if (t.stems[s].empty()) continue;
            has[s] = stem[s].start(job.bytes[s], t.stems[s]);
            if (!has[s]) trace("cannot open " + narrow(t.stems[s]));
        }
        if (!has[0]) { trace("track has no explore stem: " + t.id); close(); return false; }
        rate = stem[0].rate;
        if (rate < 8000 || rate > Rate) {
            trace("track " + t.id + ": unsupported sample rate " + std::to_string(rate) + " (deliver 48000 Hz)");
            close();
            return false;
        }
        for (int s = 1; s < 3; ++s)
            if (has[s] && stem[s].rate != rate) {
                trace("track " + t.id + ": stem " + std::to_string(s) + " has another sample rate; it is ignored");
                stem[s].stop();
                has[s] = false;
            }
        const int pairLead = has[1] ? 1 : has[2] ? 2 : -1;
        if (pairLead < 0) lockstep = true;
        else if (t.lockstep >= 0) lockstep = t.lockstep != 0;
        else {
            const long long a = stem[0].total, b = stem[pairLead].total;
            lockstep = (a > b ? a - b : b - a) * 200 <= a;
        }
        if (lockstep) {
            for (int &g : groupOf) g = 0;
            clock(group[0], t.timing[0], stem[0].total);
        } else {
            groupOf[0] = 0; groupOf[1] = groupOf[2] = 1;
            clock(group[0], t.timing[0], stem[0].total);
            clock(group[1], t.timing[1], stem[pairLead].total);
            if (has[1] && has[2] && stem[1].total != stem[2].total)
                trace("track " + t.id + ": combat and boss differ in length; they loop on combat's");
        }
        gain = t.gain; sync = t.sync;
        native.assign(size_t(2 * (NativeChunk + 2)), 0.f);
        nativeCount = 0; phase = 0.;
        id = t.id;
        return true;
    }
    // Continues the explore clock (every stem of a lockstep track) from a remembered place.
    void resume(long long pos) {
        Group &g = group[0];
        if (pos <= 0 || pos >= g.loopEnd) return;
        for (int s = 0; s < 3; ++s) if (has[s] && groupOf[s] == 0) stem[s].seek(pos);
        g.pos = pos;
    }
    // The pair starts at the explore stem's time (the player, 2.2.14: "if the regular music is say at 30 seconds
    // in, it should start the battle music 30 seconds in"): the same beat when both clocks share a tempo,
    // otherwise the same elapsed seconds; put on the pair's nearest beat, and wrapped into its loop.
    // Explore never seeks here; it only pauses once the pair is fully in.
    long long pairEntry() const {
        const Group &e = group[0], &g = group[1];
        if (rate <= 0) return g.loopStart;
        const double seconds = double(e.pos) / double(rate);
        double t = seconds;
        if (e.bpm > 0.f && g.bpm > 0.f && std::fabs(e.bpm - g.bpm) < .01f)
            t = double(g.firstBeat) + (seconds - double(e.firstBeat)) * double(e.bpm) / double(g.bpm);
        double f = (std::max)(0., t * double(rate));
        if (g.bpm > 0.f) {
            const double beat = 60. / double(g.bpm) * double(rate), first = double(g.firstBeat) * double(rate);
            if (beat >= 1. && f >= first) f = first + std::floor((f - first) / beat + .5) * beat;
        }
        long long frame = (long long)std::llround(f);
        const long long length = g.loopEnd - g.loopStart;
        if (length > 0 && frame >= g.loopEnd) frame = g.loopStart + (frame - g.loopStart) % length;
        if (frame < 0 || frame >= g.loopEnd) frame = g.loopStart;
        return frame;
    }
    void startPair() {
        Group &g = group[1];
        const long long at = pairEntry();
        for (int s = 1; s < 3; ++s) if (has[s]) stem[s].seek(at);
        g.pos = at;
        battleOn = true;
        battleDelay = -1;
        mixTrace("battle\t" + id + "\texplore " + std::to_string(group[0].pos) + "\tpair " + std::to_string(at) +
                 "\tof " + std::to_string(g.loopEnd));
    }
    // Frames at the track's own rate: the stems blended by w (an absent stem's share goes to its
    // neighbour in the same group), each group on its own clock. A group with no weight in an
    // independent track is not decoded at all, so it keeps its place (explore resumes where it left).
    void renderNative(float *dst, int frames, const float w[3]) {
        std::fill(dst, dst + 2 * frames, 0.f);
        float fold[3] = {w[0], w[1], w[2]};
        if (lockstep) {
            if (!has[2]) { fold[1] += fold[2]; fold[2] = 0.f; }
            if (!has[1]) { fold[0] += fold[1]; fold[1] = 0.f; }
        } else {
            if (!has[2]) { fold[1] += fold[2]; fold[2] = 0.f; }
            if (!has[1]) { fold[2] += fold[1]; fold[1] = 0.f; }
        }
        for (int gi = 0; gi < (lockstep ? 1 : 2); ++gi) {
            if (!lockstep && (gi == 0 ? fold[0] <= 0.f : !battleOn)) continue;
            Group &g = group[gi];
            int done = 0, wraps = 0;
            while (done < frames) {
                const long long left = g.loopEnd - g.pos;
                if (left <= 0) {
                    // The loop: every stem of the group seeks back together, in memory (sample-accurate;
                    // ov_pcm_seek primes the overlap, so the seam is gapless) within this same buffer.
                    if (++wraps > 2) break;
                    for (int s = 0; s < 3; ++s) if (has[s] && groupOf[s] == gi) stem[s].seek(g.loopStart);
                    g.pos = g.loopStart;
                    mixTrace("loop\t" + id + "\tgroup " + std::to_string(gi) + "\tto " + std::to_string(g.loopStart));
                    continue;
                }
                const int n = int((std::min)((long long)(frames - done), left));
                for (int s = 0; s < 3; ++s)
                    if (has[s] && groupOf[s] == gi) stem[s].mix(dst + 2 * done, n, fold[s] * gain);
                done += n;
                g.pos += n;
            }
        }
    }
    // Frames at the mixer's rate (linear resampling for a track below 48 kHz).
    void pull(float *out, int frames, const float w[3]) {
        if (rate == Rate) { renderNative(out, frames, w); return; }
        const double step = double(rate) / double(Rate); // <= 1
        for (int i = 0; i < frames; ++i) {
            while (int(phase) + 1 >= nativeCount) {
                const int keep = (std::min)(int(phase), nativeCount);
                const int remain = nativeCount - keep;
                if (remain > 0) std::memmove(native.data(), native.data() + 2 * keep, sizeof(float) * 2 * size_t(remain));
                nativeCount = remain;
                phase -= keep;
                renderNative(native.data() + 2 * nativeCount, NativeChunk, w);
                nativeCount += NativeChunk;
            }
            const int k = int(phase);
            const float t = float(phase - k);
            out[2 * i] = native[2 * k] + (native[2 * k + 2] - native[2 * k]) * t;
            out[2 * i + 1] = native[2 * k + 1] + (native[2 * k + 3] - native[2 * k + 1]) * t;
            phase += step;
        }
    }
    // Output frames until a group's next bar line (0 without a tempo).
    long long framesToBar(int gi) const {
        const Group &g = group[gi];
        if (!live() || g.bpm <= 0.f || rate <= 0) return 0;
        const double bar = double(g.beatsPerBar) * 60.0 / double(g.bpm) * double(rate);
        if (bar < 1.0 || bar > 8.0 * rate) return 0;
        const double first = double(g.firstBeat) * double(rate);
        double boundary = g.pos < first ? first : first + std::ceil((double(g.pos) - first) / bar) * bar;
        if (boundary > double(g.loopEnd)) boundary = double(g.loopEnd); // the loop point is a bar line too
        return (long long)((boundary - double(g.pos)) * double(Rate) / double(rate));
    }
    // The bar line of what is heard now (for a track change).
    long long framesToBar() const { return framesToBar(!lockstep && battle > .5f ? 1 : 0); }

    // One slice of the deck's own intensity, and the stem weights for it. `level` is the mixer's
    // 0..2 intensity; `target` the cue's.
    void weights(int target, float level, float dt, float fadeUp, float battleReturn, float w[3]) {
        auto curve = [](float x) { return std::pow((std::max)(0.f, (std::min)(1.f, x)), .75f); };
        if (lockstep) {
            // Linear in amplitude between correlated stems, with each weight raised to 0.75 to fill
            // the mid-fade dip (composer's note): 0.59 + 0.59 at the midpoint, 1 and exactly 0 at the ends.
            if (level <= 1.f) { const float s = smooth(level); w[0] = curve(1.f - s); w[1] = curve(s); w[2] = 0.f; }
            else { const float s = smooth(level - 1.f); w[0] = 0.f; w[1] = curve(1.f - s); w[2] = curve(s); }
            return;
        }
        if (target >= 1) {
            if (!battleOn) {
                // Arm: start on explore's next bar line when it is at most half a second away,
                // otherwise at once; the pair enters at explore's time (pairEntry).
                if (battleDelay < 0) {
                    const long long bar = framesToBar(0);
                    battleDelay = bar > 0 && bar <= Rate / 2 ? bar : 0;
                }
                if (battleDelay <= 0) startPair();
                else battleDelay -= Slice;
            }
            if (battleOn) {
                battle = toward(battle, 1.f, dt / fadeUp);
                if (battle > .9995f) battle = 1.f;
            }
        } else {
            battleDelay = -1;
            battle = toward(battle, 0.f, dt / battleReturn);
            if (battle < .0005f) battle = 0.f;
            // 2.2.15: the trace marks the moment explore is fully back (the pair silent).
            if (battle <= 0.f && battleOn) mixTrace("battle off\t" + id + "\texplore " + std::to_string(group[0].pos));
            if (battle <= 0.f) battleOn = false;
        }
        // Explore and the pair are different music: an equal-power crossfade between them. Explore's
        // weight is exactly 0 with the pair fully in (it is then not decoded at all), and the pair's
        // exactly 0 once it has faded out (it then stops).
        const float a = battle >= 1.f ? 0.f : std::cos(battle * HalfPi);
        const float b = battle <= 0.f ? 0.f : std::sin(battle * HalfPi);
        const float s = smooth(level - 1.f); // 0 combat .. 1 boss, inside the pair
        w[0] = a;
        w[1] = b * curve(1.f - s);
        w[2] = b * curve(s);
    }
};

struct Heard {
    long long pos = 0;
    unsigned long long when = 0;
};
} // namespace

struct AdaptiveMusic::Impl {
    IXAudio2 *xaudio2 = nullptr;
    IXAudio2SourceVoice *voice = nullptr;
    std::thread worker;
    std::atomic<bool> quit{false};

    // Shared with the game thread.
    std::mutex lock;
    Cue wanted;
    bool haveCue = false;
    Status shown;

    // The worker's own state.
    Deck deck[2];
    int active = 0;
    float level = 0.f, riseRate = 0.f;
    int lastTarget = 0;
    float master = 0.f;
    Track pending;
    bool hasPending = false;
    std::shared_ptr<Load> loading;
    long long countdown = 0;
    float crossfade = 4.f;
    std::map<std::string, unsigned long long> failed; // track id -> when its files failed
    std::map<std::string, Heard> heard;               // track id -> where its explore clock was left
    std::vector<short> pcm;
    int next = 0;
    std::vector<float> mixed, slice;
    bool submitted = false, underrun = false;
    // 2.2.39: the Abyss's wear (Cue::decay), eased; the low pass's memory; the pitch waver's phase and
    // the frequency ratio last given to the voice.
    float wear = 0.f, lowLeft = 0.f, lowRight = 0.f, wowPhase = 0.f, wowRatio = 1.f;

    void run();
    void apply(const Cue &cue, bool fresh);
    void schedule(const Track &track);
    void retire(Deck &d);
    void render(short *out, const Cue &cue, bool fresh);
};

AdaptiveMusic::AdaptiveMusic(IXAudio2 *xaudio2) : m_impl(new Impl)
{
    auto &m = *m_impl;
    m.xaudio2 = xaudio2;
    m.pcm.assign(size_t(Buffers) * BlockFrames * 2, 0);
    m.mixed.assign(size_t(BlockFrames) * 2, 0.f);
    m.slice.assign(size_t(Slice) * 2, 0.f);
    if (!xaudio2) return;
    WAVEFORMATEX format{};
    format.wFormatTag = WAVE_FORMAT_PCM;
    format.nChannels = 2;
    format.nSamplesPerSec = Rate;
    format.wBitsPerSample = 16;
    format.nBlockAlign = 4;
    format.nAvgBytesPerSec = Rate * 4;
    if (FAILED(xaudio2->CreateSourceVoice(&m.voice, &format)) || !m.voice) { m.voice = nullptr; return; }
    if (FAILED(m.voice->Start(0))) { m.voice->DestroyVoice(); m.voice = nullptr; return; }
    m.worker = std::thread([this] { m_impl->run(); });
}

AdaptiveMusic::~AdaptiveMusic()
{
    auto &m = *m_impl;
    m.quit = true;
    if (m.worker.joinable()) m.worker.join();
    if (m.voice) {
        m.voice->Stop(0);
        m.voice->FlushSourceBuffers();
        m.voice->DestroyVoice();
    }
    for (auto &d : m.deck) d.close();
    delete m_impl;
}

void AdaptiveMusic::cue(const Cue &cue)
{
    std::lock_guard<std::mutex> guard(m_impl->lock);
    m_impl->wanted = cue;
    m_impl->haveCue = true;
}

AdaptiveMusic::Status AdaptiveMusic::status()
{
    std::lock_guard<std::mutex> guard(m_impl->lock);
    Status s = m_impl->shown;
    m_impl->shown.underrun = false;
    return s;
}

void AdaptiveMusic::Impl::schedule(const Track &track)
{
    pending = track;
    hasPending = true;
    loading = startLoad(track); // a load still running for an older wish finishes on its own and is dropped
    const Deck &current = deck[active];
    countdown = current.live() && current.fade > .001f ? current.framesToBar() : 0;
}

// A deck that has gone quiet: its explore clock is remembered (a return within ResumeMs continues it).
void AdaptiveMusic::Impl::retire(Deck &d)
{
    if (!d.live()) return;
    heard[d.id] = Heard{d.group[0].pos, GetTickCount64()};
    mixTrace("close\t" + d.id + "\tat " + std::to_string(d.group[0].pos));
    d.close();
}

// What the cue asks of the decks. A wish for the playing track cancels any pending change; a wish
// for the track that is fading out turns the crossfade around instead of restarting it.
void AdaptiveMusic::Impl::apply(const Cue &cue, bool fresh)
{
    crossfade = (std::max)(.25f, cue.crossfade);
    if (!fresh) return; // nothing asked yet
    const std::string &want = cue.track.id;
    Deck &current = deck[active], &other = deck[1 - active];
    if (want.empty()) {
        hasPending = false;
        loading.reset();
        for (auto &d : deck) { d.fadeTarget = 0.f; d.fadeRate = 1.f / crossfade; }
        return;
    }
    if (want == current.id) {
        hasPending = false;
        loading.reset();
        current.fadeTarget = 1.f;
        current.fadeRate = 1.f / crossfade;
        if (other.live()) { other.fadeTarget = 0.f; other.fadeRate = 1.f / crossfade; }
        return;
    }
    if (want == other.id && other.live()) {
        hasPending = false;
        loading.reset();
        active = 1 - active;
        deck[active].fadeTarget = 1.f;
        deck[1 - active].fadeTarget = 0.f;
        deck[0].fadeRate = deck[1].fadeRate = 1.f / crossfade;
        return;
    }
    auto bad = failed.find(want);
    if (bad != failed.end()) {
        if (GetTickCount64() - bad->second < RetryMs) return;
        failed.erase(bad);
    }
    if (!hasPending || pending.id != want) schedule(cue.track);
}

void AdaptiveMusic::Impl::render(short *out, const Cue &cue, bool fresh)
{
    std::fill(mixed.begin(), mixed.end(), 0.f);
    const float dt = float(Slice) / float(Rate);
    const int target = (std::max)(0, (std::min)(2, cue.intensity));
    const float fadeUp = (std::max)(.1f, cue.fadeUp), fadeDown = (std::max)(.1f, cue.fadeDown);
    const float battleReturn = (std::max)(.1f, cue.battleReturn);
    for (int at = 0; at < BlockFrames; at += Slice) {
        // The intensity: a rise reaches its target in fadeUp seconds whatever its size (explore
        // straight to boss too); a fall takes fadeDown seconds a step.
        if (target != lastTarget) {
            if (target > level) riseRate = (float(target) - level) / fadeUp;
            lastTarget = target;
        }
        if (float(target) > level) level = toward(level, float(target), (std::max)(riseRate, .05f) * dt);
        else level = toward(level, float(target), dt / fadeDown);

        // The master: the option and ducking move in about half a second.
        const float wantMaster = fresh ? (std::max)(0.f, (std::min)(1.f, cue.volume)) : 0.f;
        master = toward(master, wantMaster, dt / .5f);

        // A pending track starts on the bar line once its files are in memory and the deck it will use
        // has gone quiet. Still reading at the bar line: it aims at the next one.
        if (hasPending) {
            if (countdown > 0) countdown -= Slice;
            if (countdown <= 0) {
                Deck &spare = deck[1 - active];
                const bool ready = loading && loading->done.load();
                if (!ready) {
                    const Deck &current = deck[active];
                    countdown = current.live() && current.fade > .001f ? current.framesToBar() : 0;
                } else if (!spare.live() || spare.fade <= .02f) {
                    retire(spare);
                    hasPending = false;
                    const auto job = loading;
                    loading.reset();
                    if (spare.open(*job)) {
                        auto was = heard.find(spare.id);
                        long long resumed = 0;
                        if (was != heard.end() && GetTickCount64() - was->second.when < ResumeMs) {
                            spare.resume(was->second.pos);
                            resumed = spare.group[0].pos;
                        }
                        // Patch 739 (the player: "a ball-room type version that plays when you enter the castle
                        // grounds"): the other arrangement of the piece now playing comes in at the same bar.
                        if (const Deck &playing = deck[active]; playing.live() && !spare.sync.empty() &&
                            playing.sync == spare.sync && playing.rate == spare.rate) {
                            spare.resume(playing.group[0].pos);
                            resumed = spare.group[0].pos;
                        }
                        mixTrace("open\t" + spare.id + "\t" + (spare.lockstep ? "lockstep" : "independent") +
                                 "\tfrom " + std::to_string(resumed));
                        Deck &old = deck[active];
                        active = 1 - active;
                        spare.fade = 0.f;
                        spare.fadeTarget = 1.f;
                        spare.fadeRate = 1.f / crossfade;
                        if (old.live()) { old.fadeTarget = 0.f; old.fadeRate = 1.f / crossfade; }
                    } else {
                        failed[pending.id] = GetTickCount64();
                        mixTrace("failed\t" + pending.id);
                    }
                }
            }
        }

        for (auto &d : deck) {
            if (!d.live()) continue;
            d.fade = toward(d.fade, d.fadeTarget, d.fadeRate * dt);
            const float amp = std::sin(d.fade * HalfPi) * master;
            if (d.fade <= 0.f && d.fadeTarget <= 0.f) { retire(d); continue; }
            float w[3] = {0.f, 0.f, 0.f};
            d.weights(target, level, dt, fadeUp, battleReturn, w);
            d.pull(slice.data(), Slice, w);
            float *dst = mixed.data() + 2 * at;
            const float from = d.lastAmp, step = (amp - from) / float(Slice);
            for (int i = 0; i < Slice; ++i) {
                const float a = from + step * float(i + 1);
                dst[2 * i] += slice[2 * i] * a;
                dst[2 * i + 1] += slice[2 * i + 1] * a;
            }
            d.lastAmp = amp;
        }
        // 2.2.39: the wear follows the cue over about four seconds.
        const float wantWear = fresh ? (std::max)(0.f, (std::min)(1.f, cue.decay)) : 0.f;
        wear = toward(wear, wantWear, dt / 4.f);
    }
    if (wear > .001f) {
        // Heard through rock, drawn toward the middle; past three quarters, fewer steps of loudness.
        // Review 2.2.39: eerie, never broken. The coarsest step is about 8-bit (1/128 of full scale), only
        // two thirds of it is mixed in, and it comes before the low pass, which rounds the steps off. The
        // pass keeps about 2.5 kHz at the very bottom (it was 1.7 kHz, with 5-bit steps after it).
        const float pass = 1.f - .72f * wear, narrow = .5f * wear;
        const float step = wear > .75f ? (wear - .75f) * 4.f / 128.f : 0.f;
        for (int i = 0; i < BlockFrames; ++i) {
            float inLeft = mixed[size_t(2 * i)], inRight = mixed[size_t(2 * i + 1)];
            if (step > 0.f) {
                inLeft += (std::round(inLeft / step) * step - inLeft) * .66f;
                inRight += (std::round(inRight / step) * step - inRight) * .66f;
            }
            lowLeft += pass * (inLeft - lowLeft);
            lowRight += pass * (inRight - lowRight);
            const float middle = .5f * (lowLeft + lowRight);
            const float l = lowLeft + (middle - lowLeft) * narrow, r = lowRight + (middle - lowRight) * narrow;
            mixed[size_t(2 * i)] = l;
            mixed[size_t(2 * i + 1)] = r;
        }
    } else {
        lowLeft = lowRight = 0.f;
    }
    wowPhase += 6.2831853f * (float(BlockFrames) / float(Rate)) / 6.5f;
    if (wowPhase > 6.2831853f) wowPhase -= 6.2831853f;
    for (int i = 0; i < BlockFrames * 2; ++i) {
        const float v = (std::max)(-1.f, (std::min)(1.f, mixed[size_t(i)]));
        out[i] = short(std::lrint(v * 32767.f));
    }
}

void AdaptiveMusic::Impl::run()
{
    // The mixer runs on audio time, not on the game's frames: it keeps the voice fed while the game
    // thread hitches, loads a world, or waits out a fullscreen device reset while tabbed out.
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
    while (!quit) {
        Cue cue;
        bool fresh;
        {
            std::lock_guard<std::mutex> guard(lock);
            cue = wanted;
            fresh = haveCue;
        }
        XAUDIO2_VOICE_STATE state{};
        voice->GetState(&state);
        // Faded out by the music option at 0: close the files and let the voice starve silently. The
        // explore clocks are remembered, so raising the option soon after continues the track.
        const bool muted = master <= 0.f && (!fresh || cue.volume <= 0.f);
        if (muted) {
            for (auto &d : deck) retire(d);
            hasPending = false;
            loading.reset();
            level = 0.f; lastTarget = 0; riseRate = 0.f;
            {
                std::lock_guard<std::mutex> guard(lock);
                shown.playing.clear();
                shown.level = 0.f;
                shown.volume = 0.f;
            }
            submitted = state.BuffersQueued > 0;
            Sleep(20);
            continue;
        }
        apply(cue, fresh);
        // No track wanted or found: submit nothing (the next deck fades in from silence anyway).
        if (!deck[0].live() && !deck[1].live() && !hasPending) {
            {
                std::lock_guard<std::mutex> guard(lock);
                shown.playing.clear();
                shown.volume = master;
            }
            submitted = state.BuffersQueued > 0;
            Sleep(20);
            continue;
        }
        int queued = int(state.BuffersQueued);
        if (queued == 0 && submitted) {
            underrun = true;
            mixTrace("underrun");
        }
        while (queued < Buffers - 1 && !quit) {
            short *buffer = pcm.data() + size_t(next) * BlockFrames * 2;
            render(buffer, cue, fresh);
            XAUDIO2_BUFFER b{};
            b.AudioBytes = BlockFrames * 4;
            b.pAudioData = reinterpret_cast<const BYTE *>(buffer);
            if (FAILED(voice->SubmitSourceBuffer(&b))) break;
            next = (next + 1) % Buffers;
            ++queued;
            submitted = true;
        }
        // 2.2.39: a worn score sags a little in pitch and wavers slowly, like a stretched tape.
        const float ratio = 1.f - .025f * wear - .006f * wear * std::sin(wowPhase); // review: a gentler sag and waver
        if (std::abs(ratio - wowRatio) > .0004f) {
            voice->SetFrequencyRatio(ratio);
            wowRatio = ratio;
        }
        {
            std::lock_guard<std::mutex> guard(lock);
            const Deck &heardDeck = deck[active];
            shown.playing = heardDeck.live() ? heardDeck.id : std::string();
            shown.level = level;
            shown.battle = heardDeck.live() ? heardDeck.battle : 0.f;
            shown.lockstep = !heardDeck.live() || heardDeck.lockstep;
            shown.explorePos = heardDeck.live() ? heardDeck.group[0].pos : 0;
            shown.volume = master;
            shown.underrun = shown.underrun || underrun;
            underrun = false;
        }
        Sleep(8);
    }
}

}
