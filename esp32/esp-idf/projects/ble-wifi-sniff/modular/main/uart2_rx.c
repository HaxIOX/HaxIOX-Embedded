#include "uart2_rx.h"

// // --- UART Data Processing and Forwarding ---
QueueHandle_t uart2_queue;
char uart2_line_buffer[LINE_BUF_SIZE];
int uart2_line_buffer_idx = 0;
drone_type_map_t drone_type_mappings[] = {
    {0x01, "DJI LB Copter (P3A/P, P4/A/P, Inspire 1/2, M200)"},
    {0x02, "DJI OCU Copter (Mavic/Pro, P4P V2, M2/Pro, Air2, Mini3, M30)"},
    {0x03, "DJI Special (P4RTK)"},
    {0x04, "DJI Special (MINI2)"},
    {0x05, "DJI O3+ Copter (Mavic 3, AVATA)"},
    {0x06, "DJI O3 Copter (FPV, Air2S, Mini3Pro)"},
    {0x07, "DJI O4 Copter"},
    {0x10, "SkyLink (AUTEL EVO2)"},
    {0x11, "SkyLink (AUTEL LITE/NANO)"},
    {0x12, "SkyLink (AUTEL EVO2 PRO)"},
    {0x20, "FM Analog Video (DIY FPV)"},
    {0x30, "WiFi Copter (P3S, SPARK, TELLO, PARROT)"},
    {0x00, "Unidentified"}};

const char *get_drone_description(uint8_t type_code)
{
  for (size_t i = 0; i < sizeof(drone_type_mappings) / sizeof(drone_type_mappings[0]); ++i)
  {
    if (drone_type_mappings[i].type_code == type_code)
    {
      return drone_type_mappings[i].description;
    }
  }
  return "Unknown Type";
}
void uart2_rx_task(void *arg)
{
  uart_event_t event;
  uint8_t *data_tmp = (uint8_t *)malloc(UART_BUF_SIZE);
  if (data_tmp == NULL)
  {
    ESP_LOGE(TAG, "Failed to allocate memory for UART data buffer");
    vTaskDelete(NULL);
    return;
  }
  ESP_LOGI(TAG, "UART2 RX task started.");
  for (;;)
  {
    if (xQueueReceive(uart2_queue, (void *)&event, (TickType_t)portMAX_DELAY))
    {
      switch (event.type)
      {
      case UART_DATA:
      {
        int len = uart_read_bytes(UART2_NUM, data_tmp, event.size, portMAX_DELAY);
        if (len > 0)
        {
          for (int i = 0; i < len; i++)
          {
            if (data_tmp[i] == '\n' && uart2_line_buffer_idx > 0 && uart2_line_buffer[uart2_line_buffer_idx - 1] == '\r')
            {
              uart2_line_buffer[uart2_line_buffer_idx - 1] = '\0';
              process_and_forward_uart_data(uart2_line_buffer);
              uart2_line_buffer_idx = 0;
            }
            else if (uart2_line_buffer_idx < LINE_BUF_SIZE - 1)
            {
              uart2_line_buffer[uart2_line_buffer_idx++] = data_tmp[i];
            }
            else
            {
              ESP_LOGW(TAG, "Line buffer overflow, discarding line from UART2.");
              uart2_line_buffer_idx = 0;
            }
          }
        }
      }
      break;
      case UART_FIFO_OVF:
        ESP_LOGW(TAG, "UART2 HW FIFO overflow");
        uart_flush_input(UART2_NUM);
        xQueueReset(uart2_queue);
        uart2_line_buffer_idx = 0;
        break;
      case UART_BUFFER_FULL:
        ESP_LOGW(TAG, "UART2 Ring Buffer full");
        uart_flush_input(UART2_NUM);
        xQueueReset(uart2_queue);
        uart2_line_buffer_idx = 0;
        break;
      default:
        ESP_LOGW(TAG, "Unhandled UART2 event type: %d", event.type);
        uart2_line_buffer_idx = 0;
        break;
      }
    }
  }
  free(data_tmp);
  vTaskDelete(NULL);
}

void init_uart2(void)
{
  uart_config_t uart2_config = {
      .baud_rate = UART_BAUD_RATE,
      .data_bits = UART_DATA_8_BITS,
      .parity = UART_PARITY_DISABLE,
      .stop_bits = UART_STOP_BITS_1,
      .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
      .source_clk = UART_SCLK_DEFAULT,
  };
  ESP_ERROR_CHECK(uart_driver_install(UART2_NUM, UART_BUF_SIZE * 2, UART_BUF_SIZE * 2, 20, &uart2_queue, 0));
  ESP_ERROR_CHECK(uart_param_config(UART2_NUM, &uart2_config));
  ESP_ERROR_CHECK(uart_set_pin(UART2_NUM, UART_PIN_NO_CHANGE, UART2_RX_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
  ESP_LOGI(TAG, "UART2 driver installed for RX on GPIO%d", UART2_RX_PIN);
}
