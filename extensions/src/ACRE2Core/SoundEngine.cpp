#include "SoundEngine.h"
#include "AudioDsp.h"
#include "AcreSettings.h"
#include "Engine.h"
#include "GameAudioCapture.h"

#include <algorithm>
#include <cmath>

typedef std::numeric_limits<short int> LIMITER;

namespace {
    int64_t steadyMilliseconds() {
        return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
    }
}

CSoundEngine::CSoundEngine( void ) {
    this->soundMixer = new CSoundMixer();
    this->m_capture = new tre::GameAudioCapture(this->m_backgroundRing);
}

CSoundEngine::~CSoundEngine() {
    delete this->m_capture;
    this->m_capture = nullptr;
}

void CSoundEngine::setGameProcess(const uint32_t processId) {
    std::lock_guard<std::mutex> lock(this->m_captureControl);
    this->m_gameProcess.store(processId, std::memory_order_release);
    if (processId == 0) {
        this->m_backgroundEnabled.store(false, std::memory_order_release);
        this->m_backgroundOpen.store(false, std::memory_order_release);
    }
    this->applyCapture();
}

void CSoundEngine::setRadioBackground(const bool enabled, const bool open, const float gain, const std::string &closedReason,
    const float level, const bool headset) {
    std::lock_guard<std::mutex> lock(this->m_captureControl);
    if (this->m_gameProcess.load(std::memory_order_acquire) == 0) {
        // No game connected (an update that was still queued when it disconnected): nothing to capture for
        return;
    }
    // Older mods send no reason
    const std::string why = (enabled && open) ? std::string() : (closedReason.empty() ? std::string(enabled ? "game" : "setting") : closedReason);
    {
        std::lock_guard<std::mutex> reportLock(this->m_reportLock);
        this->m_closedReason = why;
    }
    if (!why.empty() && this->m_backgroundBand.load(std::memory_order_acquire)) {
        this->noteBackgroundPause(why);
    }
    this->m_backgroundGain.store(gain, std::memory_order_relaxed);
    this->m_backgroundLevel.store(std::isfinite(level) ? level : 0.5f, std::memory_order_relaxed);
    this->m_backgroundHeadset.store(headset, std::memory_order_relaxed);
    this->m_backgroundOpen.store(enabled && open, std::memory_order_relaxed);
    this->m_backgroundUpdated.store(steadyMilliseconds(), std::memory_order_relaxed);
    if (this->m_backgroundEnabled.exchange(enabled, std::memory_order_acq_rel) != enabled) {
        this->applyCapture();
    }
}

void CSoundEngine::shutdownCapture() {
    std::lock_guard<std::mutex> lock(this->m_captureControl);
    this->m_gameProcess.store(0, std::memory_order_release);
    this->m_backgroundEnabled.store(false, std::memory_order_release);
    this->m_backgroundOpen.store(false, std::memory_order_release);
    this->m_backgroundBand.store(false, std::memory_order_release);
    this->applyCapture();
}

// Captures the game's sound only while the radio background is allowed and a game is connected
void CSoundEngine::applyCapture() {
    if (this->m_capture == nullptr) {
        return;
    }
    const uint32_t processId = this->m_gameProcess.load(std::memory_order_acquire);
    if (this->m_backgroundEnabled.load(std::memory_order_acquire) && processId != 0) {
        this->m_capture->setProcess(processId);
    } else {
        this->m_capture->stop();
    }
}

bool CSoundEngine::radioBackgroundReady() const {
    return this->m_backgroundEnabled.load(std::memory_order_acquire) && this->m_capture != nullptr && this->m_capture->isCapturing();
}

