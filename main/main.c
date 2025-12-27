#include <stdio.h>
#include <string.h>
#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "benchmark.h"
#include "logs.h"
#include "psychrolib.h"

double TDryBulb = 35; // [ªC]
double RelHum = 0.5; // [RH (0-1)]
double Pressure = 101325; // [Pa] -> 1 atm
double HumRatio, TWetBulb, TDewPoint, VapPres, MoistAirEnthalpy, MoistAirVolume, DegreeOfSaturation;

void app_main(void)
{
    logger_init();
    SetUnitSystem(SI);

    logger_log(LOG_INFO, "Sistema iniciado");
    logger_log(LOG_DEBUG, "Free heap: %d", esp_get_free_heap_size());

    start_benchmark();
    printf("PROBLEMA:\n");
    printf("En una habitacion se tiene una P de 1 atm, una T_dry de 35ºC del 50%%\n");
    
    CalcPsychrometricsFromRelHum(TDryBulb, RelHum, Pressure, 
        &HumRatio, 
        &TWetBulb, 
        &TDewPoint, 
        &VapPres, 
        &MoistAirEnthalpy, 
        &MoistAirVolume, 
        &DegreeOfSaturation);
    
    printf(" Stats:\n");
    printf("- TDryBulb: %f\n",TDryBulb);
    printf("- RelHum: %f\n",RelHum);
    printf("- Pressure: %f\n",Pressure);
    printf("- HumRatio: %f\n",HumRatio);
    printf("- TWetBulb: %f\n",TWetBulb);
    printf("- TDewPoint: %f\n",TDewPoint);
    printf("- VapPres: %f\n",VapPres);
    printf("- MoistAirEnthalpy: %f\n",MoistAirEnthalpy);
    printf("- MoistAirVolume: %f\n",MoistAirVolume);
    printf("- DegreeOfSaturation: %f\n",DegreeOfSaturation);
    stop_benchmark();

    logger_log(LOG_INFO, "Reinicio del ESP-32 en 10 segundos");
    vTaskDelay(pdMS_TO_TICKS(10000));
}
