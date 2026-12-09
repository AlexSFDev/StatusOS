#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

#define SHELL_TEXT_SIZE 512

extern uint64_t PMMGetTotalPages(void);
extern uint64_t PMMGetFreePages(void);

extern uint64_t HeapGetUsedBytes(void);
extern uint64_t HeapGetFreeBytes(void);
extern uint64_t HeapGetPageCount(void);

extern uint64_t GetSystemTicks(void);

extern void Print(const char *Text);
extern void PrintLine(const char *Text);
extern void ClearScreen(void);
extern void SystemInfoPrint(void);
extern char KeyboardReadCharacter(void);

extern void FSInitialize(void);
extern void FSPwd(void);
extern void FSChangeDirectory(const char *Path);
extern void FSList(void);
extern void FSMakeDirectory(const char *Path);
extern void FSTouch(const char *Path);
extern void FSCat(const char *Path);
extern void FSWrite(const char *Path, const char *Text, bool Append);
extern void FSRemoveFile(const char *Path);
extern void FSRemoveDirectory(const char *Path);
extern void FSTree(void);
extern void FSPrintPrompt(void);
extern void DesktopStart(void);

static char CommandBuffer[128];
static size_t CommandLength = 0;
static bool ShellRunning = true;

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

static const char *SkipSpaces(const char *Text)
{
    while (*Text == ' ' || *Text == '\t')
        Text++;

    return Text;
}

static const char *ReadArgument(
    const char *Text,
    char *Output,
    size_t OutputSize)
{
    Text = SkipSpaces(Text);

    char Quote = 0;

    if (*Text == '"' || *Text == '\'')
        Quote = *Text++;

    size_t Length = 0;

    while (*Text)
    {
        if (Quote)
        {
            if (*Text == Quote)
            {
                Text++;
                break;
            }
        }
        else if (*Text == ' ' || *Text == '\t')
        {
            break;
        }

        if (Length < OutputSize - 1)
            Output[Length++] = *Text;

        Text++;
    }

    Output[Length] = 0;
    return SkipSpaces(Text);
}

static void ReadRestText(
    const char *Text,
    char *Output,
    size_t OutputSize)
{
    Text = SkipSpaces(Text);

    size_t Length = 0;
    char Quote = 0;

    if (*Text == '"' || *Text == '\'')
        Quote = *Text++;

    while (*Text && Length < OutputSize - 1)
    {
        if (Quote && *Text == Quote)
        {
            Text++;
            break;
        }

        Output[Length++] = *Text++;
    }

    Output[Length] = 0;
}

static void PrintNumber(uint64_t Number)
{
    char Buffer[21];
    size_t Length = 0;

    if (Number == 0)
    {
        Print("0");
        return;
    }

    while (Number > 0)
    {
        Buffer[Length++] = '0' + (Number % 10);
        Number /= 10;
    }

    while (Length > 0)
    {
        char Character[2] = {Buffer[--Length], 0};
        Print(Character);
    }
}

