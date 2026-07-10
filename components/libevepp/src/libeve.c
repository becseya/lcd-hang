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

    {
      dl_start_and_clean();

      sprintf(txtBuffer, "Hello world: %d", i);
      Gpu_CoCmd_Text(&host, 10, 10, FONT_HANDLE, 0, (const char8_t *)txtBuffer);

      for (int j = 0; j < num_extra_txt; j++)
      {
        Gpu_CoCmd_Text(&host, 10 + j, 50 + j, FONT_HANDLE, 0, "Tri3423423423423");
      }

      ESP_LOGI("lcd", "%s, buffer: %lu", txtBuffer, CmdBuffer_Index);

      dl_finish();
    }

    vTaskDelay(50 / portTICK_PERIOD_MS); // 20 Hz frame rate
  }
}
