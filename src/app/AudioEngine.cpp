#include "src/app/AudioEngine.h"

#include <QDir>
#include <QSoundEffect>
#include <QUrl>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <random>
#include <vector>

namespace {

constexpr int kSampleRate = 22050;
constexpr double kTwoPi = 6.28318530717958647692;

enum class Waveform {
    Sine,
    Square,
    Triangle
};

struct ToneEvent {
    int startMs;
    int durationMs;
    double frequency;
    double volume;
    Waveform waveform;
};

double oscillatorSample(Waveform waveform, double phase) {
    switch (waveform) {
        case Waveform::Sine:
            return std::sin(kTwoPi * phase);
        case Waveform::Square:
            return phase < 0.5 ? 1.0 : -1.0;
        case Waveform::Triangle:
            return 1.0 - 4.0 * std::abs(phase - 0.5);
    }
    return 0.0;
}

void mixTone(std::vector<double> &samples, const ToneEvent &event) {
    const int startSample = std::max(0, event.startMs * kSampleRate / 1000);
    const int durationSamples = std::max(1, event.durationMs * kSampleRate / 1000);
    const int attackSamples = std::max(1, std::min(durationSamples / 5, kSampleRate / 120));
    const int releaseSamples = std::max(1, std::min(durationSamples / 4, kSampleRate / 70));

    for (int i = 0; i < durationSamples && startSample + i < static_cast<int>(samples.size()); ++i) {
        double envelope = 1.0;
        if (i < attackSamples) {
            envelope = static_cast<double>(i) / static_cast<double>(attackSamples);
        } else if (i > durationSamples - releaseSamples) {
            envelope = static_cast<double>(durationSamples - i) / static_cast<double>(releaseSamples);
        }

        const double phase = std::fmod((static_cast<double>(i) * event.frequency) / kSampleRate, 1.0);
        samples[static_cast<std::size_t>(startSample + i)] +=
            oscillatorSample(event.waveform, phase) * event.volume * envelope;
    }
}

void mixSweep(std::vector<double> &samples,
              int startMs,
              int durationMs,
              double startFrequency,
              double endFrequency,
              double volume) {
    const int startSample = std::max(0, startMs * kSampleRate / 1000);
    const int durationSamples = std::max(1, durationMs * kSampleRate / 1000);
    const int releaseSamples = std::max(1, durationSamples / 5);
    double phase = 0.0;

    for (int i = 0; i < durationSamples && startSample + i < static_cast<int>(samples.size()); ++i) {
        const double progress = static_cast<double>(i) / static_cast<double>(durationSamples);
        const double frequency = startFrequency + (endFrequency - startFrequency) * progress;
        const double vibrato = std::sin(progress * 14.0 * kTwoPi) * 18.0;
        phase = std::fmod(phase + (frequency + vibrato) / kSampleRate, 1.0);
        double envelope = 1.0;
        if (i > durationSamples - releaseSamples) {
            envelope = static_cast<double>(durationSamples - i) / static_cast<double>(releaseSamples);
        }
        samples[static_cast<std::size_t>(startSample + i)] += oscillatorSample(Waveform::Triangle, phase) * volume *
                                                              envelope;
    }
}

void mixNoiseBurst(std::vector<double> &samples, int startMs, int durationMs, double volume, unsigned seed) {
    const int startSample = std::max(0, startMs * kSampleRate / 1000);
    const int durationSamples = std::max(1, durationMs * kSampleRate / 1000);
    std::mt19937 rng(seed);
    std::uniform_real_distribution<double> dist(-1.0, 1.0);

    for (int i = 0; i < durationSamples && startSample + i < static_cast<int>(samples.size()); ++i) {
        const double progress = static_cast<double>(i) / static_cast<double>(durationSamples);
        const double envelope = std::max(0.0, 1.0 - progress);
        samples[static_cast<std::size_t>(startSample + i)] += dist(rng) * volume * envelope * 0.28;
    }
}

std::vector<std::int16_t> finalizeSamples(std::vector<double> samples) {
    double peak = 0.001;
    for (const double sample : samples) {
        peak = std::max(peak, std::abs(sample));
    }
    const double gain = 0.82 / peak;

    std::vector<std::int16_t> pcm;
    pcm.reserve(samples.size());
    for (const double sample : samples) {
        const double clipped = std::clamp(sample * gain, -1.0, 1.0);
        pcm.push_back(static_cast<std::int16_t>(clipped * 32767.0));
    }
    return pcm;
}

void writeWavFile(const std::filesystem::path &path, const std::vector<std::int16_t> &pcm) {
    const std::uint32_t dataSize = static_cast<std::uint32_t>(pcm.size() * sizeof(std::int16_t));
    const std::uint32_t riffSize = 36u + dataSize;
    const std::uint16_t channels = 1;
    const std::uint16_t bitsPerSample = 16;
    const std::uint32_t byteRate = kSampleRate * channels * bitsPerSample / 8;
    const std::uint16_t blockAlign = channels * bitsPerSample / 8;

    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out.write("RIFF", 4);
    out.write(reinterpret_cast<const char *>(&riffSize), sizeof(riffSize));
    out.write("WAVE", 4);
    out.write("fmt ", 4);
    const std::uint32_t fmtSize = 16;
    const std::uint16_t audioFormat = 1;
    out.write(reinterpret_cast<const char *>(&fmtSize), sizeof(fmtSize));
    out.write(reinterpret_cast<const char *>(&audioFormat), sizeof(audioFormat));
    out.write(reinterpret_cast<const char *>(&channels), sizeof(channels));
    out.write(reinterpret_cast<const char *>(&kSampleRate), sizeof(kSampleRate));
    out.write(reinterpret_cast<const char *>(&byteRate), sizeof(byteRate));
    out.write(reinterpret_cast<const char *>(&blockAlign), sizeof(blockAlign));
    out.write(reinterpret_cast<const char *>(&bitsPerSample), sizeof(bitsPerSample));
    out.write("data", 4);
    out.write(reinterpret_cast<const char *>(&dataSize), sizeof(dataSize));
    out.write(reinterpret_cast<const char *>(pcm.data()), static_cast<std::streamsize>(dataSize));
}

void writeSynthAsset(const std::filesystem::path &path, std::vector<double> samples) {
    writeWavFile(path, finalizeSamples(std::move(samples)));
}

std::vector<double> makeCalmLoop() {
    const int totalMs = 6400;
    std::vector<double> samples(static_cast<std::size_t>(kSampleRate * totalMs / 1000), 0.0);
    const std::array<double, 8> lead = {392.0, 440.0, 493.88, 440.0, 349.23, 392.0, 440.0, 392.0};
    const std::array<double, 4> bass = {130.81, 146.83, 164.81, 146.83};

    for (int beat = 0; beat < 16; ++beat) {
        const int startMs = beat * 400;
        mixTone(samples, {startMs, 260, lead[static_cast<std::size_t>(beat % lead.size())], 0.11, Waveform::Triangle});
        mixTone(samples,
                {startMs + 40, 210, lead[static_cast<std::size_t>(beat % lead.size())] * 0.5, 0.05, Waveform::Sine});
        mixTone(samples,
                {startMs, 320, bass[static_cast<std::size_t>(beat % bass.size())], 0.08, Waveform::Triangle});
        if (beat % 4 == 2) {
            mixTone(samples, {startMs + 230, 90, lead[static_cast<std::size_t>((beat + 1) % lead.size())] * 1.5,
                              0.025, Waveform::Sine});
        }
    }

    return samples;
}

std::vector<double> makeTenseLoop() {
    const int totalMs = 6400;
    std::vector<double> samples(static_cast<std::size_t>(kSampleRate * totalMs / 1000), 0.0);
    const std::array<double, 8> lead = {440.0, 493.88, 523.25, 493.88, 587.33, 523.25, 493.88, 440.0};
    const std::array<double, 4> bass = {146.83, 155.56, 174.61, 155.56};

    for (int beat = 0; beat < 16; ++beat) {
        const int startMs = beat * 400;
        mixTone(samples, {startMs, 170, lead[static_cast<std::size_t>(beat % lead.size())], 0.10, Waveform::Triangle});
        mixTone(samples, {startMs + 180, 140, lead[static_cast<std::size_t>((beat + 2) % lead.size())] * 1.5, 0.05,
                          Waveform::Sine});
        mixTone(samples,
                {startMs, 300, bass[static_cast<std::size_t>(beat % bass.size())], 0.09, Waveform::Triangle});
        if (beat % 4 == 0) {
            mixNoiseBurst(samples, startMs, 35, 0.035, static_cast<unsigned>(beat * 97 + 11));
        }
    }

    return samples;
}

std::vector<double> makePickupCue() {
    const int totalMs = 320;
    std::vector<double> samples(static_cast<std::size_t>(kSampleRate * totalMs / 1000), 0.0);
    mixTone(samples, {0, 100, 659.25, 0.16, Waveform::Sine});
    mixTone(samples, {80, 110, 830.61, 0.14, Waveform::Triangle});
    mixTone(samples, {170, 120, 987.77, 0.12, Waveform::Sine});
    return samples;
}

std::vector<double> makeTeleportCue() {
    const int totalMs = 420;
    std::vector<double> samples(static_cast<std::size_t>(kSampleRate * totalMs / 1000), 0.0);
    mixSweep(samples, 0, 250, 300.0, 620.0, 0.16);
    mixTone(samples, {28, 220, 392.0, 0.06, Waveform::Sine});
    mixTone(samples, {130, 150, 587.33, 0.045, Waveform::Triangle});
    return samples;
}

std::vector<double> makeLevelClearCue() {
    const int totalMs = 700;
    std::vector<double> samples(static_cast<std::size_t>(kSampleRate * totalMs / 1000), 0.0);
    const std::array<double, 4> fanfare = {392.0, 493.88, 587.33, 783.99};
    for (std::size_t i = 0; i < fanfare.size(); ++i) {
        const int startMs = static_cast<int>(i) * 130;
        mixTone(samples, {startMs, 190, fanfare[i], 0.12, Waveform::Sine});
        mixTone(samples, {startMs, 220, fanfare[i] / 2.0, 0.05, Waveform::Triangle});
    }
    return samples;
}

std::vector<double> makeDefeatCue() {
    const int totalMs = 820;
    std::vector<double> samples(static_cast<std::size_t>(kSampleRate * totalMs / 1000), 0.0);
    mixTone(samples, {0, 220, 329.63, 0.18, Waveform::Square});
    mixTone(samples, {170, 250, 246.94, 0.18, Waveform::Square});
    mixTone(samples, {360, 340, 164.81, 0.20, Waveform::Triangle});
    mixSweep(samples, 280, 420, 320.0, 90.0, 0.24);
    mixNoiseBurst(samples, 300, 140, 0.18, 1701);
    return samples;
}

void configureEffect(QSoundEffect *effect, const QString &path, int loopCount = 1) {
    effect->setSource(QUrl::fromLocalFile(path));
    effect->setLoopCount(loopCount);
}

qreal threatForDistance(int distance) {
    if (distance <= 0) {
        return 1.0;
    }
    if (distance <= 4) {
        return 1.0;
    }
    if (distance >= 18) {
        return 0.0;
    }

    return 1.0 - static_cast<qreal>(distance - 4) / 14.0;
}

}  // namespace

