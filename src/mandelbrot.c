#include "mandelbrot.h"

#include <omp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct {
    long double real;
    long double imaginary;
} Complex;

typedef unsigned char RGBPixel[3];
static const unsigned char MAX_RGB_VAL = 255;

static void set_error(char *error_buffer, size_t error_buffer_size, const char *message) {
    if (error_buffer != NULL && error_buffer_size > 0) {
        snprintf(error_buffer, error_buffer_size, "%s", message);
    }
}

const char *mandelbrot_mode_to_string(MandelbrotMode mode) {
    return mode == MANDELBROT_MODE_PARALLEL ? "parallel" : "serial";
}

const char *mandelbrot_schedule_to_string(MandelbrotSchedule schedule) {
    switch (schedule) {
        case MANDELBROT_SCHEDULE_DYNAMIC:
            return "dynamic";
        case MANDELBROT_SCHEDULE_GUIDED:
            return "guided";
        case MANDELBROT_SCHEDULE_STATIC:
        default:
            return "static";
    }
}

static omp_sched_t to_omp_schedule(MandelbrotSchedule schedule) {
    switch (schedule) {
        case MANDELBROT_SCHEDULE_DYNAMIC:
            return omp_sched_dynamic;
        case MANDELBROT_SCHEDULE_GUIDED:
            return omp_sched_guided;
        case MANDELBROT_SCHEDULE_STATIC:
        default:
            return omp_sched_static;
    }
}

/*
 * We precompute a color lookup table indexed by escape iteration.
 * This avoids repeated floating-point color math inside the hot pixel loop.
 */
static void build_color_lut(RGBPixel *colors, int max_iterations) {
#pragma omp parallel for
    for (int i = 0; i < max_iterations; i++) {
        double t = (double) i / (double) max_iterations;
        colors[i][0] = (unsigned char) (9.0 * (1.0 - t) * t * t * t * MAX_RGB_VAL);
        colors[i][1] = (unsigned char) (15.0 * (1.0 - t) * (1.0 - t) * t * t * MAX_RGB_VAL);
        colors[i][2] = (unsigned char) (8.5 * (1.0 - t) * (1.0 - t) * (1.0 - t) * t * MAX_RGB_VAL);
    }

    colors[max_iterations][0] = MAX_RGB_VAL;
    colors[max_iterations][1] = MAX_RGB_VAL;
    colors[max_iterations][2] = MAX_RGB_VAL;
}

static int write_ppm(const char *output_path, const RGBPixel *pixels, int width, int height, char *error_buffer, size_t error_buffer_size) {
    FILE *file = fopen(output_path, "wb");
    if (file == NULL) {
        set_error(error_buffer, error_buffer_size, "Failed to open output file for writing.");
        return 0;
    }

    fprintf(file, "P6\n%d %d\n%d\n", width, height, MAX_RGB_VAL);
    size_t pixel_count = (size_t) width * (size_t) height;
    size_t written = fwrite(pixels, sizeof(RGBPixel), pixel_count, file);
    fclose(file);

    if (written != pixel_count) {
        set_error(error_buffer, error_buffer_size, "Failed to write full image data to output file.");
        return 0;
    }

    return 1;
}

