#include "pwr.h"
#define TAG "PWR"

static void longpress_cb(TimerHandle_t xTimer)
{
  if (s_pressed && !s_long_fired)
  {
    s_long_fired = true;
    ESP_LOGI(TAG, "长按判定：执行关机");
    // 执行“关机”：拉低bat_control
    gpio_set_level(bat_control, 0);
  }
}

// ========== GPIO中断服务函数（尽量短；只做启停定时器和轻量判断） ==========
static void IRAM_ATTR gpio_isr_handler(void *arg)
{
  const int level = gpio_get_level(pwr_pin); // 上拉：1=松开，0=按下
  BaseType_t hp_task_woken = pdFALSE;

  if (level == 0)
  {
    // 确认“按下”沿：启动/重启一次性长按定时器
    s_pressed = true;
    s_long_fired = false;
    // 改周期+启动，等价于“从ISR重置并开始计时”
    xTimerChangePeriodFromISR(s_long_tmr, pdMS_TO_TICKS(LONG_MS), &hp_task_woken);
  }
  else
  {
    // 松开沿：停止定时器；若未触发长按，则判定为短按
    s_pressed = false;
    xTimerStopFromISR(s_long_tmr, &hp_task_woken);

    if (!s_long_fired)
    {
      // ===== 短按动作（演示：翻转bat_control）=====
      int cur = gpio_get_level(bat_control);
      gpio_set_level(bat_control, !cur);
    }
    
  }

  if (hp_task_woken == pdTRUE)
  {
    portYIELD_FROM_ISR();
  }
}

// ========== 初始化 ==========
void pwr_init(void)
{
  // 1) 配置按键输入：内部上拉 + 任意边沿中断
  gpio_config_t in_conf = {
      .pin_bit_mask = (1ULL << pwr_pin),
      .mode = GPIO_MODE_INPUT,
      .pull_up_en = GPIO_PULLUP_ENABLE, // 上拉：未按=1，按下=0
      .pull_down_en = GPIO_PULLDOWN_DISABLE,
      .intr_type = GPIO_INTR_ANYEDGE};
  ESP_ERROR_CHECK(gpio_config(&in_conf));

  // 2) 配置输出：bat_control 初始上电（1）
  gpio_config_t out_conf = {
      .pin_bit_mask = (1ULL << bat_control),
      .mode = GPIO_MODE_OUTPUT,
      .pull_up_en = GPIO_PULLUP_DISABLE,
      .pull_down_en = GPIO_PULLDOWN_DISABLE,
      .intr_type = GPIO_INTR_DISABLE};
  ESP_ERROR_CHECK(gpio_config(&out_conf));
  ESP_ERROR_CHECK(gpio_set_level(bat_control, 1));

  // 3) 创建一次性长按定时器
  s_long_tmr = xTimerCreate("long",
                            pdMS_TO_TICKS(LONG_MS),
                            pdFALSE, // 一次性
                            NULL,
                            longpress_cb);
  configASSERT(s_long_tmr != NULL);

  // 4) 安装ISR并注册
  ESP_ERROR_CHECK(gpio_install_isr_service(0));
  ESP_ERROR_CHECK(gpio_isr_handler_add(pwr_pin, gpio_isr_handler, NULL));

  // 5) 读取初始状态
  s_pressed = (gpio_get_level(pwr_pin) == 0);
  s_long_fired = false;

  ESP_LOGI(TAG, "电源管理初始化完成：长按=%dms，短按=翻转bat_control", LONG_MS);
}