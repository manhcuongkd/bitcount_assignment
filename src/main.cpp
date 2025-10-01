#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <chrono>
#include <iostream>

#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif

struct Options {
	std::string inputPath;   // empty means stdin
	bool countOnly = false;  // if true, do not write input to stdout
	size_t bufferSize = 8 * 1024 * 1024; // 8 MiB default
	double statIntervalSec = 0.0; // 0 disables periodic stats
};

static void print_usage(const char* argv0) {
	std::fprintf(stderr,
		"Usage: %s [--input <path>|-i <path>|-] [--count-only|-c] [--buffer-size <bytes>] [--stat-interval <sec>]\n\n",
		argv0);
	std::fprintf(stderr,
		"Options:\n"
		"  -i, --input <path>      Input file path. Omit or '-' to read from stdin.\n"
		"  -c, --count-only        Do not pass-through input; only compute and print count.\n"
		"      --buffer-size <n>   Read buffer size in bytes (default: 8388608).\n"
		"      --stat-interval <s> Print running stats to stderr every <s> seconds.\n");
}

static bool parse_size(const char* str, size_t& out) {
	char* end = nullptr;
	unsigned long long val = std::strtoull(str, &end, 10);
	if (end == str || val == 0) return false;
	// Optional suffixes: K, M, G (base 1024)
	if (*end != '\0') {
		if (end[1] != '\0') return false;
		switch (*end) {
			case 'K': case 'k': val <<= 10; break;
			case 'M': case 'm': val <<= 20; break;
			case 'G': case 'g': val <<= 30; break;
			default: return false;
		}
	}
	out = static_cast<size_t>(val);
	return true;
}

static bool parse_options(int argc, char** argv, Options& opt) {
	for (int i = 1; i < argc; ++i) {
		std::string a = argv[i];
		if (a == "-h" || a == "--help") { print_usage(argv[0]); std::exit(0); }
		else if (a == "-i" || a == "--input") {
			if (i + 1 >= argc) { std::fprintf(stderr, "Missing value for %s\n", a.c_str()); return false; }
			opt.inputPath = argv[++i];
		} else if (a == "-c" || a == "--count-only") {
			opt.countOnly = true;
		} else if (a == "--buffer-size") {
			if (i + 1 >= argc) { std::fprintf(stderr, "Missing value for --buffer-size\n"); return false; }
			size_t bs = 0; if (!parse_size(argv[++i], bs)) { std::fprintf(stderr, "Invalid --buffer-size\n"); return false; }
			if (bs < 4096) bs = 4096; opt.bufferSize = bs;
		} else if (a == "--stat-interval") {
			if (i + 1 >= argc) { std::fprintf(stderr, "Missing value for --stat-interval\n"); return false; }
			char* end = nullptr; double v = std::strtod(argv[++i], &end);
			if (end == argv[i-1] || v < 0) { std::fprintf(stderr, "Invalid --stat-interval\n"); return false; }
			opt.statIntervalSec = v;
		} else if (a == "-") {
			opt.inputPath.clear();
		} else {
			std::fprintf(stderr, "Unknown option: %s\n", a.c_str());
			return false;
		}
	}
	return true;
}

int main(int argc, char** argv) {
	Options opt;
	if (!parse_options(argc, argv, opt)) { print_usage(argv[0]); return 2; }

#ifdef _WIN32
	_setmode(_fileno(stdin), _O_BINARY);
	_setmode(_fileno(stdout), _O_BINARY);
#endif

	std::vector<unsigned char> buffer(opt.bufferSize);

	std::FILE* in = nullptr;
	if (!opt.inputPath.empty()) {
		if (opt.inputPath == "-") {
			in = stdin;
		} else {
			in = std::fopen(opt.inputPath.c_str(), "rb");
			if (!in) { std::perror("fopen"); return 1; }
		}
	} else {
		in = stdin;
	}

	std::FILE* out = stdout;

	unsigned long long transitions = 0;
	int lastBit = -1; // -1 unknown, 0 or 1 when known
	unsigned long long totalBytes = 0;

	auto startTime = std::chrono::steady_clock::now();
	auto lastStat = startTime;

	while (true) {
		size_t n = std::fread(buffer.data(), 1, buffer.size(), in);
		if (n == 0) {
			if (std::feof(in)) break;
			if (std::ferror(in)) { std::perror("fread"); return 1; }
		}
		totalBytes += n;

		// Count transitions while scanning the buffer
		for (size_t i = 0; i < n; ++i) {
			unsigned char ch = buffer[i];
			if (ch == '0' || ch == '1') {
				int bit = (ch == '1') ? 1 : 0;
				if (lastBit != -1 && bit != lastBit) {
					++transitions;
				}
				lastBit = bit;
			}
		}

		if (!opt.countOnly && n > 0) {
			size_t written = std::fwrite(buffer.data(), 1, n, out);
			if (written != n) { std::perror("fwrite"); return 1; }
		}

		if (opt.statIntervalSec > 0.0) {
			auto now = std::chrono::steady_clock::now();
			double sinceLast = std::chrono::duration<double>(now - lastStat).count();
			if (sinceLast >= opt.statIntervalSec) {
				double elapsed = std::chrono::duration<double>(now - startTime).count();
				double gb = static_cast<double>(totalBytes) / (1024.0 * 1024.0 * 1024.0);
				double gbps = gb / (elapsed > 0 ? elapsed : 1.0);
				std::fprintf(stderr, "[progress] bytes=%.0f transitions=%llu elapsed=%.1fs throughput=%.2f GiB/s\n",
					static_cast<double>(totalBytes), transitions, elapsed, gbps);
				lastStat = now;
			}
		}
	}

	// Final report
	if (opt.countOnly) {
		// Print count to stdout so it can be captured in pipelines
		std::printf("%llu\n", transitions);
	} else {
		// Avoid corrupting stream: only stderr
		std::fprintf(stderr, "[done] transitions=%llu\n", transitions);
	}

	std::fflush(out);
	return 0;
}