int mandelbrot_generate_image(const MandelbrotConfig *config, MandelbrotResult *result, char *error_buffer, size_t error_buffer_size) {
    if (config == NULL || result == NULL) {
        set_error(error_buffer, error_buffer_size, "Invalid null pointer passed to mandelbrot_generate_image.");
        return 0;
    }

    if (config->width <= 0 || config->height <= 0 || config->max_iterations <= 0) {
        set_error(error_buffer, error_buffer_size, "Width, height, and max iterations must be positive integers.");
        return 0;
    }

    if (config->mode == MANDELBROT_MODE_PARALLEL && config->threads <= 0) {
        set_error(error_buffer, error_buffer_size, "Thread count must be positive in parallel mode.");
        return 0;
    }

    size_t pixel_count = (size_t) config->width * (size_t) config->height;
    RGBPixel *pixels = (RGBPixel *) malloc(sizeof(RGBPixel) * pixel_count);
    RGBPixel *colors = (RGBPixel *) malloc(sizeof(RGBPixel) * (size_t) (config->max_iterations + 1));

    if (pixels == NULL || colors == NULL) {
        free(pixels);
        free(colors);
        set_error(error_buffer, error_buffer_size, "Memory allocation failed.");
        return 0;
    }

    const Complex focus_point = {.real = -0.5L, .imaginary = 0.0L};
    const long double zoom = 2.0L;

    const Complex min_bounds = {.real = focus_point.real - zoom, .imaginary = focus_point.imaginary - zoom};
    const Complex max_bounds = {.real = focus_point.real + zoom, .imaginary = focus_point.imaginary + zoom};
    const Complex scale = {
        .real = (max_bounds.real - min_bounds.real) / (long double) config->width,
        .imaginary = (max_bounds.imaginary - min_bounds.imaginary) / (long double) config->height
    };

    int previous_dynamic = omp_get_dynamic();
    omp_set_dynamic(0);

    if (config->mode == MANDELBROT_MODE_PARALLEL) {
        omp_set_num_threads(config->threads);
        omp_set_schedule(to_omp_schedule(config->schedule), config->chunk_size > 0 ? config->chunk_size : 1);
    }

    build_color_lut(colors, config->max_iterations);

    double start = omp_get_wtime();

    if (config->mode == MANDELBROT_MODE_PARALLEL) {
#pragma omp parallel for schedule(runtime)
        for (int img_y = 0; img_y < config->height; img_y++) {
            for (int img_x = 0; img_x < config->width; img_x++) {
                Complex c = {
                    .real = min_bounds.real + (long double) img_x * scale.real,
                    .imaginary = min_bounds.imaginary + (long double) img_y * scale.imaginary
                };

                Complex z = {.real = 0.0L, .imaginary = 0.0L};
                Complex z_squared = {.real = 0.0L, .imaginary = 0.0L};

                int iterations = 0;
                while ((z_squared.real + z_squared.imaginary) <= 4.0L && iterations < config->max_iterations) {
                    z.imaginary = z.real * z.imaginary;
                    z.imaginary += z.imaginary;
                    z.imaginary += c.imaginary;

                    z.real = z_squared.real - z_squared.imaginary + c.real;

                    z_squared.real = z.real * z.real;
                    z_squared.imaginary = z.imaginary * z.imaginary;
                    iterations++;
                }

                size_t pixel_index = (size_t) img_y * (size_t) config->width + (size_t) img_x;
                pixels[pixel_index][0] = colors[iterations][0];
                pixels[pixel_index][1] = colors[iterations][1];
                pixels[pixel_index][2] = colors[iterations][2];
            }
        }
    } else {
        for (int img_y = 0; img_y < config->height; img_y++) {
            for (int img_x = 0; img_x < config->width; img_x++) {
                Complex c = {
                    .real = min_bounds.real + (long double) img_x * scale.real,
                    .imaginary = min_bounds.imaginary + (long double) img_y * scale.imaginary
                };

                Complex z = {.real = 0.0L, .imaginary = 0.0L};
                Complex z_squared = {.real = 0.0L, .imaginary = 0.0L};

                int iterations = 0;
                while ((z_squared.real + z_squared.imaginary) <= 4.0L && iterations < config->max_iterations) {
                    z.imaginary = z.real * z.imaginary;
                    z.imaginary += z.imaginary;
                    z.imaginary += c.imaginary;

                    z.real = z_squared.real - z_squared.imaginary + c.real;

                    z_squared.real = z.real * z.real;
                    z_squared.imaginary = z.imaginary * z.imaginary;
                    iterations++;
                }

                size_t pixel_index = (size_t) img_y * (size_t) config->width + (size_t) img_x;
                pixels[pixel_index][0] = colors[iterations][0];
                pixels[pixel_index][1] = colors[iterations][1];
                pixels[pixel_index][2] = colors[iterations][2];
            }
        }
    }

    double end = omp_get_wtime();
    omp_set_dynamic(previous_dynamic);

    if (!write_ppm(config->output_path, pixels, config->width, config->height, error_buffer, error_buffer_size)) {
        free(pixels);
        free(colors);
        return 0;
    }

    result->execution_time_seconds = end - start;
    result->width = config->width;
    result->height = config->height;
    result->max_iterations = config->max_iterations;
    result->threads_used = (config->mode == MANDELBROT_MODE_PARALLEL) ? config->threads : 1;
    result->mode = config->mode;
    result->schedule = config->schedule;
    result->chunk_size = config->chunk_size;

    free(pixels);
    free(colors);
    return 1;
}
