#include "mandelbrot.h"

#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void print_usage(const char *program_name) {
    printf("Usage: %s [options]\n", program_name);
    printf("Options:\n");
    printf("  --width <int>            Image width in pixels (default: 1200)\n");
    printf("  --height <int>           Image height in pixels (default: 800)\n");
    printf("  --max-iterations <int>   Escape iterations per pixel (default: 1000)\n");
    printf("  --threads <int>          Thread count for parallel mode (default: 4)\n");
    printf("  --output <path>          Output PPM file path (default: output/mandelbrot.ppm)\n");
    printf("  --mode <serial|parallel> Execution mode (default: parallel)\n");
    printf("  --schedule <type>        OpenMP schedule: static|dynamic|guided (default: dynamic)\n");
    printf("  --chunk-size <int>       Chunk size for OpenMP schedule (default: 8)\n");
    printf("  --json                   Emit one-line JSON summary for scripting/web integration\n");
    printf("  --help                   Show this help message\n");
}

static int parse_mode(const char *value, MandelbrotMode *mode) {
    if (strcmp(value, "serial") == 0) {
        *mode = MANDELBROT_MODE_SERIAL;
        return 1;
    }
    if (strcmp(value, "parallel") == 0) {
        *mode = MANDELBROT_MODE_PARALLEL;
        return 1;
    }
    return 0;
}

static int parse_schedule(const char *value, MandelbrotSchedule *schedule) {
    if (strcmp(value, "static") == 0) {
        *schedule = MANDELBROT_SCHEDULE_STATIC;
        return 1;
    }
    if (strcmp(value, "dynamic") == 0) {
        *schedule = MANDELBROT_SCHEDULE_DYNAMIC;
        return 1;
    }
    if (strcmp(value, "guided") == 0) {
        *schedule = MANDELBROT_SCHEDULE_GUIDED;
        return 1;
    }
    return 0;
}

int main(int argc, char **argv) {
    MandelbrotConfig config = {
        .width = 1200,
        .height = 800,
        .max_iterations = 1000,
        .threads = 4,
        .chunk_size = 8,
        .mode = MANDELBROT_MODE_PARALLEL,
        .schedule = MANDELBROT_SCHEDULE_DYNAMIC,
        .output_path = "output/mandelbrot.ppm"
    };

    int emit_json = 0;

    static struct option options[] = {
        {"width", required_argument, NULL, 1},
        {"height", required_argument, NULL, 2},
        {"max-iterations", required_argument, NULL, 3},
        {"threads", required_argument, NULL, 4},
        {"output", required_argument, NULL, 5},
        {"mode", required_argument, NULL, 6},
        {"schedule", required_argument, NULL, 7},
        {"chunk-size", required_argument, NULL, 8},
        {"json", no_argument, NULL, 9},
        {"help", no_argument, NULL, 10},
        {0, 0, 0, 0}
    };

    while (1) {
        int option_index = 0;
        int option = getopt_long(argc, argv, "", options, &option_index);
        if (option == -1) {
            break;
        }

        switch (option) {
            case 1:
                config.width = atoi(optarg);
                break;
            case 2:
                config.height = atoi(optarg);
                break;
            case 3:
                config.max_iterations = atoi(optarg);
                break;
            case 4:
                config.threads = atoi(optarg);
                break;
            case 5:
                config.output_path = optarg;
                break;
            case 6:
                if (!parse_mode(optarg, &config.mode)) {
                    fprintf(stderr, "Invalid --mode value: %s\n", optarg);
                    return 1;
                }
                break;
            case 7:
                if (!parse_schedule(optarg, &config.schedule)) {
                    fprintf(stderr, "Invalid --schedule value: %s\n", optarg);
                    return 1;
                }
                break;
            case 8:
                config.chunk_size = atoi(optarg);
                break;
            case 9:
                emit_json = 1;
                break;
            case 10:
                print_usage(argv[0]);
                return 0;
            default:
                print_usage(argv[0]);
                return 1;
        }
    }

    char error_buffer[256] = {0};
    MandelbrotResult result = {0};

    if (!mandelbrot_generate_image(&config, &result, error_buffer, sizeof(error_buffer))) {
        fprintf(stderr, "Generation failed: %s\n", error_buffer[0] ? error_buffer : "unknown error");
        return 1;
    }

    if (emit_json) {
        printf("{\"status\":\"ok\",\"output\":\"%s\",\"execution_time_seconds\":%.6f,\"mode\":\"%s\",\"threads\":%d,\"width\":%d,\"height\":%d,\"max_iterations\":%d,\"schedule\":\"%s\",\"chunk_size\":%d}\n",
               config.output_path,
               result.execution_time_seconds,
               mandelbrot_mode_to_string(result.mode),
               result.threads_used,
               result.width,
               result.height,
               result.max_iterations,
               mandelbrot_schedule_to_string(result.schedule),
               result.chunk_size);
    } else {
        printf("Mandelbrot generation complete.\n");
        printf("  Output      : %s\n", config.output_path);
        printf("  Mode        : %s\n", mandelbrot_mode_to_string(result.mode));
        printf("  Threads     : %d\n", result.threads_used);
        printf("  Resolution  : %d x %d\n", result.width, result.height);
        printf("  Iterations  : %d\n", result.max_iterations);
        printf("  Schedule    : %s\n", mandelbrot_schedule_to_string(result.schedule));
        printf("  Chunk size  : %d\n", result.chunk_size);
        printf("  Time (sec)  : %.6f\n", result.execution_time_seconds);
    }

    return 0;
}
