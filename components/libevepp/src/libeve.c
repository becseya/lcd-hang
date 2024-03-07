#include "riverdi/platform.h"
#include "riverdi/App_Common.h"

Gpu_Hal_Context_t host, *phost;

void demo(void) {
  phost = &host;

  /* Init HW Hal */
  App_Common_Init(&host);

  /* Screen Calibration*/
  //App_Calibrate_Screen(&host);

  /* Show Bridgetek logo */
  App_Show_Logo(&host);
}