AudioEngine::AudioEngine(const QString &dataRoot, QObject *parent) : QObject(parent) {
    calmLoop_ = new QSoundEffect(this);
    tenseLoop_ = new QSoundEffect(this);
    pickupCue_ = new QSoundEffect(this);
    teleportCue_ = new QSoundEffect(this);
    levelClearCue_ = new QSoundEffect(this);
    defeatCue_ = new QSoundEffect(this);

    initializeAssets(dataRoot);
    setMasterVolume(masterVolumePercent_);
}

void AudioEngine::setMasterVolume(int volumePercent) {
    masterVolumePercent_ = std::clamp(volumePercent, 0, 100);
    applyMix(currentThreat_);
}

void AudioEngine::setSoundEnabled(bool enabled) {
    soundEnabled_ = enabled;
    if (!soundEnabled_) {
        stopLoops();
    }
    applyMix(currentThreat_);
}

void AudioEngine::setView(GameController::View view) {
    currentView_ = view;
    if (currentView_ != GameController::View::Game) {
        stopLoops();
    }
}

void AudioEngine::syncGameplay(const game::GameSession &session, bool paused) {
    if (!soundEnabled_ || currentView_ != GameController::View::Game || paused || session.state() != game::RunState::Running) {
        stopLoops();
        return;
    }

    ensureLoopPlayback();
    applyMix(threatForDistance(session.enemyPathDistanceToPlayer()));
}