static void ExecuteCommand(void)
{
    CommandBuffer[CommandLength] = 0;

    char Command[32];
    char Argument[128];

    const char *Remaining =
        ReadArgument(CommandBuffer, Command, sizeof(Command));

    if (Compare(Command, "help"))
    {
        PrintLine("Commands: help, clear, boot, version, sysinfo, uptime, meminfo, heapinfo, about");
        PrintLine("Files: ls, dir, cd, mkdir, touch, cat, write, append");
        PrintLine("Files: rm, rmdir, pwd, tree");
    }
    else if (Compare(Command, "clear"))
    {
        ClearScreen();
    }
    else if (Compare(Command, "boot"))
    {
        PrintLine("Starting StatusOS Desktop...");
        DesktopStart();
    }
    else if (Compare(Command, "version"))
    {
        PrintLine("StatusOS Kernel 0.2.0");
    }
    else if (Compare(Command, "sysinfo"))
    {
        SystemInfoPrint();
    }
    else if (Compare(Command, "uptime"))
    {
        uint64_t Flags;
        uint8_t Mask;

        __asm__ volatile ("pushfq; popq %0" : "=r"(Flags));
        __asm__ volatile ("inb $0x21, %0" : "=a"(Mask));

        Print("Ticks: ");
        PrintNumber(GetSystemTicks());
        PrintLine("");

        Print("Interrupts enabled: ");
        PrintNumber((Flags >> 9) & 1);
        PrintLine("");

        Print("PIC mask: ");
        PrintNumber(Mask);
        PrintLine("");
    }
    else if (Compare(Command, "meminfo"))
    {
        uint64_t TotalPages = PMMGetTotalPages();
        uint64_t FreePages = PMMGetFreePages();

        uint64_t TotalMemory = TotalPages * 4096;
        uint64_t FreeMemory = FreePages * 4096;
        uint64_t UsedMemory = TotalMemory - FreeMemory;

        PrintLine("Physical Memory:");
        Print("  Total: ");
        PrintNumber(TotalMemory / (1024 * 1024));
        PrintLine(" MiB");

        Print("  Used:  ");
        PrintNumber(UsedMemory / (1024 * 1024));
        PrintLine(" MiB");

        Print("  Free:  ");
        PrintNumber(FreeMemory / (1024 * 1024));
        PrintLine(" MiB");
    }
    else if (Compare(Command, "heapinfo"))
    {
        uint64_t HeapPages = HeapGetPageCount();
        uint64_t HeapUsed = HeapGetUsedBytes();
        uint64_t HeapFree = HeapGetFreeBytes();

        PrintLine("Kernel Heap:");
        Print("  Pages:     ");
        PrintNumber(HeapPages);
        PrintLine("");

        Print("  Used:      ");
        PrintNumber(HeapUsed);
        PrintLine(" bytes");

        Print("  Available: ");
        PrintNumber(HeapFree);
        PrintLine(" bytes");

        PrintLine("  Status:    Operational");
    }
    else if (Compare(Command, "about"))
    {
        PrintLine("StatusOS - Built by StatusFire");
    }
    else if (Compare(Command, "print"))
    {
        char Text[SHELL_TEXT_SIZE];
        ReadRestText(Remaining, Text, sizeof(Text));
        PrintLine(Text);
    }
    else if (Compare(Command, "exit"))
    {
        PrintLine("Exiting StatusOS shell...");
        ShellRunning = false;
        return;
    }
    else if (Compare(Command, "ls") || Compare(Command, "dir"))
    {
        FSList();
    }
    else if (Compare(Command, "pwd"))
    {
        FSPwd();
    }
    else if (Compare(Command, "tree"))
    {
        FSTree();
    }
    else if (Compare(Command, "cd"))
    {
        ReadArgument(Remaining, Argument, sizeof(Argument));
        FSChangeDirectory(Argument);
    }
    else if (Compare(Command, "mkdir"))
    {
        ReadArgument(Remaining, Argument, sizeof(Argument));
        FSMakeDirectory(Argument);
    }
    else if (Compare(Command, "touch"))
    {
        ReadArgument(Remaining, Argument, sizeof(Argument));
        FSTouch(Argument);
    }
    else if (Compare(Command, "cat"))
    {
        ReadArgument(Remaining, Argument, sizeof(Argument));
        FSCat(Argument);
    }
    else if (Compare(Command, "rm"))
    {
        ReadArgument(Remaining, Argument, sizeof(Argument));
        FSRemoveFile(Argument);
    }
    else if (Compare(Command, "rmdir"))
    {
        ReadArgument(Remaining, Argument, sizeof(Argument));
        FSRemoveDirectory(Argument);
    }
    else if (Compare(Command, "write") || Compare(Command, "append"))
    {
        bool Append = Compare(Command, "append");

        Remaining = ReadArgument(
            Remaining,
            Argument,
            sizeof(Argument));

        char Text[512];
        ReadRestText(Remaining, Text, sizeof(Text));

        if (!Argument[0] || !Text[0])
        {
            PrintLine("Usage: write <file> <text>");
            PrintLine("Usage: append <file> <text>");
        }
        else
        {
            FSWrite(Argument, Text, Append);
        }
    }
    else if (CommandLength > 0)
    {
        PrintLine("Unknown command. Type help.");
    }

    CommandLength = 0;
    FSPrintPrompt();
}

void ShellStart(void)
{
    FSInitialize();

    PrintLine("");
    PrintLine("StatusOS Native Shell");
    PrintLine("Type help to see commands.");
    PrintLine("");
    FSPrintPrompt();

    while (ShellRunning)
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
