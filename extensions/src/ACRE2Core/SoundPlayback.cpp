#include "SoundPlayback.h"
#include <algorithm>
#include "Engine.h"
#include "Wave.h"
#include "SoundEngine.h"
#include "SoundMonoChannel.h"

namespace {
constexpr size_t maxEncodedBytes = 2 * 1024 * 1024;
constexpr size_t maxBankBytes = 16 * 1024 * 1024;
constexpr size_t maxSounds = 256;
constexpr size_t maxPending = 8;

std::vector<char> decodeBase64(const std::string& text) {
    // Padding is optional, as it was for the old decoder
    if (text.empty() || text.size() % 4 == 1) return {};
    std::vector<char> bytes;
    bytes.reserve(text.size() / 4 * 3);
    unsigned bits = 0;
    int available = 0;
    for (size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        unsigned value;
        if (c >= 'A' && c <= 'Z') value = c - 'A';
        else if (c >= 'a' && c <= 'z') value = c - 'a' + 26;
        else if (c >= '0' && c <= '9') value = c - '0' + 52;
        else if (c == '+') value = 62;
        else if (c == '/') value = 63;
        else if (c == '=' && (i + 1 == text.size() || (i + 2 == text.size() && text.back() == '='))) {
            if (bits & ((1u << available) - 1)) return {};
            break;
        } else return {};
        bits = (bits << 6) | value;
        available += 6;
        if (available >= 8) {
            available -= 8;
            bytes.push_back(static_cast<char>(bits >> available));
        }
    }
    return bytes;
}
}

CSoundPlayback::CSoundPlayback() {
#include "SoundBank.inc"
}

acre::Result CSoundPlayback::buildSound(const std::string& id, const std::string& content, int index, int total) {
    if (id.empty() || id.size() > 256) return acre::Result::error;
    const auto now = std::chrono::steady_clock::now();
    for (auto it = uploads.begin(); it != uploads.end();) {
        if (now - it->second.updated > std::chrono::seconds(30)) it = uploads.erase(it);
        else ++it;
    }
    if (index == 1) {
        uploads.erase(id);
        if (uploads.size() >= maxPending || total < 2 || total > 4096) return acre::Result::error;
        uploads[id].total = total;
    }
    auto pending = uploads.find(id);
    if (pending == uploads.end()) return acre::Result::error;
    auto& upload = pending->second;
    if (index != upload.next || total != upload.total || content.empty() != (index == total)
        || content.size() > maxEncodedBytes - upload.base64.size()) {
        uploads.erase(pending);
        return acre::Result::error;
    }
    if (!content.empty()) {
        upload.updated = now;
        upload.base64 += content;
        ++upload.next;
        return acre::Result::ok;
    }

    auto samples = decodeWave(decodeBase64(upload.base64));
    uploads.erase(pending);
    if (samples.empty()) return acre::Result::error;
    // Older game builds upload stock sounds too. Avoid retaining a second PCM copy.
    const auto builtin = stock.find(id);
    if (builtin != stock.end() && samples.size() == static_cast<size_t>(builtin->second.count)
        && std::equal(samples.begin(), samples.end(), builtin->second.data)) {
        bank.erase(id);
        return acre::Result::ok;
    }
    if (bank.size() >= maxSounds && !bank.count(id)) return acre::Result::error;
    size_t bytes = samples.size() * sizeof(short);
    for (const auto& entry : bank) {
        if (entry.first != id) bytes += entry.second.size() * sizeof(short);
    }
    if (bytes > maxBankBytes) return acre::Result::error;
    bank[id] = std::move(samples);
    return acre::Result::ok;
}

acre::Result CSoundPlayback::playSound(std::string id, acre::vec3_fp32_t position, acre::vec3_fp32_t direction, float volume, bool isWorld) {
    Clip clip;
    const auto custom = bank.find(id);
    if (custom != bank.end()) {
        clip = {custom->second.data(), static_cast<int>(custom->second.size())};
    } else {
        const auto builtin = stock.find(id);
        if (builtin == stock.end()) return acre::Result::error;
        clip = builtin->second;
    }
    const int count = clip.count;
    CSoundChannelMono *tempChannel;
    CEngine::getInstance()->getSoundEngine()->getSoundMixer()->lock();
    CEngine::getInstance()->getSoundEngine()->getSoundMixer()->acquireChannel(&tempChannel, count, true);
    tempChannel->setEffectInsert(0, "acre_volume");
    tempChannel->getEffectInsert(0)->setParam("volume", volume);
    tempChannel->setMixdownEffectInsert(0, "acre_positional");

    tempChannel->getMixdownEffectInsert(0)->setParam("speakerPosX", position.x);
    tempChannel->getMixdownEffectInsert(0)->setParam("speakerPosY", position.y);
    tempChannel->getMixdownEffectInsert(0)->setParam("speakerPosZ", position.z);

    tempChannel->getMixdownEffectInsert(0)->setParam("headVectorX", direction.x);
    tempChannel->getMixdownEffectInsert(0)->setParam("headVectorY", direction.y);
    tempChannel->getMixdownEffectInsert(0)->setParam("headVectorZ", direction.z);

    if (isWorld) {
        tempChannel->getMixdownEffectInsert(0)->setParam("isWorld", 0x00000001);
        tempChannel->getMixdownEffectInsert(0)->setParam("speakingType", static_cast<float32_t>(acre::Speaking::radio));
    } else {
        tempChannel->getMixdownEffectInsert(0)->setParam("isWorld", 0x00000000);
    }

    tempChannel->In(clip.data, count, 1);
    CEngine::getInstance()->getSoundEngine()->getSoundMixer()->unlock();
    return acre::Result::ok;
}