void CSoundEngine::setBackgroundBand(const bool active) {
    if (active) {
        // A new report: closed right from the start counts as a pause too
        {
            std::lock_guard<std::mutex> reportLock(this->m_reportLock);
            this->m_reportMeter.reset();
            this->m_reportPausedBy.clear();
            if (!this->m_closedReason.empty()) {
                this->m_reportPausedBy = this->m_closedReason;
            }
        }
        this->m_reportFrames.store(0, std::memory_order_relaxed);
        this->m_reportOpenFrames.store(0, std::memory_order_relaxed);
        this->m_reportSoundFrames.store(0, std::memory_order_relaxed);
        this->m_reportStale.store(false, std::memory_order_relaxed);
        this->m_reportSuppressed.store(false, std::memory_order_relaxed);
        // TeamSpeak's capture thread starts the transmission clean: no audio from before, filters reset
        this->m_backgroundSuppressed.store(false, std::memory_order_release);
        this->m_backgroundRestart.store(true, std::memory_order_release);
    }
    this->m_backgroundBand.store(active, std::memory_order_release);
}

bool CSoundEngine::setBackgroundSuppressed(const bool suppressed) {
    return this->m_backgroundSuppressed.exchange(suppressed, std::memory_order_acq_rel) != suppressed;
}

void CSoundEngine::noteBackgroundPause(const std::string &why) {
    std::lock_guard<std::mutex> reportLock(this->m_reportLock);
    // Each reason once, in the order they came up
    const std::string padded = " " + this->m_reportPausedBy + " ";
    if (padded.find(" " + why + " ") == std::string::npos) {
        this->m_reportPausedBy += (this->m_reportPausedBy.empty() ? "" : " ") + why;
    }
}

CSoundEngine::BackgroundReport CSoundEngine::takeBackgroundReport() {
    BackgroundReport report;
    const int64_t frames = this->m_reportFrames.load(std::memory_order_relaxed);
    report.seconds = static_cast<float>(frames) / 48000.0f;
    if (frames > 0) {
        report.openPercent = static_cast<int>(100 * this->m_reportOpenFrames.load(std::memory_order_relaxed) / frames);
        report.soundPercent = static_cast<int>(100 * this->m_reportSoundFrames.load(std::memory_order_relaxed) / frames);
    }
    if (this->m_reportSuppressed.load(std::memory_order_relaxed)) {
        this->noteBackgroundPause("channel");
    }
    if (this->m_reportStale.load(std::memory_order_relaxed)) {
        this->noteBackgroundPause("no-update-from-game");
    }
    std::lock_guard<std::mutex> reportLock(this->m_reportLock);
    report.peakDb = this->m_reportMeter.peakDb();
    report.rmsDb = this->m_reportMeter.rmsDb();
    report.pausedBy = this->m_reportPausedBy;
    const float voice = this->m_reportVoiceLevel.load(std::memory_order_relaxed);
    report.voiceDb = voice > 0.0f ? (std::max)(tre::dsp::BandMeter::kSilence, 20.0f * std::log10(voice)) : tre::dsp::BandMeter::kSilence;
    report.headset = this->m_backgroundHeadset.load(std::memory_order_relaxed);
    return report;
}

