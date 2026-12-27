#include <config.h>

#include "box_maker.hpp"

#include "raylib.h"
#define RAYGUI_IMPLEMENTATION
#include "raygui.h"
#include "style_terminal.h"

#include <algorithm>
#include <iostream>
#include <string>
#include <cassert>
#include <cmath>
#include <cstdlib>

#define MEDIA_DIR "/home/gustavo/data/metronome/"

enum State
{
  RUNNING,
  SETTING,
  EXIT_MESSAGE,
  EXIT_CONFIRMED
};

const std::string Version = std::to_string (METRONOME_VERSION_MAJOR) + "." + std::to_string (METRONOME_VERSION_MINOR);

const std::string TICK_SOUND_FILE = MEDIA_DIR "click-sound.mp3";
const int AREA = 40;
const int MARGIN = 4;

const box_maker box_maker{ AREA, MARGIN };

const int WINDOW_WIDTH = 7 * box_maker.cell ();
const int WINDOW_HEIGHT = 7 * box_maker.cell ();

const double CLICK_VOLUME = 0.1;

const int MIN_BPM = 40;
const int MAX_BPM = 240;

const Rectangle BPM_LABEL_BOX = box_maker.make_box (0, 0, 2, 1);
const Rectangle BPM_DATA_BOX = box_maker.make_box (2, 0, 5, 1);
const Rectangle COMPASS_LABEL_BOX = box_maker.make_box (0, 1, 2, 1);
const Rectangle COMPASS_DATA_BOX = box_maker.make_box (2, 1, 5, 1);
const Rectangle BEAT_BOX = box_maker.make_box (0, 2, 7, 1);
const Rectangle COMMAND_BOX = box_maker.make_box (0, 3, 5, 3);
const Rectangle RUN_BOX = box_maker.make_box (5, 3, 2, 3);
const Rectangle STATUS_BOX = box_maker.make_box (0, 6, 7, 1);

char COMMANDS[] = "Keyboard:\n\
  UP/DOWN    - BPM\n\
  LEFT/RIGHT - Compass\n\
  SPACE      - Run/Stop";

bool bpm_data_box_editable = false;

Sound
load_click_sound ()
{
  Sound result = LoadSound (TICK_SOUND_FILE.c_str ());
  if (!IsSoundValid (result))
    {
      std::cout << "Can't find file: '" << TICK_SOUND_FILE << "'. Aborting." << std::endl;
      exit (EXIT_FAILURE);
  }
  SetSoundVolume (result, CLICK_VOLUME);
  return result;
}

double
interval (int bpm)
{
  return 60.0 / bpm;
}

void
draw_beats (int beat, int beats_per_bar)
{
  Color normal_color = GetColor (GuiGetStyle (DEFAULT, TEXT_COLOR_NORMAL));
  Color disabled_color = GetColor (GuiGetStyle (DEFAULT, TEXT_COLOR_DISABLED));
  Rectangle area = BEAT_BOX;
  area.x += (float)MARGIN / 2;
  area.y += (float)MARGIN / 2;
  area.width -= (float)MARGIN;
  area.width /= beats_per_bar;
  area.height -= (float)MARGIN;

  for (int i = 0; i < beats_per_bar; i++)
    {
      if (i < beat)
        DrawRectangleRec (area, normal_color);
      else
        DrawRectangleRec (area, disabled_color);
      area.x += area.width;
    }
}

void
draw_beats_per_minute (int *value)
{
  GuiLabel (BPM_LABEL_BOX, "BPM");
  GuiSpinner (BPM_DATA_BOX, NULL, value, 0, 1000, true);
  if (IsKeyPressed (KEY_UP)) *value = *value + 1;
  if (IsKeyPressed (KEY_DOWN)) *value = *value - 1;
}

void
draw_beats_per_bar (int *value)
{
  GuiLabel (COMPASS_LABEL_BOX, "COMPASS");
  GuiSpinner (COMPASS_DATA_BOX, NULL, value, 2, 4, false);
  if (IsKeyPressed (KEY_LEFT)) *value = *value - 1;
  if (IsKeyPressed (KEY_RIGHT)) *value = *value + 1;
  *value = std::clamp (*value, 2, 4);
}

