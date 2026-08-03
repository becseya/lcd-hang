#include "riverdi/platform.h"
#include "riverdi/App_Common.h"
#include "esp_log.h"

#define FONT_HANDLE 31

extern uint32_t CmdBuffer_Index;
extern bool infinite_loop_error;

Gpu_Hal_Context_t host;

void dl_start_and_clean()
{
  Gpu_CoCmd_Dlstart(&host);
  App_WrCoCmd_Buffer(&host, CLEAR_COLOR_RGB(0xff, 0xff, 0xff));
  App_WrCoCmd_Buffer(&host, CLEAR(1, 1, 1));
  App_WrCoCmd_Buffer(&host, COLOR_RGB(0, 0, 0));
}

void dl_finish()
{
  App_WrCoCmd_Buffer(&host, DISPLAY());
  App_WrCoCmd_Buffer(&host, END());
  Gpu_CoCmd_Swap(&host);
  App_Flush_Co_Buffer(&host);
  Gpu_Hal_WaitCmdfifo_empty(&host);
}

void fix_5_7_Coprocessor_Fault() {
    static char buffer[128];
    Gpu_Hal_RdMem(&host, RAM_ERR_REPORT, (uint8_t *)buffer, sizeof(buffer));
    ESP_LOGE("lcd", "Coprocessor Fault: %s", buffer);

    // Based on section "5.7 Coprocessor Faults" of "BRT_AN_033 BT81X Series Programming Guide"
    static const uint32_t COPRO_PATCH_PTR_OFFSET = 0x7162;
    static const uint32_t REG_BASE = 0x302000;
    static const uint32_t REG_COPRO_PATCH_PTR = (REG_BASE + COPRO_PATCH_PTR_OFFSET);
    uint16_t patch_address = Gpu_Hal_Rd16(&host, REG_COPRO_PATCH_PTR);
    Gpu_Hal_Wr8(&host, REG_CPURESET, 1);
    Gpu_Hal_Wr32(&host, REG_CMD_READ, 0);
    Gpu_Hal_Wr32(&host, REG_CMD_WRITE, 0);
    Gpu_Hal_Wr32(&host, REG_CMD_DL, 0);
    Gpu_Hal_Wr8(&host, REG_CPURESET, 0);
    Gpu_Hal_Wr16(&host, REG_COPRO_PATCH_PTR, patch_address);
    Gpu_CoCmd_FlashAttach(&host);

    Gpu_Hal_Wr8(&host, REG_PCLK, DispPCLK);

    // based on trial and error
    Gpu_ClearScreen(&host);
    host.cmd_fifo_wp = Gpu_Hal_Rd16(&host, REG_CMD_WRITE);
}

void reset_lcd()
{
    uint8_t CMD_ACTIVE[] =  {0x00 , 0x00, 0x00};
    uint8_t CMD_RESET[] =  {0x68 , 0x00, 0x00};

    // reset lines, wait for ringing
    platform_gpio_value(&host, GPIO_MISO, GPIO_LOW);
    platform_gpio_value(&host, GPIO_MOSI, GPIO_LOW);
    platform_gpio_value(&host, GPIO_SCLK, GPIO_LOW);
    platform_gpio_value(&host, GPIO_CS, GPIO_LOW);
    platform_gpio_value(&host, GPIO_PD, GPIO_LOW);
    platform_sleep_ms(100);

    // release reset, wait for boot
    platform_gpio_value(&host, GPIO_PD, GPIO_HIGH);
    platform_gpio_value(&host, GPIO_CS, GPIO_HIGH);
    platform_sleep_ms(50);
    platform_gpio_value(&host, GPIO_CS, GPIO_LOW);

    // send reset
    platform_spi_send_data(&host, CMD_RESET, 3, 0);
    platform_gpio_value(&host, GPIO_CS, GPIO_HIGH);
    platform_sleep_ms(300);

    // send activate
    platform_gpio_value(&host, GPIO_CS, GPIO_LOW);
    platform_spi_send_data(&host, CMD_ACTIVE, 3, 0);
    platform_gpio_value(&host, GPIO_CS, GPIO_HIGH);
    platform_sleep_ms(300);

    // read chip id
    static const unsigned MAX_ATTEMPS = 15;
    unsigned attempts = 0;

    /* read Register ID to check if chip ID series is correct */
    char chipid = Gpu_Hal_Rd8(&host, REG_ID);
    while ((chipid != 0x7C) && (attempts++ < MAX_ATTEMPS)) {
      chipid = Gpu_Hal_Rd8(&host, REG_ID);
      Gpu_Hal_Sleep(100);
    }

    printf("Chip ID after %d attempts: 0x%02X\n", attempts, chipid);
}

void check_for_error()
{
  if (Gpu_Hal_Rd16(&host, REG_CMD_READ) == REG_CMD_READ_FAULT_VALUE)
  {
    fix_5_7_Coprocessor_Fault();
  }

  if (infinite_loop_error)
  {
    // does not help
    fix_5_7_Coprocessor_Fault();

    // does not return expected chip id
    reset_lcd();

    infinite_loop_error = false;
  }
}

void main_lcd_halt(void)
{
  // init
  App_Common_Init(&host);
  ESP_LOGI("lcd", "LCD initialized");

  int i = 0;
  char txtBuffer[64];

  while (1)
  {
    int num_extra_txt = (i++ * 2) % 134;

    int font_handle = (num_extra_txt == 30) ? 7 : FONT_HANDLE; // trigger recoverable error in LCD

    {
      dl_start_and_clean();

      sprintf(txtBuffer, "Hello world: %d", i);
      Gpu_CoCmd_Text(&host, 10, 10, font_handle, 0, (const char8_t *)txtBuffer);

      for (int j = 0; j < num_extra_txt; j++)
      {
        Gpu_CoCmd_Text(&host, 10 + j, 50 + j, font_handle, 0, "Tri3423423423423");
      }

      ESP_LOGI("lcd", "%s, buffer: %lu", txtBuffer, CmdBuffer_Index);

      dl_finish();
    }

    check_for_error();

    vTaskDelay(50 / portTICK_PERIOD_MS); // 20 Hz frame rate
  }
}