acre::Result CSoundEngine::onEditPlaybackVoiceDataEvent(acre::id_t id, short* samples, int sampleCount, int channels) {
    const tre::dsp::DenormalGuard denormals; // all audio processing below, restored for TeamSpeak on return
    if (CEngine::getInstance()->getSoundSystemOverride())
        return acre::Result::ok;
    if (!CEngine::getInstance()->getGameServer())
        return acre::Result::error;
    if (!CEngine::getInstance()->getGameServer()->getConnected())
        return acre::Result::error;
    CPlayer *player;

    for (int x = 0; x < sampleCount * channels; x += channels) {
        for (int i = 0; i < channels; i++) {
            float result = static_cast<float>(samples[x + i]) * CAcreSettings::getInstance()->getPremixGlobalVolume();

            if (result > LIMITER::max()) result = LIMITER::max();
            else if (result < LIMITER::min()) result = LIMITER::min();

            samples[x + i] = static_cast<short>(result);
        }
    }

    // The RPC worker adds and removes speakers (CEngine::remoteStartSpeaking/remoteStopSpeaking) under the mixer lock:
    // look the speaker up only while holding it, so the entry and its player cannot go away in between
    CEngine::getInstance()->getSoundEngine()->getSoundMixer()->lock();
    auto it = CEngine::getInstance()->speakingList.find(id);
    if (it != CEngine::getInstance()->speakingList.end()) {
        player = (CPlayer *)it->second;
        LOCK(player);
        if (player->getSpeakingType() != acre::Speaking::unknown) {
            if (player->getBackgroundBand() && sampleCount > 0 && channels > 0) {
                // The talker sends their game sound above the voice (RadioBackground.h): direct speech (channel 0)
                // gets the voice only, radios get voice and game sound
                thread_local std::vector<short> voice;
                thread_local std::vector<short> game;
                voice.resize(static_cast<size_t>(sampleCount));
                game.resize(static_cast<size_t>(sampleCount));
                if (!player->backgroundDecoder) {
                    player->backgroundDecoder = std::make_unique<tre::dsp::BackgroundDecoder>();
                }
                player->backgroundDecoder->process(samples, sampleCount, channels, voice.data(), game.data());
                player->backgroundMeter.add(game.data(), sampleCount);
                if (player->channels[0]) {
                    player->channels[0]->lock();
                    player->channels[0]->In(voice.data(), sampleCount, 1);
                    player->channels[0]->unlock();
                }
                for (int i = 0; i < sampleCount; ++i) {
                    const int sum = static_cast<int>(voice[i]) + static_cast<int>(game[i]);
                    game[i] = static_cast<short>((std::min)((std::max)(sum, static_cast<int>(LIMITER::min())), static_cast<int>(LIMITER::max())));
                }
                for (size_t i = 1; i < player->channels.size(); ++i) {
                    if (player->channels[i]) {
                        player->channels[i]->lock();
                        player->channels[i]->In(game.data(), sampleCount, 1, voice.data());
                        player->channels[i]->unlock();
                    }
                }
            } else {
                for (size_t i = 0; i < player->channels.size(); ++i) {
                    if (player->channels[i]) {
                        player->channels[i]->lock();
                        player->channels[i]->In(samples, sampleCount, channels);
                        player->channels[i]->unlock();
                    }
                }
            }
        } else {
            memset(samples, 0x00, (sampleCount*channels)*sizeof(short) );
        }


        UNLOCK(player);
    } else {
        memset(samples, 0x00, (sampleCount*channels)*sizeof(short) );
    }
    CEngine::getInstance()->getSoundEngine()->getSoundMixer()->unlock();
    return acre::Result::ok;
}

acre::Result CSoundEngine::onEditPostProcessVoiceDataEvent(acre::id_t id, short* samples, int sampleCount, int channels, const unsigned int* channelSpeakerArray, unsigned int* channelFillMask) {

    if (CEngine::getInstance()->getSoundSystemOverride())
        return acre::Result::ok;
    if (!CEngine::getInstance()->getGameServer())
        return acre::Result::error;
    if (!CEngine::getInstance()->getGameServer()->getConnected())
        return acre::Result::error;
    memset(samples, 0x00, (sampleCount*channels)*sizeof(short) );
    *channelFillMask = (1<<channels)-1;
    return acre::Result::ok;
}

acre::Result CSoundEngine::onEditMixedPlaybackVoiceDataEvent(short* samples, int sampleCount, int channels, const unsigned int speakerMask) {
    const tre::dsp::DenormalGuard denormals; // all audio processing below, restored for TeamSpeak on return
    if (CEngine::getInstance()->getSoundSystemOverride())
        return acre::Result::ok;
    if (!CEngine::getInstance()->getGameServer())
        return acre::Result::error;
    if (!CEngine::getInstance()->getGameServer()->getConnected())
        return acre::Result::error;
    memset(samples, 0x00, (sampleCount*channels)*sizeof(short) );
    this->getSoundMixer()->mixDown(samples, sampleCount, channels, speakerMask);

    const float monitorGain = CAcreSettings::getInstance()->sidetone.load();
    const int ear = monitorEar.load();
    const bool listen = monitoring.load() && monitorGain > 0;
    if (listen) {
        monitorOutput.resize(sampleCount);
        monitorRing.pop(monitorOutput.data(), sampleCount, nullptr, 1); // no extra prebuffer for local speech
    } else {
        monitorRing.flush();
    }

    for (int x = 0; x < sampleCount * channels; x += channels) {
        for (int i = 0; i < channels; i++) {
            float result = static_cast<float>(samples[x + i]);
            if (listen) {
                result += tre::dsp::sidetoneGain(monitorGain, ear, i, channels) * monitorOutput[x / channels];
            }
            result *= CAcreSettings::getInstance()->getGlobalVolume();

            if (result > LIMITER::max()) result = LIMITER::max();
            else if (result < LIMITER::min()) result = LIMITER::min();

            samples[x + i] = static_cast<short>(result);
        }
    }

    return acre::Result::ok;
}

