#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <time.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>

#include <raylib.h>
#include <raygui.h>
#include <ini.h>

#include "config.h"

typedef struct {
    size_t work_minutes;
    size_t rest_minutes;
    bool start_resting;
    bool start_paused;
} settings;

void error_and_exit(char *message)
{
    fprintf(stderr, "%s\n", message);
    exit(1);
}

float calculate_time_percentage(bool is_resting, ssize_t minute_count, ssize_t seconds_count)
{
    assert((minute_count >= 0));
    assert((seconds_count >= 0));

    float total_seconds = CONFIG_WORK_MINUTES * 60;
    if (is_resting) {
        total_seconds = CONFIG_REST_MINUTES * 60;
    }

    float elapsed_seconds = minute_count * 60 + seconds_count;
    return 1.0f - (elapsed_seconds / total_seconds);
}

void draw_centered_text(char *text, size_t y, size_t font_size)
{
    int text_size = MeasureText(text, font_size);
    float x = (GetScreenWidth() - text_size) / 2.0f;
    DrawText(text,
             x, y,
             font_size,
             CONFIG_TEXT_COLOR);

}

void change_to_resource_directory_or_abort()
{
    ChangeDirectory(GetApplicationDirectory());

    if (ChangeDirectory("res") == true) {
        return;
    }

    // TODO: detect if its MacOS. Linux might have a different structure.
    if (ChangeDirectory("../Resources") == true) {
        return;
    }

    abort();
}

int ini_parser_callback(void* user, const char* section, const char* name, const char* value)
{
    settings *user_settings = (settings *)user;

    printf("[%s] %s = %s\n", section, name, value);

    if (strcmp(name, "WorkMinutes") == 0) {
        user_settings->work_minutes = atoi(value);
    } else if (strcmp(name, "RestMinutes") == 0) {
        user_settings->rest_minutes = atoi(value);
    } else if (strcmp(name, "StartResting") == 0) {
        if (strcmp(value, "true") == 0) {
            user_settings->start_resting = true;
        } else if (strcmp(value, "false") == 0) {
            user_settings->start_resting = false;
        } else {
            error_and_exit("StartResting has an unknown value, should be either true or false");
        }
    } else if (strcmp(name, "StartPaused") == 0) {
        if (strcmp(value, "true") == 0) {
            user_settings->start_paused = true;
        } else if (strcmp(value, "false") == 0) {
            user_settings->start_paused = false;
        } else {
            error_and_exit("StartPaused has an unknown value, should be either true or false");
        }
    } else {
        char error_string[100] = {0};
        snprintf(error_string, 99, "Unknown option '%s'", name);
        error_and_exit(error_string);
    }

    return 0;
}

