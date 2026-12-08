#include "SystemInfo.h"

const char *SystemInfoVersion(void)
{
    return "0.1.9";
}

const char *SystemInfoName(void)
{
    return "StatusOS";
}

void SystemInfoPrint(void)
{
    extern void PrintLine(const char *Text);

    PrintLine("System: StatusOS");
    PrintLine("Version: 0.1.9");
    PrintLine("Architecture: x86-64");
    PrintLine("Kernel: StatusOS Native Kernel");
}