bool
draw_bottom ()
{
  bool result;

  DrawRectangleLinesEx (BEAT_BOX, 1, GetColor (GuiGetStyle (DEFAULT, BORDER_COLOR_NORMAL)));

  GuiSetStyle(DEFAULT, TEXT_ALIGNMENT_VERTICAL, TEXT_ALIGN_TOP);
  GuiTextBox (COMMAND_BOX, COMMANDS, box_maker.cell (), false);
  GuiSetStyle(DEFAULT, TEXT_ALIGNMENT_VERTICAL, TEXT_ALIGN_MIDDLE);

  GuiToggle (RUN_BOX, "RUN", &result);

  result = result || IsKeyPressed (KEY_SPACE);

  return result;
}

void
draw_status_bar (bool is_running)
{
  GuiStatusBar (STATUS_BOX, is_running ? "Running" : "Not running");
}

// >0 confirm <0 cancel 0 no answer
int
show_exit_message ()
{
  DrawRectangle(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, Fade(RAYWHITE, 0.8f));

  int button_pressed = -1;
  Rectangle message_box = { .x = (float)GetScreenWidth () / 2 - 125,
                            .y = (float)GetScreenHeight () / 2 - 50,
                            .width = 250,
                            .height = 100 };

  GuiMessageBox (message_box, GuiIconText (ICON_EXIT, "Close Window"),
                 "Exit?", "(C)ancel;(O)k", &button_pressed);
  if ((button_pressed == 0) || (button_pressed == 1) || IsKeyPressed (KEY_C)) return -1;
  else if ((button_pressed == 2) || IsKeyPressed (KEY_O)) return 1;
  else return 0;
}

int
main ()
{
  std::string name = "Metronome " + Version;
  InitWindow (WINDOW_WIDTH, WINDOW_HEIGHT, name.c_str ());
  InitAudioDevice ();
  SetTargetFPS (60);
  GuiLoadStyleTerminal ();

  State state = SETTING;
  int beats_per_minute = 60;
  int beats_per_bar = 4;
  int beat = 0;
  double next_beat_time = 0;
  Sound click_sound = load_click_sound ();

  while (not (state == EXIT_CONFIRMED))
    {
      BeginDrawing ();
      {
        ClearBackground (GetColor(GuiGetStyle(DEFAULT, BACKGROUND_COLOR)));

        if (WindowShouldClose ())
          {
            state = EXIT_MESSAGE;
            StopSound (click_sound);
          }

        switch (state)
          {
          case SETTING:
            {
              draw_beats_per_minute (&beats_per_minute);
              draw_beats_per_bar (&beats_per_bar);
              draw_beats (beat, beats_per_bar);
              bool changed = draw_bottom ();
              if (changed)
                {
                  state = RUNNING;
                  beats_per_minute = std::clamp (beats_per_minute, MIN_BPM, MAX_BPM);
                  beat = 0;
                  next_beat_time = GetTime ();
                }
              draw_status_bar (false);
            }
            break;

          case RUNNING:
            {
              GuiSetState (STATE_DISABLED);
              draw_beats_per_minute (&beats_per_minute);
              draw_beats_per_bar (&beats_per_bar);
              GuiSetState (STATE_NORMAL);
              draw_beats (beat, beats_per_bar);
              bool changed = draw_bottom ();
              if (changed)
                {
                  state = SETTING;
                  StopSound (click_sound);
                  beat = 0;
                }
              if (GetTime () >= next_beat_time)
                {
                  beat = (beat % beats_per_bar) + 1;
                  PlaySound (click_sound);
                  next_beat_time += interval (beats_per_minute);
                  if (next_beat_time <= GetTime ())
                    next_beat_time = GetTime () + interval (beats_per_minute);
                }
              draw_status_bar (true);
            }
            break;

          case EXIT_MESSAGE:
            {
              GuiLock ();
              draw_beats_per_minute (&beats_per_minute);
              draw_beats_per_bar (&beats_per_bar);
              draw_beats (beat, beats_per_bar);
              draw_status_bar (false);
              GuiUnlock ();
              int confirmed = show_exit_message ();
              if (confirmed > 0)
                {
                  state = EXIT_CONFIRMED;
                }
              else if (confirmed < 0)
                {
                  state = SETTING;
                  beat = 0;
                }
            }
            break;

          default:
            assert (false);
          }
      }
      EndDrawing ();
    }

  UnloadSound (click_sound);

  CloseAudioDevice ();
  CloseWindow ();

  return 0;
}