int main(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    change_to_resource_directory_or_abort();

    settings user_settings = {
        .work_minutes = CONFIG_WORK_MINUTES,
        .rest_minutes = CONFIG_REST_MINUTES,
        .start_resting = CONFIG_START_RESTING,
        .start_paused = CONFIG_START_PAUSED
    };

    // Should also check for line errors but IDK why I always get an error on line 1, even though
    // the parser eats the whole file.
    int rc = ini_parse("config.ini", ini_parser_callback, &user_settings);
    if (rc == -1) {
        error_and_exit("Could not open config.ini file");
    } else if (rc == -2) {
        error_and_exit("Memory allocation error");
    }

    InitAudioDevice();
    if (!IsAudioDeviceReady()) {
        fprintf(stderr, "ERROR: could not initialize the audio system\n");
        exit(EXIT_FAILURE);
    }

    Sound ring_sound = LoadSound(CONFIG_RING_SOUND_PATH);
    if (!IsSoundValid(ring_sound)) {
        fprintf(stderr, "ERROR: could not load ring sound (path: \"%s\"\n", CONFIG_RING_SOUND_PATH);
        exit(EXIT_FAILURE);
    }
    Sound noise_sound = LoadSound(CONFIG_NOISE_SOUND_PATH);
    if (!IsSoundValid(noise_sound)) {
        fprintf(stderr, "ERROR: could not load ring sound (path: \"%s\"\n", CONFIG_NOISE_SOUND_PATH);
        exit(EXIT_FAILURE);
    }

    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(CONFIG_SCREEN_WIDTH, CONFIG_SCREEN_HEIGHT, "Pomodoro Timer");
    SetWindowMinSize(CONFIG_SCREEN_WIDTH, CONFIG_SCREEN_HEIGHT);
    SetTargetFPS(60);

    bool is_muted = false;
    bool is_resting = user_settings.start_resting;
    ssize_t minute_count = user_settings.work_minutes;
    ssize_t seconds_count = 0;
    if (is_resting == true) {
        minute_count = user_settings.rest_minutes;
    }

    if (user_settings.start_paused == false) {
        PlaySound(noise_sound);
    }

    float elapsed_time = 0;
    bool paused = user_settings.start_paused;
    while (!WindowShouldClose()) {
        if (IsKeyPressed(KEY_SPACE)) {
            if (paused == true) {
                paused = false;
                if (is_muted == false) {
                    PlaySound(noise_sound);
                }
            } else {
                paused = true;
                StopSound(noise_sound);
            }
        }

        if (!paused) {
            elapsed_time += GetFrameTime();
            if (elapsed_time > 1.0f) {
                seconds_count--;

                if (seconds_count < 0) {
                    minute_count--;
                    seconds_count = 59;
                }

                if (minute_count < 0) {
                    if (is_resting == true) {
                        is_resting = false;
                        minute_count = user_settings.work_minutes;
                        seconds_count = 0;
                    } else {
                        is_resting = true;
                        minute_count = user_settings.rest_minutes;
                        seconds_count = 0;
                    }

                    PlaySound(ring_sound);
                }

                elapsed_time = 0.0f;
            }
        }

        BeginDrawing();
        if (is_resting == true) {
            if (paused) {
                ClearBackground(CONFIG_REST_BACKGROUND_COLOR_PAUSED);
            } else {
                ClearBackground(CONFIG_REST_BACKGROUND_COLOR);
            }
        } else {
            if (paused) {
                ClearBackground(CONFIG_WORK_BACKGROUND_COLOR_PAUSED);
            } else {
                ClearBackground(CONFIG_WORK_BACKGROUND_COLOR);
            }
        }

        char line_buffer[64] = {0};
        snprintf(line_buffer, 63, "%02zu:%02zu", minute_count, seconds_count);
        float timer_text_y = (CONFIG_SCREEN_HEIGHT - CONFIG_TIMER_TEXT_SIZE) / 2.0f;
        draw_centered_text(line_buffer, timer_text_y, CONFIG_TIMER_TEXT_SIZE);

        float percentage_elapsed = calculate_time_percentage(is_resting,
                                                             minute_count,
                                                             seconds_count);
        DrawRectangle(0, CONFIG_SCREEN_HEIGHT - 160,
                      GetScreenWidth() * percentage_elapsed, 20,
                      CONFIG_TEXT_COLOR);

        char *state_text = "WORK";
        if (is_resting) {
            state_text = "REST";
        }
        draw_centered_text(state_text, 160, CONFIG_STATE_TEXT_SIZE);

        if (GuiButton((Rectangle){24, 24, 24*2, 24*2}, GuiIconText(ICON_RESTART, ""))) {
            is_resting = user_settings.start_resting;
            minute_count = user_settings.work_minutes;
            seconds_count = 0;
            if (is_resting == true) {
                minute_count = user_settings.rest_minutes;
            }

            paused = true;
        }

        Rectangle mute_button_pos = (Rectangle){24*2 + 24, 24, 24*2, 24*2};
        if (is_muted) {
            if (GuiButton(mute_button_pos, GuiIconText(ICON_AUDIO, ""))) {
                PlaySound(noise_sound);
                is_muted = false;
            }
            DrawLine(mute_button_pos.x, mute_button_pos.y,
                     mute_button_pos.x + 24*2, mute_button_pos.y + 24*2,
                     RED);
        } else {
            if (GuiButton(mute_button_pos, GuiIconText(ICON_AUDIO, ""))) {
                StopSound(noise_sound);
                is_muted = true;
            }
        }

        EndDrawing();

        if (!IsSoundPlaying(noise_sound) && paused == false && is_muted == false) {
            PlaySound(noise_sound);
        }
    }


    CloseWindow();
    CloseAudioDevice();
}
