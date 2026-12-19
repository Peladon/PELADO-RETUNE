#include <signalsmith-stretch/signalsmith-stretch.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <complex>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <stdexcept>
#include <vector>

namespace
{
constexpr double pi = 3.14159265358979323846;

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
                   const std::vector<float>& left,
                   const std::vector<float>& right,
                   int sampleRate)
{
    const std::uint16_t channels = 2;
    const std::uint16_t bitsPerSample = 32;
    const std::uint16_t blockAlign = channels * (bitsPerSample / 8);
    const std::uint32_t dataBytes = static_cast<std::uint32_t>(left.size() * blockAlign);
    const std::uint32_t byteRate = static_cast<std::uint32_t>(sampleRate) * blockAlign;

    std::ofstream out(path, std::ios::binary);
    if (!out)
        throw std::runtime_error("Cannot create output WAV: " + path.string());

    out.write("RIFF", 4);
    writeU32(out, 36u + dataBytes);
    out.write("WAVE", 4);
    out.write("fmt ", 4);
    writeU32(out, 16);
    writeU16(out, 3); // IEEE float
    writeU16(out, channels);
    writeU32(out, static_cast<std::uint32_t>(sampleRate));
    writeU32(out, byteRate);
    writeU16(out, blockAlign);
    writeU16(out, bitsPerSample);
    out.write("data", 4);
    writeU32(out, dataBytes);

    for (std::size_t i = 0; i < left.size(); ++i)
    {
        out.write(reinterpret_cast<const char*>(&left[i]), sizeof(float));
        out.write(reinterpret_cast<const char*>(&right[i]), sizeof(float));
    }
}

float pluck(double t, double fundamental, double decay, int harmonics)
{
    if (t < 0.0)
        return 0.0f;

    const double envelope = std::exp(-t / decay);
    double sample = 0.0;
    for (int h = 1; h <= harmonics; ++h)
    {
        const double weight = 1.0 / std::pow(static_cast<double>(h), 1.25);
        sample += weight * std::sin(2.0 * pi * fundamental * h * t);
    }
    return static_cast<float>(0.22 * envelope * sample);
}

float makeTestSample(double t)
{
    // 0.0-0.5s: silence for startup/latency inspection.
    if (t < 0.5)
        return 0.0f;

    // 0.5-2.0s: low E2 sine for low-register pitch accuracy.
    if (t < 2.0)
        return static_cast<float>(0.18 * std::sin(2.0 * pi * 82.4069 * (t - 0.5)));

    // 2.0-3.5s: A2 sine for a second pitch-accuracy reference.
    if (t < 3.5)
        return static_cast<float>(0.18 * std::sin(2.0 * pi * 110.0 * (t - 2.0)));

    // 3.5-4.5s: low E2, with a sharp pluck.
    if (t < 4.5)
        return pluck(t - 3.5, 82.4069, 0.75, 10);

    // 4.5-5.5s: A2.
    if (t < 5.5)
        return pluck(t - 4.5, 110.0, 0.65, 9);

    // 5.5-6.5s: E power chord (E2, B2, E3).
    if (t < 6.5)
    {
        const double local = t - 5.5;
        return pluck(local, 82.4069, 0.8, 7)
             + pluck(local, 123.4708, 0.8, 7)
             + pluck(local, 164.8138, 0.8, 6);
    }

    // 6.5-7.5s: repeated low-note attacks approximating palm-muted pulses.
    if (t < 7.5)
    {
        const double local = std::fmod(t - 6.5, 0.16);
        if (local > 0.105)
            return 0.0f;
        return static_cast<float>(0.28 * std::exp(-local * 28.0)
                                  * std::sin(2.0 * pi * 82.4069 * local));
    }

    // Clean bass DI-style passages matching the BACF probe.
    // No clipping, amp simulation, saturation or distortion is applied.
    if (t < 8.75)
        return pluck(t - 7.5, 30.8677, 1.55, 12); // B0
    if (t < 10.0)
        return pluck(t - 8.75, 41.2034, 1.45, 12); // E1
    if (t < 11.25)
        return pluck(t - 10.0, 55.0000, 1.35, 11); // A1
    if (t < 12.5)
        return pluck(t - 11.25, 30.8677, 1.45, 10)
             + pluck(t - 11.25, 46.2493, 1.45, 10)
             + pluck(t - 11.25, 61.7354, 1.45, 9); // B power chord

    return 0.0f;
}

