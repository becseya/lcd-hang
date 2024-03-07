#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "libeve.hpp"

void app_main(void)
{
    demo();

    while(1)
        ;
}
