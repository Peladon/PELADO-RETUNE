#include <q/fx/bacf_pitch_shifter.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <complex>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <numbers>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
constexpr double pi = std::numbers::pi_v<double>;

void writeU16(std::ofstream& out, std::uint16_t value)
{
    out.put(static_cast<char>(value & 0xff));
    out.put(static_cast<char>((value >> 8) & 0xff));
}

void writeU32(std::ofstream& out, std::uint32_t value)
{
    writeU16(out, static_cast<std::uint16_t>(value & 0xffff));
    writeU16(out, static_cast<std::uint16_t>(value >> 16));
}

void writeFloatWav(const std::filesystem::path& path,
                   const std::vector<float>& audio,
                   int sampleRate)
{
    constexpr std::uint16_t channels = 2;
    constexpr std::uint16_t bitsPerSample = 32;
    constexpr std::uint16_t blockAlign = channels * (bitsPerSample / 8);
    const auto dataBytes = static_cast<std::uint32_t>(audio.size() * blockAlign);
    const auto byteRate = static_cast<std::uint32_t>(sampleRate) * blockAlign;

    std::ofstream out(path, std::ios::binary);
    if (!out)
        throw std::runtime_error("Cannot create WAV: " + path.string());

    out.write("RIFF", 4);
    writeU32(out, 36u + dataBytes);
    out.write("WAVEfmt ", 8);
    writeU32(out, 16);
    writeU16(out, 3);
    writeU16(out, channels);
    writeU32(out, static_cast<std::uint32_t>(sampleRate));
    writeU32(out, byteRate);
    writeU16(out, blockAlign);
    writeU16(out, bitsPerSample);
    out.write("data", 4);
    writeU32(out, dataBytes);

    for (float sample : audio)
    {
        out.write(reinterpret_cast<const char*>(&sample), sizeof(float));
        out.write(reinterpret_cast<const char*>(&sample), sizeof(float));
    }
}

float pluck(double t, double frequency, double decay, int harmonics)
{
    if (t < 0.0)
        return 0.0f;

    const double envelope = std::exp(-t / decay);
    double value = 0.0;
    for (int h = 1; h <= harmonics; ++h)
    {
        const double weight = 1.0 / std::pow(static_cast<double>(h), 1.15);
        value += weight * std::sin(2.0 * pi * frequency * h * t);
    }
    return static_cast<float>(0.16 * envelope * value);
}

float chord(double t, const std::vector<double>& notes, double decay, int harmonics)
{
    double value = 0.0;
    for (double note : notes)
        value += pluck(t, note, decay, harmonics);
    return static_cast<float>(value / std::max<std::size_t>(1, notes.size()));
}

float strummedChord(double t, const std::vector<double>& notes,
                     double spacing, double decay, int harmonics)
{
    double value = 0.0;
    for (std::size_t i = 0; i < notes.size(); ++i)
        value += pluck(t - spacing * static_cast<double>(i), notes[i], decay, harmonics);
    return static_cast<float>(value / std::max<std::size_t>(1, notes.size()));
}