acre::Result CSoundEngine::onEditCapturedVoiceDataEvent(short* samples, int sampleCount, int channels, int *edited) {
    // Take the local microphone before the optional game audio band is encoded.
    if (monitoring.load() && CAcreSettings::getInstance()->sidetone.load() > 0 && samples && sampleCount > 0 && channels > 0) {
        monitorInput.resize(sampleCount);
        for (int i = 0; i < sampleCount; ++i) {
            const float x = samples[i * channels];
            monitorInput[i] = monitorFilter.process(x);
        }
        monitorRing.push(monitorInput.data(), sampleCount);
    } else {
        monitorFilter = {};
    }
    // Only during a radio transmission that carries the background band (CEngine::localStartSpeaking decides)
    if (!this->m_backgroundBand.load(std::memory_order_acquire) || samples == nullptr || sampleCount <= 0 || channels <= 0) {
        return acre::Result::ok;
    }
    const tre::dsp::DenormalGuard denormals;
    if (this->m_backgroundRestart.exchange(false, std::memory_order_acq_rel)) {
        this->m_backgroundFeed.restart(this->m_backgroundRing);
        this->m_backgroundEncoder.reset();
        this->m_backgroundShaper.restart();
    }

    // The game's sound (silence while it is not captured, the gate is closed or the channel cannot take it now),
    // levelled, then sent above the voice
    const int64_t age = steadyMilliseconds() - this->m_backgroundUpdated.load(std::memory_order_relaxed);
    const bool open = this->m_backgroundOpen.load(std::memory_order_relaxed) && age >= 0 && age < kBackgroundTimeout.count();
    const bool send = !this->m_backgroundSuppressed.load(std::memory_order_acquire);
    this->m_backgroundScratch.resize(static_cast<size_t>(sampleCount));
    this->m_backgroundFeed.read(this->m_backgroundRing, this->m_backgroundScratch.data(), sampleCount, open,
        this->m_backgroundGain.load(std::memory_order_relaxed), send);
    // Under the talker's own voice (the microphone block, before the game sound is added to it)
    this->m_backgroundShaper.process(samples, sampleCount, channels, this->m_backgroundScratch.data(),
        this->m_backgroundLevel.load(std::memory_order_relaxed), this->m_backgroundHeadset.load(std::memory_order_relaxed), open && send);
    this->m_reportVoiceLevel.store(this->m_backgroundShaper.voiceLevel(), std::memory_order_relaxed);
    this->m_backgroundEncoder.process(samples, sampleCount, channels, this->m_backgroundScratch.data());

    // Report of this transmission (plugin log at its end)
    this->m_reportFrames.fetch_add(sampleCount, std::memory_order_relaxed);
    if (open && send) {
        this->m_reportOpenFrames.fetch_add(sampleCount, std::memory_order_relaxed);
    }
    int sounding = 0;
    for (int i = 0; i < sampleCount; ++i) {
        // About -60 dBFS: real game sound, not the fade's tail
        if (std::fabs(this->m_backgroundScratch[static_cast<size_t>(i)]) > 0.001f) {
            ++sounding;
        }
    }
    this->m_reportSoundFrames.fetch_add(sounding, std::memory_order_relaxed);
    {
        std::lock_guard<std::mutex> reportLock(this->m_reportLock);
        this->m_reportMeter.add(this->m_backgroundScratch.data(), sampleCount);
    }
    if (!send) {
        this->m_reportSuppressed.store(true, std::memory_order_relaxed);
    }
    if (age < 0 || age >= kBackgroundTimeout.count()) {
        this->m_reportStale.store(true, std::memory_order_relaxed);
    }
    if (edited != nullptr) {
        *edited |= 1;
    }
    return acre::Result::ok;
}