void AudioEngine::playCue(GameController::SoundKind soundKind) {
    if (!soundEnabled_) {
        return;
    }

    switch (soundKind) {
        case GameController::SoundKind::Pickup:
            pickupCue_->play();
            break;
        case GameController::SoundKind::Teleport:
            teleportCue_->play();
            break;
        case GameController::SoundKind::LevelClear:
            levelClearCue_->play();
            break;
        case GameController::SoundKind::Defeat:
            defeatCue_->play();
            break;
    }
}

void AudioEngine::initializeAssets(const QString &dataRoot) {
    const auto audioDir = std::filesystem::path(dataRoot.toStdString()) / "generated_audio";
    std::filesystem::create_directories(audioDir);

    const auto calmPath = audioDir / "bgm_calm.wav";
    const auto tensePath = audioDir / "bgm_tense.wav";
    const auto pickupPath = audioDir / "pickup.wav";
    const auto teleportPath = audioDir / "teleport.wav";
    const auto levelClearPath = audioDir / "level_clear.wav";
    const auto defeatPath = audioDir / "defeat.wav";

    writeSynthAsset(calmPath, makeCalmLoop());
    writeSynthAsset(tensePath, makeTenseLoop());
    writeSynthAsset(pickupPath, makePickupCue());
    writeSynthAsset(teleportPath, makeTeleportCue());
    writeSynthAsset(levelClearPath, makeLevelClearCue());
    writeSynthAsset(defeatPath, makeDefeatCue());

    configureEffect(calmLoop_, QString::fromStdString(calmPath.string()), QSoundEffect::Infinite);
    configureEffect(tenseLoop_, QString::fromStdString(tensePath.string()), QSoundEffect::Infinite);
    configureEffect(pickupCue_, QString::fromStdString(pickupPath.string()));
    configureEffect(teleportCue_, QString::fromStdString(teleportPath.string()));
    configureEffect(levelClearCue_, QString::fromStdString(levelClearPath.string()));
    configureEffect(defeatCue_, QString::fromStdString(defeatPath.string()));
}