float makeSample(double t)
{
    if (t < 0.25)
        return 0.0f;

    if (t < 1.50)
        return pluck(t - 0.25, 82.4069, 1.4, 10);

    if (t < 2.75)
        return pluck(t - 1.50, 110.0, 1.2, 9);

    if (t < 4.00)
        return chord(t - 2.75, {82.4069, 123.4708, 164.8138}, 1.25, 8);

    if (t < 5.25)
        return chord(t - 4.00,
            {82.4069, 123.4708, 164.8138, 207.6523, 246.9417, 329.6276},
            1.25, 7);

    if (t < 6.50)
        return chord(t - 5.25,
            {98.0000, 123.4708, 146.8324, 196.0000, 246.9417, 293.6648},
            1.20, 7);

    if (t < 7.50)
    {
        const double local = std::fmod(t - 6.50, 0.16);
        if (local > 0.105)
            return 0.0f;
        return static_cast<float>(0.25 * std::exp(-local * 28.0)
            * std::sin(2.0 * pi * 82.4069 * local));
    }

    // Clean bass DI-style passages: low B0, E1, A1 and a B power chord.
    // No clipping, amp simulation, saturation or distortion is applied.
    if (t < 8.75)
        return pluck(t - 7.50, 30.8677, 1.55, 12); // B0, 5-string low B
    if (t < 10.00)
        return pluck(t - 8.75, 41.2034, 1.45, 12); // E1
    if (t < 11.25)
        return pluck(t - 10.00, 55.0000, 1.35, 11); // A1
    if (t < 12.50)
        return chord(t - 11.25, {30.8677, 46.2493, 61.7354}, 1.45, 10); // Bass B power chord

    // Metal-guitar DI passages: Drop-D and low-B power chords, followed by
    // repeated palm-muted attacks. These remain clean and unclipped.
    if (t < 13.75)
        return chord(t - 12.50, {73.4162, 110.0000, 146.8324}, 1.10, 9); // D2/A2/D3
    if (t < 15.00)
        return chord(t - 13.75, {61.7354, 92.4986, 123.4708}, 1.10, 9); // B1/F#2/B2

    if (t < 16.00)
    {
        const double local = std::fmod(t - 15.00, 0.14);
        if (local > 0.075)
            return 0.0f;
        return pluck(local, 73.4162, 0.045, 8); // Repeated palm-muted D2
    }

    if (t < 17.00)
    {
        const double local = std::fmod(t - 16.00, 0.18);
        if (local > 0.085)
            return 0.0f;
        return pluck(local, 61.7354, 0.050, 8); // Repeated palm-muted B1
    }

    // Slightly staggered clean strums: 2.5 ms between strings, as a real pick
    // sweep would produce. This tests repeated transient detection in chords.
    if (t < 18.50)
        return strummedChord(t - 17.00,
            {82.4069, 123.4708, 164.8138, 207.6523, 246.9417, 329.6276},
            0.0025, 1.20, 7); // Strummed open E
    if (t < 20.00)
        return strummedChord(t - 18.50,
            {98.0000, 123.4708, 146.8324, 196.0000, 246.9417, 293.6648},
            0.0025, 1.15, 7); // Strummed open G

    return 0.0f;
}

double estimatePeak(const std::vector<float>& signal, int sampleRate,
                    double startSeconds, double endSeconds, double expectedHz)
{
    const int start = std::max(0, static_cast<int>(startSeconds * sampleRate));
    const int end = std::min(static_cast<int>(signal.size()),
                             static_cast<int>(endSeconds * sampleRate));
    const int count = end - start;
    if (count < 1024 || expectedHz <= 0.0)
        return 0.0;

    std::size_t fftSize = 1;
    while (fftSize < static_cast<std::size_t>(count * 4))
        fftSize <<= 1;

    std::vector<std::complex<double>> spectrum(fftSize);
    double mean = 0.0;
    for (int i = start; i < end; ++i)
        mean += signal[static_cast<std::size_t>(i)];
    mean /= count;

    for (int i = 0; i < count; ++i)
    {
        const double window = 0.5 - 0.5 * std::cos(2.0 * pi * i / (count - 1));
        spectrum[static_cast<std::size_t>(i)] =
            (static_cast<double>(signal[static_cast<std::size_t>(start + i)]) - mean) * window;
    }

    for (std::size_t i = 1, j = 0; i < fftSize; ++i)
    {
        std::size_t bit = fftSize >> 1;
        for (; j & bit; bit >>= 1)
            j ^= bit;
        j ^= bit;
        if (i < j)
            std::swap(spectrum[i], spectrum[j]);
    }

    for (std::size_t length = 2; length <= fftSize; length <<= 1)
    {
        const double angle = -2.0 * pi / static_cast<double>(length);
        const std::complex<double> root(std::cos(angle), std::sin(angle));
        for (std::size_t base = 0; base < fftSize; base += length)
        {
            std::complex<double> factor(1.0, 0.0);
            const std::size_t half = length >> 1;
            for (std::size_t j = 0; j < half; ++j)
            {
                const auto even = spectrum[base + j];
                const auto odd = spectrum[base + j + half] * factor;
                spectrum[base + j] = even + odd;
                spectrum[base + j + half] = even - odd;
                factor *= root;
            }
        }
    }

    const double binHz = static_cast<double>(sampleRate) / fftSize;
    const int minBin = std::max(1, static_cast<int>(std::floor(expectedHz * 0.88 / binHz)));
    const int maxBin = std::min(static_cast<int>(fftSize / 2) - 1,
        static_cast<int>(std::ceil(expectedHz * 1.12 / binHz)));

    int peakBin = minBin;
    double peakMagnitude = 0.0;
    for (int bin = minBin; bin <= maxBin; ++bin)
    {
        const double magnitude = std::norm(spectrum[static_cast<std::size_t>(bin)]);
        if (magnitude > peakMagnitude)
        {
            peakMagnitude = magnitude;
            peakBin = bin;
        }
    }

    const double left = std::log(std::max(1.0e-30,
        std::norm(spectrum[static_cast<std::size_t>(peakBin - 1)])));
    const double centre = std::log(std::max(1.0e-30,
        std::norm(spectrum[static_cast<std::size_t>(peakBin)])));
    const double right = std::log(std::max(1.0e-30,
        std::norm(spectrum[static_cast<std::size_t>(peakBin + 1)])));
    const double denominator = left - 2.0 * centre + right;
    const double offset = std::abs(denominator) > 1.0e-20
        ? 0.5 * (left - right) / denominator : 0.0;
    return (static_cast<double>(peakBin) + offset) * binHz;
}

