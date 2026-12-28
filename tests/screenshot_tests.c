#include "../third_party/greatest.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STB_IMAGE_IMPLEMENTATION
#include "../third_party/stb_image.h"

#define SJ_IMPL
#include "../third_party/sj.h"

#include "../src/system/log.h"
#include "../src/system/file_buffer.h"

#define MANIFEST_PATH "tests/golden/manifest.json"
#define MAX_CASES (32)

struct golden_case
{
    char script[128];
    char golden[128];
    float min_psnr;
};

static bool parse_manifest(struct golden_case* cases, uint32_t* out_count)
{
    *out_count = 0;
    static char data[64 * 1024];
    size_t size = 0;
    if (!read_file(MANIFEST_PATH, data, sizeof(data), &size))
        return false;
    sj_Reader reader = sj_reader(data, size);
    sj_Value root = sj_read(&reader);
    bool ok = root.type == SJ_OBJECT;
    sj_Value key, value;
    while (ok && sj_iter_object(&reader, root, &key, &value))
    {
        if (key.type != SJ_STRING)
        {
            ok = false;
            break;
        }
        size_t key_length = (size_t)(key.end - key.start);
        if (key_length == 5 && memcmp(key.start, "cases", 5) == 0)
        {
            if (value.type != SJ_ARRAY)
            {
                ok = false;
                break;
            }
            sj_Value element;
            while (sj_iter_array(&reader, value, &element))
            {
                if (element.type != SJ_OBJECT || *out_count >= MAX_CASES)
                {
                    ok = false;
                    break;
                }
                struct golden_case* current = &cases[*out_count];
                memset(current, 0, sizeof(*current));
                current->min_psnr = 35.f;
                sj_Value field_key, field_value;
                while (sj_iter_object(&reader, element, &field_key, &field_value))
                {
                    size_t field_length = (size_t)(field_key.end - field_key.start);
                    if (field_length == 6 && memcmp(field_key.start, "script", 6) == 0 && field_value.type == SJ_STRING)
                    {
                        size_t length = (size_t)(field_value.end - field_value.start);
                        if (length >= sizeof(current->script))
                            ok = false;
                        else
                        {
                            memcpy(current->script, field_value.start, length);
                            current->script[length] = '\0';
                        }
                    }
                    else if (field_length == 6 && memcmp(field_key.start, "golden", 6) == 0 && field_value.type == SJ_STRING)
                    {
                        size_t length = (size_t)(field_value.end - field_value.start);
                        if (length >= sizeof(current->golden))
                            ok = false;
                        else
                        {
                            memcpy(current->golden, field_value.start, length);
                            current->golden[length] = '\0';
                        }
                    }
                    else if (field_length == 8 && memcmp(field_key.start, "min_psnr", 8) == 0 && field_value.type == SJ_NUMBER)
                    {
                        char buffer[32];
                        size_t length = (size_t)(field_value.end - field_value.start);
                        if (length >= sizeof(buffer))
                            ok = false;
                        else
                        {
                            memcpy(buffer, field_value.start, length);
                            buffer[length] = '\0';
                            current->min_psnr = strtof(buffer, NULL);
                        }
                    }
                }
                if (!ok || reader.error != NULL)
                    break;
                if (current->script[0] == '\0' || current->golden[0] == '\0')
                {
                    ok = false;
                    break;
                }
                (*out_count)++;
            }
        }
    }
    if (reader.error != NULL)
        ok = false;
    return ok && *out_count > 0;
}

static int run_headless(const char* script, const char* output_path)
{
    char command[1024];
    snprintf(command, sizeof(command), "\"%s/ToodeeSculpt\" -headless -script \"%s\" -screenshot \"%s\"",
             TOODEE_BUILD_DIR, script, output_path);
    return system(command);
}

static float compute_psnr(const char* actual_path, const char* golden_path)
{
    int actual_width = 0, actual_height = 0, actual_channels = 0;
    int golden_width = 0, golden_height = 0, golden_channels = 0;
    unsigned char* actual = stbi_load(actual_path, &actual_width, &actual_height, &actual_channels, 3);
    unsigned char* golden = stbi_load(golden_path, &golden_width, &golden_height, &golden_channels, 3);
    if (actual == NULL || golden == NULL)
    {
        stbi_image_free(actual);
        stbi_image_free(golden);
        return -1.f;
    }
    if (actual_width != golden_width || actual_height != golden_height)
    {
        stbi_image_free(actual);
        stbi_image_free(golden);
        return -1.f;
    }
    double sum_squared_error = 0.0;
    size_t pixel_count = (size_t)actual_width * (size_t)actual_height;
    for(size_t i = 0; i < pixel_count; ++i)
    {
        for(int channel = 0; channel < 3; ++channel)
        {
            double difference = (double)actual[i * 3 + channel] - (double)golden[i * 3 + channel];
            sum_squared_error += difference * difference;
        }
    }
    stbi_image_free(actual);
    stbi_image_free(golden);
    double mean_squared_error = sum_squared_error / ((double)pixel_count * 3.0);
    if (mean_squared_error == 0.0)
        return INFINITY;
    return (float)(10.0 * log10(255.0 * 255.0 / mean_squared_error));
}

TEST golden_screenshots_match_psnr(void)
{
    struct golden_case cases[MAX_CASES];
    uint32_t count = 0;
    ASSERT(parse_manifest(cases, &count));
    ASSERT(count > 0);
    char actual_dir[512];
    snprintf(actual_dir, sizeof(actual_dir), "mkdir -p \"%s/golden_actual\"", TOODEE_BUILD_DIR);
    ASSERT(system(actual_dir) == 0);
    for(uint32_t i = 0; i < count; ++i)
    {
        char script_path[256];
        char actual_path[512];
        char golden_path[256];
        snprintf(script_path, sizeof(script_path), "tests/scripts/%s", cases[i].script);
        snprintf(actual_path, sizeof(actual_path), "%s/golden_actual/%s", TOODEE_BUILD_DIR, cases[i].golden);
        snprintf(golden_path, sizeof(golden_path), "tests/golden/%s", cases[i].golden);
        ASSERT_EQ(0, run_headless(script_path, actual_path));
        float psnr = compute_psnr(actual_path, golden_path);
        ASSERT_GTE(psnr, cases[i].min_psnr);
    }
    PASS();
}

GREATEST_MAIN_DEFS();

int main(int argc, char** argv)
{
    if (argc > 1 && strcmp(argv[1], "--update-golden") == 0)
    {
        struct golden_case cases[MAX_CASES];
        uint32_t count = 0;
        if (!parse_manifest(cases, &count))
        {
            log_error("screenshot_tests: cannot parse %s", MANIFEST_PATH);
            return 1;
        }
        int failures = 0;
        for(uint32_t i = 0; i < count; ++i)
        {
            char script_path[256];
            char golden_path[256];
            snprintf(script_path, sizeof(script_path), "tests/scripts/%s", cases[i].script);
            snprintf(golden_path, sizeof(golden_path), "tests/golden/%s", cases[i].golden);
            if (run_headless(script_path, golden_path) != 0)
            {
                log_error("screenshot_tests: failed to regenerate %s", cases[i].golden);
                failures++;
            }
        }
        return failures == 0 ? 0 : 1;
    }
    GREATEST_MAIN_BEGIN();
    RUN_TEST(golden_screenshots_match_psnr);
    GREATEST_MAIN_END();
}