void AudioEngine::ensureLoopPlayback() {
    if (!calmLoop_->isPlaying()) {
        calmLoop_->play();
    }
    if (!tenseLoop_->isPlaying()) {
        tenseLoop_->play();
    }
}

void AudioEngine::stopLoops() {
    currentThreat_ = 0.0;
    calmLoop_->stop();
    tenseLoop_->stop();
}

void AudioEngine::applyMix(qreal targetThreat) {
    currentThreat_ += (targetThreat - currentThreat_) * 0.10;

    const qreal master = static_cast<qreal>(masterVolumePercent_) / 100.0;
    const qreal calmVolume = std::clamp(master * (0.26 - currentThreat_ * 0.10), 0.0, 1.0);
    const qreal tenseVolume = std::clamp(master * (0.015 + currentThreat_ * 0.24), 0.0, 1.0);

    const qreal enabledFactor = soundEnabled_ ? 1.0 : 0.0;

    calmLoop_->setVolume(calmVolume * enabledFactor);
    tenseLoop_->setVolume(tenseVolume * enabledFactor);
    pickupCue_->setVolume(std::clamp(master * 0.95 * enabledFactor, 0.0, 1.0));
    teleportCue_->setVolume(std::clamp(master * 0.90 * enabledFactor, 0.0, 1.0));
    levelClearCue_->setVolume(std::clamp(master * enabledFactor, 0.0, 1.0));
    defeatCue_->setVolume(std::clamp(master * 0.95 * enabledFactor, 0.0, 1.0));
}
