// TODO: move this somewhere else
#include "../hw/include/hw/sound.h"
#include "../utils/include/utils/adpcm.h"

#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <cstdlib>
#if !defined(__clang__) || 0 // lazy: too many warnings in vscode
#include <fstream>
#endif
#include <limits>
#include <vector>

namespace {

constexpr bool ENABLE_LOGGING = false;
constexpr bool ENABLE_DUMP = true;

constexpr uint32_t FOURCC(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    return (d << 24) | (c << 16) | (b << 8) | a;
}
constexpr uint32_t FOURCC(const char (&ch)[5]) {
    return FOURCC(ch[0], ch[1], ch[2], ch[3]);
}

std::vector<int16_t> load_wav(const char * path) {
    // RIFF header.
    struct RIFF {
        uint32_t riff;
        uint32_t size;
        uint32_t wave;
    };
    static_assert(sizeof(RIFF) == 12);

    // Chunk header.
    struct Chunk {
        uint32_t id;
        uint32_t size;
    };
    static_assert(sizeof(Chunk) == 8);

    // fmt chunk.
    struct Fmt : Chunk {
        uint16_t format;
        uint16_t channels;
        uint32_t rate;
        uint32_t bytes_per_sec;
        uint16_t bytes_per_block;
        uint16_t bits_per_sample;
    };
    static_assert(sizeof(Fmt) == 24);

    // Open file.
    FILE * file = fopen(path, "r");
    assert(file);

    // Read RIFF.
    RIFF riff;
    size_t red = fread(&riff, 1, sizeof(riff), file);
    assert(red == sizeof(riff));
    assert(riff.riff == FOURCC("RIFF"));
    assert(riff.wave == FOURCC("WAVE"));

    // Read fmt.
    Fmt fmt_chunk;
    red = fread(&fmt_chunk, 1, sizeof(fmt_chunk), file);
    assert(red == sizeof(fmt_chunk));
    assert(fmt_chunk.id == FOURCC("fmt "));
    assert(fmt_chunk.size == sizeof(fmt_chunk) - 8);
    assert(fmt_chunk.format == 1);
    assert(fmt_chunk.channels == 1);
    assert(fmt_chunk.rate == 32'000); static_assert(32'000 == hw::sound::HQ_SAMPLING_RATE_HZ);
    assert(fmt_chunk.bits_per_sample == 16);

    // Search for data chunk.
    Chunk data_chunk;
    while (true) {
        red = fread(&data_chunk, 1, sizeof(data_chunk), file);
        assert(red == sizeof(data_chunk));
        if (data_chunk.id == FOURCC("data")) {
            break;
        }

        // Skip it.
        fseek(file, data_chunk.size, SEEK_CUR);
    }
    assert((data_chunk.size & 1) == 0);

    // Copy out the samples.
    std::vector<int16_t> samples(data_chunk.size / 2);
    red = fread(samples.data(), 1, sizeof(int16_t) * samples.size(), file);
    assert(red == sizeof(int16_t) * samples.size());

    // Close up.
    fclose(file);

    return samples;
}

struct Encoded {
    std::vector<uint8_t> data;
    size_t num_samples;
};
Encoded encode(std::vector<int16_t> const & data) {
    constexpr auto calc_diff = utils::adpcm::Decoder::calc_diff;

    Encoded encoded;
    encoded.num_samples = data.size();
    encoded.data.reserve(data.size() / 2 + 1);

    // Brute force encoder - try every possible nibble and see which is closest.
    // This kinda works, but won't give good results because it's optimising locally not globally.
    uint32_t worst_error = 0;
    int16_t step_index = 0;
    int32_t predictor = 0;
    int byte_part = 0; // lo comes first
    for (int16_t input : data) {
        // Calculate actual diff.
        const int32_t required_diff = input - predictor;

#if USE_2_BIT_ADPCM
        constexpr uint8_t bits_per_encoding = 2;
#else
        constexpr uint8_t bits_per_encoding = 4;
#endif
        constexpr uint8_t encoded_limit = 1 << bits_per_encoding;

        // Find best encoding.
        uint8_t best_encoded = 0;
        uint32_t best_error = std::numeric_limits<uint32_t>::max();
        for (uint8_t encoded = 0; encoded < encoded_limit; encoded++) {
            int16_t tmp_idx = step_index;
            const int32_t diff = calc_diff(encoded, tmp_idx);
            const uint32_t error = std::abs(diff - required_diff);
            if (error < best_error) {
                best_error = error;
                best_encoded = encoded;
            }
        }

        // Save and apply it.
        predictor += calc_diff(best_encoded, step_index);
        switch (byte_part) {
            case 0: encoded.data.push_back(best_encoded); break;
            default: encoded.data.back() |= (best_encoded << (bits_per_encoding * byte_part)); break;
        }

        // Move to next part.
        byte_part++;
        if (byte_part * bits_per_encoding == 8) byte_part = 0;

        worst_error = std::max<uint32_t>(worst_error, std::abs(input - predictor));
        if (ENABLE_LOGGING) printf("% 6i vs % 6i - w% 6i\n", input, predictor, input - predictor);
    }
    printf("Worst: %u\n", worst_error);

    return encoded;
}

void write_header(std::string const & name) {
    // Open output.
    std::ofstream output(name + ".h", std::ios::out);
    output << std::hex;

    // Write preamble.
    output << "#include <cstdint>\n";
    output << "namespace " << name << " {\n";
    output << "extern const uint8_t data[];\n";
    output << "extern const uint32_t num_samples;\n";
    output << "} // namespace " << name << "\n";
}

void write_source(std::string const & name, Encoded const & encoded) {
    // Open output.
    std::ofstream output(name + ".cxx", std::ios::out);
    output << std::hex;

    // Write preamble.
    output << "#include \"" << name << ".h\"\n";
    output << "namespace " << name << " {\n";
    output << "const uint8_t data[] = {\n\t";

    int counter = 0;
    for (int byte : encoded.data) {
        output << "0x" << byte << ", ";
        if (++counter == 32) {
            counter = 0;
            output << "\n\t";
        }
    }

    // Write postamble.
    output << "};\n";
    output << "const uint32_t num_samples = 0x" << encoded.num_samples << ";\n";
    output << "} // namespace " << name << "\n";
}

void write_raw(std::string const & name, Encoded const & encoded) {
    utils::adpcm::Decoder decoder;
    decoder.reset(encoded.data.data(), encoded.num_samples);

    // Open output.
    FILE * output = fopen((name + ".raw").c_str(), "w");
    assert(output);

    // Process it.
    while (!decoder.finished()) {
        const int16_t sample = decoder.next();
        fwrite(&sample, sizeof(sample), 1, output);
    }

    // Close it.
    fclose(output);
}

} // namespace

int main(int argc, const char ** argv) {
    if (argc != 3) {
        printf("Usage:\n  %s <wav> <header>\n", argv[0]);
        return EXIT_FAILURE;
    }

    const char * input = argv[1];
    const char * output = argv[2];

    auto data = load_wav(input);
    auto encoded = encode(data);
    write_header(output);
    write_source(output, encoded);
    if (ENABLE_DUMP) {
        write_raw(output, encoded);
    }

    return EXIT_SUCCESS;
}