double findStablePitchTime(const std::vector<float>& audio, int sampleRate,
                            double attackSeconds, double endSeconds,
                            double expectedHz, double toleranceCents)
{
    constexpr double windowSeconds = 0.100;
    constexpr double hopSeconds = 0.005;
    constexpr int requiredWindows = 3;
    int consecutive = 0;

    for (double start = attackSeconds; start + windowSeconds <= endSeconds;
         start += hopSeconds)
    {
        const double measured = estimatePeak(audio, sampleRate, start,
                                             start + windowSeconds, expectedHz);
        const double cents = measured > 0.0
            ? 1200.0 * std::log2(measured / expectedHz) : 9999.0;

        if (std::abs(cents) <= toleranceCents)
        {
            if (++consecutive >= requiredWindows)
                return start - attackSeconds - (requiredWindows - 1) * hopSeconds;
        }
        else
        {
            consecutive = 0;
        }
    }

    return -1.0;
}

void reportPitch(const char* label, const std::vector<float>& audio, int sampleRate,
                 double start, double end, double inputHz, double ratio)
{
    const double expected = inputHz * ratio;
    const double measured = estimatePeak(audio, sampleRate, start, end, expected);
    const double cents = measured > 0.0
        ? 1200.0 * std::log2(measured / expected) : 9999.0;
    std::cout << label << ": expected " << expected << " Hz, measured "
              << measured << " Hz, error " << cents << " cents\n";
}
} // namespace

