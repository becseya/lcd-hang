#include "riverdi/platform.h"
#include "riverdi/App_Common.h"
#include "esp_log.h"

#define FONT_HANDLE 31

extern uint32_t CmdBuffer_Index;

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

void check_for_error()
{
  if (Gpu_Hal_Rd16(&host, REG_CMD_READ) == REG_CMD_READ_FAULT_VALUE)
  {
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

      sprintf(txtBuffer, "Loop %d, text %d", i, num_extra_txt);
      Gpu_CoCmd_Text(&host, 10, 10, font_handle, 0, (const char8_t *)txtBuffer);

      for (int j = 0; j < num_extra_txt; j++)
      {
        Gpu_CoCmd_Text(&host, 10 + j, 50 + j, font_handle, 0, (const char8_t *)txtBuffer);
      }

      ESP_LOGI("lcd", "%s, buffer: %lu", txtBuffer, CmdBuffer_Index);

      dl_finish();
    }

    check_for_error();

    vTaskDelay(50 / portTICK_PERIOD_MS); // 20 Hz frame rate
  }
}
