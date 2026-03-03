enum Color
{
  RED = 0,
  BLUE = 1,
  GREEN = 2,
  YELLOW = 3
};

enum LedPin
{
  RED_LED_PIN = 0,
  BLUE_LED_PIN = 1,
  GREEN_LED_PIN = 2,
  YELLOW_LED_PIN = 3
};

enum ButtonPin
{
  RED_BUTTON_PIN = 4,
  BLUE_BUTTON_PIN = 5,
  GREEN_BUTTON_PIN = 6,
  YELLOW_BUTTON_PIN = 7
};

struct ColorMapping
{
  int led_pin;
  int button_pin;
  int tone_frequency;
};

const int BUZZER_PIN = 8;
const int COLOR_COUNT = 4;
const int INPUT_DEBOUNCE_MS = 50;
const int STEP_DELAY_MS = 180;
const int SUCCESS_TONE_DURATION_MS = 120;

const int FREQ_RED = 500;
const int FREQ_BLUE = 300;
const int FREQ_GREEN = 400;
const int FREQ_YELLOW = 600;
const int FREQ_FAIL_1 = 500;
const int FREQ_FAIL_2 = 400;
const int FREQ_FAIL_3 = 300;
const int FREQ_FAIL_4 = 100;
const int FAIL_FLASH_INTERVAL_MS = 250;

const int MAX_SEQUENCE_ITEMS = 100;
Color sequence[MAX_SEQUENCE_ITEMS];
int sequence_length = 0;

const ColorMapping COLOR_MAPPINGS[COLOR_COUNT] = {
    {RED_LED_PIN, RED_BUTTON_PIN, FREQ_RED},
    {BLUE_LED_PIN, BLUE_BUTTON_PIN, FREQ_BLUE},
    {GREEN_LED_PIN, GREEN_BUTTON_PIN, FREQ_GREEN},
    {YELLOW_LED_PIN, YELLOW_BUTTON_PIN, FREQ_YELLOW}};

bool add_to_sequence(Color color);
void reset_game();
void flash_color(Color color);
Color wait_for_button();
void play_failure_sound();
void set_all_leds(bool is_on);
void play_tone_with_failure_flash(
    uint8_t pin,
    int freq,
    int duration_ms,
    unsigned long flash_interval_us,
    unsigned long &next_toggle_us,
    bool &leds_on);
void playTone(uint8_t pin, int freq, int duration_ms);

void setup()
{
  randomSeed(analogRead(A0));

  for (int i = 0; i < COLOR_COUNT; i++)
  {
    pinMode(COLOR_MAPPINGS[i].led_pin, OUTPUT);
    pinMode(COLOR_MAPPINGS[i].button_pin, INPUT_PULLUP);
  }

  pinMode(BUZZER_PIN, OUTPUT);
}

void loop()
{
  Color next_color = static_cast<Color>(random(COLOR_COUNT));
  if (!add_to_sequence(next_color))
  {
    play_failure_sound();
    reset_game();
    delay(1000);
    return;
  }

  for (int i = 0; i < sequence_length; i++)
  {
    flash_color(sequence[i]);
  }

  bool round_failed = false;
  for (int i = 0; i < sequence_length; i++)
  {
    Color pressed_color = wait_for_button();

    if (pressed_color == sequence[i])
    {
      playTone(BUZZER_PIN, COLOR_MAPPINGS[pressed_color].tone_frequency, SUCCESS_TONE_DURATION_MS);
    }
    else
    {
      play_failure_sound();
      reset_game();
      round_failed = true;
      break;
    }
  }

  delay(round_failed ? 800 : 1200);
}

bool add_to_sequence(Color color)
{
  if (sequence_length >= MAX_SEQUENCE_ITEMS)
  {
    return false;
  }

  sequence[sequence_length] = color;
  sequence_length++;
  return true;
}

void reset_game()
{
  sequence_length = 0;
}

void flash_color(Color color)
{
  const ColorMapping mapping = COLOR_MAPPINGS[color];

  digitalWrite(mapping.led_pin, HIGH);
  playTone(BUZZER_PIN, mapping.tone_frequency, SUCCESS_TONE_DURATION_MS);
  digitalWrite(mapping.led_pin, LOW);

  delay(STEP_DELAY_MS);
}

Color wait_for_button()
{
  while (true)
  {
    for (int i = 0; i < COLOR_COUNT; i++)
    {
      if (digitalRead(COLOR_MAPPINGS[i].button_pin) == LOW)
      {
        while (digitalRead(COLOR_MAPPINGS[i].button_pin) == LOW)
        {
          // Wait for release to avoid reading one button press multiple times.
        }
        delay(INPUT_DEBOUNCE_MS);
        return static_cast<Color>(i);
      }
    }
  }
}

void play_failure_sound()
{
  const int fail_tone_frequencies[] = {FREQ_FAIL_1, FREQ_FAIL_2, FREQ_FAIL_3, FREQ_FAIL_4};
  const int fail_tone_durations[] = {250, 250, 250, 1000};

  const unsigned long flash_interval_us = static_cast<unsigned long>(FAIL_FLASH_INTERVAL_MS) * 1000UL;
  unsigned long next_toggle_us = micros() + flash_interval_us;
  bool leds_on = false;
  set_all_leds(leds_on);

  for (int i = 0; i < 4; i++)
  {
    play_tone_with_failure_flash(
        BUZZER_PIN,
        fail_tone_frequencies[i],
        fail_tone_durations[i],
        flash_interval_us,
        next_toggle_us,
        leds_on);
  }

  set_all_leds(false);
}

void set_all_leds(bool is_on)
{
  for (int i = 0; i < COLOR_COUNT; i++)
  {
    digitalWrite(COLOR_MAPPINGS[i].led_pin, is_on ? HIGH : LOW);
  }
}

void play_tone_with_failure_flash(
    uint8_t pin,
    int freq,
    int duration_ms,
    unsigned long flash_interval_us,
    unsigned long &next_toggle_us,
    bool &leds_on)
{
  if (freq <= 0 || duration_ms <= 0 || flash_interval_us == 0)
  {
    return;
  }

  long period = 1000000L / freq;
  long cycles = static_cast<long>(freq) * duration_ms / 1000;

  for (long i = 0; i < cycles; i++)
  {
    digitalWrite(pin, HIGH);
    delayMicroseconds(period / 2);
    digitalWrite(pin, LOW);
    delayMicroseconds(period / 2);

    // Keep the LED flashing cadence independent from the buzzer frequency.
    while (static_cast<long>(micros() - next_toggle_us) >= 0)
    {
      leds_on = !leds_on;
      set_all_leds(leds_on);
      next_toggle_us += flash_interval_us;
    }
  }
}

void playTone(uint8_t pin, int freq, int duration_ms)
{
  long period = 1000000L / freq;
  long cycles = static_cast<long>(freq) * duration_ms / 1000;

  for (long i = 0; i < cycles; i++)
  {
    digitalWrite(pin, HIGH);
    delayMicroseconds(period / 2);
    digitalWrite(pin, LOW);
    delayMicroseconds(period / 2);
  }
}