int main(int argc, char** argv)
{
    try
    {
        const int sampleRate = argc > 1 ? std::stoi(argv[1]) : 48000;
        const float semitones = argc > 2 ? std::stof(argv[2]) : -12.0f;
        const double maxLatencyMs = argc > 3 ? std::stod(argv[3]) : 10.0;
        const std::filesystem::path outputPath =
            argc > 4 ? argv[4] : "retune_bacf_probe.wav";

        if (sampleRate != 44100 && sampleRate != 48000)
            throw std::runtime_error("Sample rate must be 44100 or 48000 Hz.");
        if (semitones < -12.0f || semitones > 12.0f)
            throw std::runtime_error("Transpose must be between -12 and +12.");
        if (maxLatencyMs < 0.0 || maxLatencyMs > 50.0)
            throw std::runtime_error("Maximum latency must be between 0 and 50 ms.");

        constexpr double durationSeconds = 20.0;
        const int totalSamples = static_cast<int>(sampleRate * durationSeconds);
        const float ratio = std::pow(2.0f, semitones / 12.0f);
        std::vector<float> input(static_cast<std::size_t>(totalSamples));
        std::vector<float> output(static_cast<std::size_t>(totalSamples));

        for (int i = 0; i < totalSamples; ++i)
            input[static_cast<std::size_t>(i)] =
                makeSample(static_cast<double>(i) / sampleRate);

        cycfi::q::bacf_pitch_shifter left{static_cast<float>(sampleRate),
            cycfi::q::duration{maxLatencyMs / 1000.0}};
        cycfi::q::bacf_pitch_shifter right{static_cast<float>(sampleRate),
            cycfi::q::duration{maxLatencyMs / 1000.0}};

        const auto begin = std::chrono::steady_clock::now();
        for (int i = 0; i < totalSamples; ++i)
        {
            const float x = input[static_cast<std::size_t>(i)];
            const float l = left(x, ratio);
            const float r = right(x, ratio);
            output[static_cast<std::size_t>(i)] = 0.5f * (l + r);
        }
        const auto end = std::chrono::steady_clock::now();

        writeFloatWav(outputPath, output, sampleRate);

        const double elapsedMs =
            std::chrono::duration<double, std::milli>(end - begin).count();
        const double realtimePercent = 100.0 * elapsedMs / (durationSeconds * 1000.0);

        std::cout << "Input: clean DI-style synthetic guitar and bass; no clipping, amp or distortion\n"
                  << "Sample rate: " << sampleRate << " Hz\n"
                  << "Transpose: " << semitones << " semitones (ratio " << ratio << ")\n"
                  << "Configured max latency: " << maxLatencyMs << " ms\n"
                  << "Reported attack latency: " << (1000.0 * left.latency() / sampleRate)
                  << " ms\n"
                  << "Offline processing time: " << elapsedMs << " ms\n"
                  << "Offline processing load estimate: " << realtimePercent
                  << "% of one core (not a real-time DAW measurement)\n"
                  << "Output: " << outputPath.string() << "\n";

        reportPitch("Low E2", output, sampleRate, 0.55, 1.30, 82.4069, ratio);
        const double e2LockMs = findStablePitchTime(
            output, sampleRate, 0.25, 1.45, 82.4069 * ratio, 20.0);
        std::cout << "Low E2 time to stable pitch (100 ms windows, 3 consecutive, +/-20 cents): "
                  << (e2LockMs >= 0.0 ? e2LockMs * 1000.0 : -1.0)
                  << " ms after attack (analysis estimate)\\n";
        reportPitch("A2", output, sampleRate, 1.80, 2.45, 110.0, ratio);
        reportPitch("E power chord E2", output, sampleRate, 3.05, 3.70, 82.4069, ratio);
        reportPitch("E power chord B2", output, sampleRate, 3.05, 3.70, 123.4708, ratio);
        reportPitch("E power chord E3", output, sampleRate, 3.05, 3.70, 164.8138, ratio);

        reportPitch("Open E low E2", output, sampleRate, 4.30, 4.95, 82.4069, ratio);
        reportPitch("Open E B2", output, sampleRate, 4.30, 4.95, 123.4708, ratio);
        reportPitch("Open E E3", output, sampleRate, 4.30, 4.95, 164.8138, ratio);
        reportPitch("Open E G#3", output, sampleRate, 4.30, 4.95, 207.6523, ratio);
        reportPitch("Open E B3", output, sampleRate, 4.30, 4.95, 246.9417, ratio);
        reportPitch("Open E E4", output, sampleRate, 4.30, 4.95, 329.6276, ratio);

        reportPitch("Open G low G2", output, sampleRate, 5.55, 6.20, 98.0, ratio);
        reportPitch("Open G B2", output, sampleRate, 5.55, 6.20, 123.4708, ratio);
        reportPitch("Open G D3", output, sampleRate, 5.55, 6.20, 146.8324, ratio);
        reportPitch("Open G G3", output, sampleRate, 5.55, 6.20, 196.0, ratio);
        reportPitch("Open G B3", output, sampleRate, 5.55, 6.20, 246.9417, ratio);
        reportPitch("Open G D4", output, sampleRate, 5.55, 6.20, 293.6648, ratio);
        reportPitch("Bass low B0", output, sampleRate, 7.80, 8.55, 30.8677, ratio);
        reportPitch("Bass E1", output, sampleRate, 9.05, 9.80, 41.2034, ratio);
        reportPitch("Bass A1", output, sampleRate, 10.30, 11.05, 55.0000, ratio);
        reportPitch("Bass B chord B0", output, sampleRate, 11.55, 12.30, 30.8677, ratio);
        reportPitch("Bass B chord F#1", output, sampleRate, 11.55, 12.30, 46.2493, ratio);

        reportPitch("Drop-D power chord D2", output, sampleRate, 12.80, 13.45, 73.4162, ratio);
        reportPitch("Drop-D power chord A2", output, sampleRate, 12.80, 13.45, 110.0000, ratio);
        reportPitch("Drop-D power chord D3", output, sampleRate, 12.80, 13.45, 146.8324, ratio);
        reportPitch("Low-B guitar power chord B1", output, sampleRate, 14.05, 14.70, 61.7354, ratio);
        reportPitch("Low-B guitar power chord F#2", output, sampleRate, 14.05, 14.70, 92.4986, ratio);
        reportPitch("Low-B guitar power chord B2", output, sampleRate, 14.05, 14.70, 123.4708, ratio);
        reportPitch("Strummed open E G#3", output, sampleRate, 17.70, 18.30, 207.6523, ratio);
        reportPitch("Strummed open E B3", output, sampleRate, 17.70, 18.30, 246.9417, ratio);
        reportPitch("Strummed open G B2", output, sampleRate, 19.20, 19.80, 123.4708, ratio);
        reportPitch("Strummed open G D3", output, sampleRate, 19.20, 19.80, 146.8324, ratio);
        // Palm-muted bursts are retained in the WAV for transient listening;
        // their short duration is not suitable for this FFT pitch estimator.

        return 0;
    }
    catch (const std::exception& e)
    {
        std::cerr << "RE-TUNE BACF probe error: " << e.what() << "\n";
        return 1;
    }
}
