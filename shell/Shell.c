#include <stddef.h>

extern void Print(const char *Text);
extern void PrintLine(const char *Text);
extern void ClearScreen(void);
extern void SystemInfoPrint(void);
extern char KeyboardReadCharacter(void);

static char CommandBuffer[128];
static size_t CommandLength = 0;

static int Compare(const char *A, const char *B)
{
    while (*A && *B)
    {
        if (*A != *B)
            return 0;

        A++;
        B++;
    }

    return *A == *B;
}

static void ExecuteCommand(void)
{
    CommandBuffer[CommandLength] = 0;

    if (Compare(CommandBuffer, "help"))
    {
        PrintLine("Commands: help, clear, version, sysinfo, about");
    }
    else if (Compare(CommandBuffer, "clear"))
    {
        ClearScreen();
    }
    else if (Compare(CommandBuffer, "version"))
    {
        PrintLine("StatusOS Kernel 0.1.0");
    }
    else if (Compare(CommandBuffer, "sysinfo"))
    {
        SystemInfoPrint();
    }
    else if (Compare(CommandBuffer, "about"))
    {
        PrintLine("StatusOS - Built by StatusFire");
    }
    else if (CommandLength > 0)
    {
        PrintLine("Unknown command. Type help.");
    }

    CommandLength = 0;
    Print("StatusOS> ");
}

void ShellStart(void)
{
    PrintLine("");
    PrintLine("StatusOS Native Shell");
    PrintLine("Type help to see commands.");
    Print("");
    Print("StatusOS> ");

    for (;;)
    {
        char Character = KeyboardReadCharacter();

        if (!Character)
            continue;

        if (Character == '\n')
        {
            PrintLine("");
            ExecuteCommand();
        }
        else if (Character == '\b')
        {
            if (CommandLength > 0)
            {
                CommandLength--;
                Print("\b \b");
            }
        }
        else if (CommandLength < sizeof(CommandBuffer) - 1)
        {
            CommandBuffer[CommandLength++] = Character;

            char Text[2] = {Character, 0};
            Print(Text);
        }
    }
}