double estimateSpectralPeakFrequency(const std::vector<float>& signal,
                                          int sampleRate,
                                          double startSeconds,
                                          double endSeconds,
                                          double expectedFrequency)
{
    const int start = std::max(0, static_cast<int>(startSeconds * sampleRate));
    const int end = std::min(static_cast<int>(signal.size()),
                             static_cast<int>(endSeconds * sampleRate));
    const int count = end - start;
    if (count < 1024 || expectedFrequency <= 0.0)
        return 0.0;

    std::size_t fftSize = 1;
    while (fftSize < static_cast<std::size_t>(count))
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

    // In-place radix-2 FFT.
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
    const int minBin = std::max(1, static_cast<int>(
        std::floor(expectedFrequency * 0.70 / binHz)));
    const int maxBin = std::min(static_cast<int>(fftSize / 2) - 1,
        static_cast<int>(std::ceil(expectedFrequency * 1.30 / binHz)));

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

    // Parabolic interpolation around the peak improves sub-bin frequency accuracy.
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

} // namespace

int main(int argc, char** argv)
{
    try
    {
        const int sampleRate = argc > 1 ? std::stoi(argv[1]) : 44100;
        const double blockMs = argc > 2 ? std::stod(argv[2]) : 20.0;
        const float semitones = argc > 3 ? std::stof(argv[3]) : -12.0f;
        const bool splitComputation = argc > 4 ? std::stoi(argv[4]) != 0 : false;
        const std::filesystem::path outputPath =
            argc > 5 ? argv[5] : "retune_stretch_probe.wav";
        const float windowAsymmetry = argc > 6 ? std::stof(argv[6]) : 0.0f;

        if (sampleRate != 44100 && sampleRate != 48000)
            throw std::runtime_error("Sample rate must be 44100 or 48000 Hz.");
        if (blockMs < 8.0 || blockMs > 120.0)
            throw std::runtime_error("Block duration must be between 8 and 120 ms.");
        if (semitones < -12.0f || semitones > 12.0f)
            throw std::runtime_error("Transpose must be between -12 and +12 semitones.");

        const int blockSamples = std::max(64, static_cast<int>(std::lround(sampleRate * blockMs / 1000.0)));
        const int intervalSamples = std::max(16, blockSamples / 4);
        constexpr int channels = 2;
        constexpr double durationSeconds = 13.0;
        const int totalSamples = static_cast<int>(sampleRate * durationSeconds);

        signalsmith::stretch::SignalsmithStretch<float> stretch(0x524554554e45);
        stretch.configure(channels, blockSamples, intervalSamples, splitComputation);
        stretch.setWindowAsymmetry(windowAsymmetry);
        stretch.setTransposeSemitones(semitones);

        // Use Signalsmith's exact() helper for the accuracy reference. It performs
        // the documented output pre-roll, process pass, and tail flush so the
        // measured audio is aligned to the start/end of the source signal.
        std::vector<float> inputL(static_cast<std::size_t>(totalSamples));
        std::vector<float> inputR(static_cast<std::size_t>(totalSamples));
        std::vector<float> renderedL(static_cast<std::size_t>(totalSamples));
        std::vector<float> renderedR(static_cast<std::size_t>(totalSamples));
        std::array<const float*, channels> inputPointers{};
        std::array<float*, channels> outputPointers{};

        for (int i = 0; i < totalSamples; ++i)
        {
            const double t = static_cast<double>(i) / sampleRate;
            const float s = makeTestSample(t);
            inputL[static_cast<std::size_t>(i)] = s;
            inputR[static_cast<std::size_t>(i)] = s;
        }

        inputPointers = { inputL.data(), inputR.data() };
        outputPointers = { renderedL.data(), renderedR.data() };

        const auto begin = std::chrono::steady_clock::now();
        const bool rendered = stretch.exact(inputPointers.data(), totalSamples,
                                            outputPointers.data(), totalSamples);
        const auto end = std::chrono::steady_clock::now();
        if (!rendered)
            throw std::runtime_error("Signalsmith exact() could not render this test buffer.");

        writeFloatWav(outputPath, renderedL, renderedR, sampleRate);

        // Measure two steady guitar-register tones, away from segment boundaries.
        const double transposeFactor = std::pow(2.0, static_cast<double>(semitones) / 12.0);
        const double expectedLowE = 82.4069 * transposeFactor;
        const double measuredLowE =
            estimateSpectralPeakFrequency(renderedL, sampleRate, 0.80, 1.70, expectedLowE);
        const double lowEErrorCents = measuredLowE > 0.0
            ? 1200.0 * std::log2(measuredLowE / expectedLowE) : 9999.0;

        const double expectedA = 110.0 * transposeFactor;
        const double measuredA =
            estimateSpectralPeakFrequency(renderedL, sampleRate, 2.30, 3.20, expectedA);
        const double aErrorCents = measuredA > 0.0
            ? 1200.0 * std::log2(measuredA / expectedA) : 9999.0;

        const double expectedBassB = 30.8677 * transposeFactor;
        const double measuredBassB =
            estimateSpectralPeakFrequency(renderedL, sampleRate, 7.80, 8.55, expectedBassB);
        const double bassBErrorCents = measuredBassB > 0.0
            ? 1200.0 * std::log2(measuredBassB / expectedBassB) : 9999.0;

        const double expectedBassE = 41.2034 * transposeFactor;
        const double measuredBassE =
            estimateSpectralPeakFrequency(renderedL, sampleRate, 9.05, 9.80, expectedBassE);
        const double bassEErrorCents = measuredBassE > 0.0
            ? 1200.0 * std::log2(measuredBassE / expectedBassE) : 9999.0;

        const double expectedBassA = 55.0 * transposeFactor;
        const double measuredBassA =
            estimateSpectralPeakFrequency(renderedL, sampleRate, 10.30, 11.05, expectedBassA);
        const double bassAErrorCents = measuredBassA > 0.0
            ? 1200.0 * std::log2(measuredBassA / expectedBassA) : 9999.0;

        const double elapsedMs =
            std::chrono::duration<double, std::milli>(end - begin).count();
        const double realtimePercent = 100.0 * elapsedMs / (durationSeconds * 1000.0);

        std::cout << "Input: clean DI-style synthetic guitar and bass; no clipping, amp or distortion\n"
                  << "Output: " << outputPath.string() << "\n"
                  << "Sample rate: " << sampleRate << " Hz\n"
                  << "Block: " << blockSamples << " samples ("
                  << (1000.0 * blockSamples / sampleRate) << " ms)\n"
                  << "Interval: " << intervalSamples << " samples\n"
                  << "Transpose: " << semitones << " semitones\n"
                  << "Window asymmetry: " << windowAsymmetry << "\n"
                  << "Low E2 pitch expected: " << expectedLowE << " Hz\n"
                  << "Low E2 pitch measured: " << measuredLowE << " Hz\n"
                  << "Low E2 pitch error: " << lowEErrorCents << " cents\n"
                  << "A2 pitch expected: " << expectedA << " Hz\n"
                  << "A2 pitch measured: " << measuredA << " Hz\n"
                  << "A2 pitch error: " << aErrorCents << " cents\n"
                  << "Bass B0 pitch expected: " << expectedBassB << " Hz\n"
                  << "Bass B0 pitch measured: " << measuredBassB << " Hz\n"
                  << "Bass B0 pitch error: " << bassBErrorCents << " cents\n"
                  << "Bass E1 pitch expected: " << expectedBassE << " Hz\n"
                  << "Bass E1 pitch measured: " << measuredBassE << " Hz\n"
                  << "Bass E1 pitch error: " << bassEErrorCents << " cents\n"
                  << "Bass A1 pitch expected: " << expectedBassA << " Hz\n"
                  << "Bass A1 pitch measured: " << measuredBassA << " Hz\n"
                  << "Bass A1 pitch error: " << bassAErrorCents << " cents\n"
                  << "Split computation: " << (splitComputation ? "on" : "off") << "\n"
                  << "Input latency: " << stretch.inputLatency() << " samples\n"
                  << "Output latency: " << stretch.outputLatency() << " samples\n"
                  << "Reported algorithmic latency: "
                  << (stretch.inputLatency() + stretch.outputLatency()) << " samples ("
                  << (1000.0 * (stretch.inputLatency() + stretch.outputLatency()) / sampleRate)
                  << " ms)\n"
                  << "Offline processing time: " << elapsedMs << " ms\n"
                  << "Offline processing load estimate: " << realtimePercent << "% of one core\n";
        return 0;
    }
    catch (const std::exception& e)
    {
        std::cerr << "RE-TUNE Stretch probe error: " << e.what() << "\n";
        return 1;
    }
}
