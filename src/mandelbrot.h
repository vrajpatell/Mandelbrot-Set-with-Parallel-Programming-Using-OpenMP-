#ifndef MANDELBROT_H
#define MANDELBROT_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    MANDELBROT_MODE_SERIAL = 0,
    MANDELBROT_MODE_PARALLEL = 1
} MandelbrotMode;

typedef enum {
    MANDELBROT_SCHEDULE_STATIC = 0,
    MANDELBROT_SCHEDULE_DYNAMIC = 1,
    MANDELBROT_SCHEDULE_GUIDED = 2
} MandelbrotSchedule;

typedef struct {
    int width;
    int height;
    int max_iterations;
    int threads;
    int chunk_size;
    MandelbrotMode mode;
    MandelbrotSchedule schedule;
    const char *output_path;
} MandelbrotConfig;

typedef struct {
    double execution_time_seconds;
    int width;
    int height;
    int max_iterations;
    int threads_used;
    MandelbrotMode mode;
    MandelbrotSchedule schedule;
    int chunk_size;
} MandelbrotResult;

const char *mandelbrot_mode_to_string(MandelbrotMode mode);
const char *mandelbrot_schedule_to_string(MandelbrotSchedule schedule);

int mandelbrot_generate_image(const MandelbrotConfig *config, MandelbrotResult *result, char *error_buffer, size_t error_buffer_size);

#ifdef __cplusplus
}
#endif

#endif
