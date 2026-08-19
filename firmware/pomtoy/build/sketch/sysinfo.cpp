#line 1 "/home/m/dev/esptoys/firmware/pomtoy/sysinfo.cpp"
#include "sysinfo.h"

#include <Arduino.h>

namespace
{

    void print_separator()
    {
        Serial.println("============================");
    }

} // namespace

#include <esp_system.h>

const char *get_reset_reason_string(esp_reset_reason_t reason)
{
    switch (reason)
    {
    case ESP_RST_POWERON:
        return "Power On (Cold Boot)";
    case ESP_RST_EXT:
        return "External Pin Reset (EN Pin)";
    case ESP_RST_SW:
        return "Software Reset (esp_restart)";
    case ESP_RST_PANIC:
        return "Software Exception / Crash";
    case ESP_RST_INT_WDT:
        return "Interrupt Watchdog Timeout";
    case ESP_RST_TASK_WDT:
        return "Task Watchdog Timeout";
    case ESP_RST_WDT:
        return "Other Watchdog Timeout";
    case ESP_RST_DEEPSLEEP:
        return "Deep Sleep Wakeup";
    case ESP_RST_BROWNOUT:
        return "Brownout Reset (Voltage Drop)";
    case ESP_RST_SDIO:
        return "Reset via SDIO";
    case ESP_RST_USB:
        return "Reset via USB UART/JTAG"; // Value 11
    case ESP_RST_CPU_LOCKUP:
        return "CPU Lockup Reset"; // Value 12
    default:
        return "Unknown / Undefined";
    }
}
#include <esp_system.h>

void print_sysinfo()
{
    esp_reset_reason_t reset_reason = esp_reset_reason();

    Serial.println();
    Serial.println("========== SYSTEM ==========");
    Serial.printf("Chip: %s (Rev %d, %d cores)\n", ESP.getChipModel(), ESP.getChipRevision(), ESP.getChipCores());
    Serial.printf("CPU Freq: %u MHz\n", ESP.getCpuFreqMHz());
    Serial.printf("SDK: %s | Core: %s\n", ESP.getSdkVersion(), ESP.getCoreVersion());
    Serial.printf("Reset Reason: %s (%d)\n", get_reset_reason_string(reset_reason), reset_reason);
    Serial.printf("Uptime: %lu s\n", millis() / 1000);

    Serial.println("--- Memory ---");
    Serial.printf("Heap Free: %u kB (Min: %u kB, Total: %u kB)\n",
                  ESP.getFreeHeap() / 1024, ESP.getMinFreeHeap() / 1024, ESP.getHeapSize() / 1024);
    Serial.printf("Max Alloc Block: %u kB\n", ESP.getMaxAllocHeap() / 1024);

    if (psramFound())
    {
        Serial.printf("PSRAM Free: %u kB / %u kB\n", ESP.getFreePsram() / 1024, ESP.getPsramSize() / 1024);
    }

    Serial.println("--- Flash & Temperature ---");
    Serial.printf("Flash: %u MB @ %u MHz\n", ESP.getFlashChipSize() / (1024 * 1024), ESP.getFlashChipSpeed() / 1000000);
    Serial.printf("Sketch: %u kB (Free: %u kB)\n", ESP.getSketchSize() / 1024, ESP.getFreeSketchSpace() / 1024);
    Serial.printf("CPU Temp: %.1f C\n", temperatureRead());
    print_separator();
}