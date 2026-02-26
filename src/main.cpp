/*
 * CAN Bus Sniffer
 * M5Stack Atom Lite + ATOMIC CANBus Base (CA-IS3050G)
 *
 * Passively listens on the CAN bus at 500 kbit/s and dumps
 * all frames to USB serial in candump-compatible format:
 *   (timestamp) can0 arbID#data
 *
 * LED status:
 *   Green = receiving frames
 *   Blue  = idle (no traffic)
 *   Red   = CAN bus error
 *
 * Atom Lite + ATOMIC CANBus Base pin mapping:
 *   CAN_TX = GPIO22
 *   CAN_RX = GPIO19
 */

#include <Arduino.h>
#include <M5Atom.h>
#include <driver/twai.h>

// ----- CAN pin config for Atom Lite + ATOMIC CANBus Base -----
constexpr gpio_num_t CAN_TX_PIN = GPIO_NUM_22;
constexpr gpio_num_t CAN_RX_PIN = GPIO_NUM_19;

// ----- LED colors (GRB format for M5Atom) -----
constexpr uint32_t COLOR_GREEN = 0x00FF00;
constexpr uint32_t COLOR_BLUE = 0x0000FF;
constexpr uint32_t COLOR_RED = 0xFF0000;

// ----- Stats -----
static uint32_t frame_count = 0;
static uint32_t error_count = 0;
static uint32_t last_frame_ms = 0;
static uint32_t last_stats_ms = 0;

// ----- Forward declarations -----
void print_frame(const twai_message_t &msg);
void print_stats();
bool init_can();

bool init_can()
{
  twai_general_config_t g_config =
      TWAI_GENERAL_CONFIG_DEFAULT(CAN_TX_PIN, CAN_RX_PIN, TWAI_MODE_LISTEN_ONLY);
  g_config.rx_queue_len = 32;

  twai_timing_config_t t_config = TWAI_TIMING_CONFIG_500KBITS();
  twai_filter_config_t f_config = TWAI_FILTER_CONFIG_ACCEPT_ALL();

  if (twai_driver_install(&g_config, &t_config, &f_config) != ESP_OK)
  {
    Serial.println("[ERR] TWAI driver install failed");
    return false;
  }

  if (twai_start() != ESP_OK)
  {
    Serial.println("[ERR] TWAI start failed");
    return false;
  }

  return true;
}

void print_frame(const twai_message_t &msg)
{
  uint32_t now = millis();

  // candump-compatible format: (seconds.ms) can0 ID#DATA
  Serial.printf("(%u.%03u) can0 ", now / 1000, now % 1000);

  if (msg.extd)
  {
    Serial.printf("%08X", msg.identifier);
  }
  else
  {
    Serial.printf("%03X", msg.identifier);
  }

  Serial.print('#');
  for (int i = 0; i < msg.data_length_code; i++)
  {
    Serial.printf("%02X", msg.data[i]);
  }
  Serial.println();
}

void print_stats()
{
  twai_status_info_t status;
  twai_get_status_info(&status);

  Serial.printf("\n--- %u frames | %u errs | rx_q:%u tx_err:%u rx_err:%u bus_err:%u state:%d ---\n\n",
                frame_count, error_count,
                status.msgs_to_rx,
                status.tx_error_counter,
                status.rx_error_counter,
                status.bus_error_count,
                status.state);
}

void setup()
{
  M5.begin(true, false, true);
  M5.dis.drawpix(0, COLOR_BLUE);

  Serial.begin(115200);
  while (!Serial && millis() < 3000)
  {
    delay(10);
  }

  Serial.println("\n=== CAN Sniffer ===");
  Serial.println("Atom Lite + ATOMIC CANBus Base");
  Serial.println("Mode: LISTEN_ONLY @ 500 kbit/s\n");

  if (!init_can())
  {
    M5.dis.drawpix(0, COLOR_RED);
    Serial.println("CAN init failed. Halted.");
    while (true)
    {
      delay(1000);
    }
  }

  Serial.println("[OK] Listening...");
  Serial.println("Format: (sec.ms) can0 ID#HexData");
  Serial.println("-------------------------------------------");
}

void loop()
{
  twai_message_t msg;

  esp_err_t result = twai_receive(&msg, pdMS_TO_TICKS(10));

  if (result == ESP_OK)
  {
    frame_count++;
    last_frame_ms = millis();
    M5.dis.drawpix(0, COLOR_GREEN);
    print_frame(msg);
  }
  else if (result == ESP_ERR_TIMEOUT)
  {
    if (millis() - last_frame_ms > 500)
    {
      M5.dis.drawpix(0, COLOR_BLUE);
    }
  }
  else
  {
    error_count++;
    M5.dis.drawpix(0, COLOR_RED);
  }

  // Stats every 10s if traffic is flowing
  if (frame_count > 0 && millis() - last_stats_ms > 10000)
  {
    last_stats_ms = millis();
    print_stats();
  }

  // Button: print summary
  M5.update();
  if (M5.Btn.wasPressed())
  {
    Serial.println("\n========== SUMMARY ==========");
    Serial.printf("Frames: %u  Errors: %u  Uptime: %us\n",
                  frame_count, error_count, millis() / 1000);
    Serial.println("=============================\n");
  }
}