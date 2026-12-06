#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

extern void Print(const char *Text);
extern void PrintLine(const char *Text);

#define FS_MAX_NODES 48
#define FS_NAME_SIZE 32
#define FS_DATA_SIZE 512
#define FS_PATH_SIZE 128

typedef struct
{
    bool Used;
    bool Directory;
    int Parent;
    char Name[FS_NAME_SIZE];
    char Data[FS_DATA_SIZE];
} FSNode;

static FSNode Nodes[FS_MAX_NODES];
static int CurrentDirectory;

static size_t StringLength(const char *Text)
{
    size_t Length = 0;

    while (Text[Length])
        Length++;

    return Length;
}

static void StringCopy(char *Destination, const char *Source, size_t Size)
{
    size_t Index = 0;

    while (Index < Size - 1 && Source[Index])
    {
        Destination[Index] = Source[Index];
        Index++;
    }

    Destination[Index] = 0;
}

static bool StringEqual(const char *A, const char *B)
{
    while (*A && *B)
    {
        if (*A != *B)
            return false;

        A++;
        B++;
    }

    return *A == *B;
}

static void StringAppend(char *Destination, const char *Source, size_t Size)
{
    size_t Length = StringLength(Destination);
    size_t Index = 0;

    while (Length + Index < Size - 1 && Source[Index])
    {
        Destination[Length + Index] = Source[Index];
        Index++;
    }

    Destination[Length + Index] = 0;
}

void FSInitialize(void)
{
    for (int Index = 0; Index < FS_MAX_NODES; Index++)
        Nodes[Index].Used = false;

    Nodes[0].Used = true;
    Nodes[0].Directory = true;
    Nodes[0].Parent = 0;
    Nodes[0].Name[0] = '/';
    Nodes[0].Name[1] = 0;

    CurrentDirectory = 0;
}

static int FindChild(int Parent, const char *Name)
{
    for (int Index = 1; Index < FS_MAX_NODES; Index++)
    {
        if (Nodes[Index].Used &&
            Nodes[Index].Parent == Parent &&
            StringEqual(Nodes[Index].Name, Name))
            return Index;
    }

    return -1;
}

static int ResolvePath(const char *Path)
{
    if (!Path || !Path[0])
        return CurrentDirectory;

    char Copy[FS_PATH_SIZE];
    StringCopy(Copy, Path, sizeof(Copy));

    int Directory = Copy[0] == '/' ? 0 : CurrentDirectory;
    char *Part = Copy;

    while (*Part == '/')
        Part++;

    while (*Part)
    {
        char Name[FS_NAME_SIZE];
        size_t Length = 0;

        while (Part[Length] && Part[Length] != '/')
            Length++;

        if (Length >= FS_NAME_SIZE)
            return -1;

        for (size_t Index = 0; Index < Length; Index++)
            Name[Index] = Part[Index];

        Name[Length] = 0;
        Part += Length;

        while (*Part == '/')
            Part++;

        if (StringEqual(Name, "."))
            continue;

        if (StringEqual(Name, ".."))
        {
            Directory = Nodes[Directory].Parent;
            continue;
        }

        int Child = FindChild(Directory, Name);

        if (Child < 0)
            return -1;

        if (*Part && !Nodes[Child].Directory)
            return -1;

        Directory = Child;
    }

    return Directory;
}

static bool SplitPath(const char *Path, int *Parent, char *Name)
{
    if (!Path || !Path[0])
        return false;

    char Copy[FS_PATH_SIZE];
    StringCopy(Copy, Path, sizeof(Copy));

    size_t Length = StringLength(Copy);

    while (Length > 1 && Copy[Length - 1] == '/')
        Copy[--Length] = 0;

    char *Last = Copy;

    for (size_t Index = 0; Copy[Index]; Index++)
    {
        if (Copy[Index] == '/')
            Last = &Copy[Index + 1];
    }

    if (!Last[0] || StringLength(Last) >= FS_NAME_SIZE)
        return false;

    StringCopy(Name, Last, FS_NAME_SIZE);

    if (Last == Copy)
    {
        *Parent = CurrentDirectory;
    }
    else
    {
        char ParentPath[FS_PATH_SIZE];
        size_t ParentLength = (size_t)(Last - Copy);

        if (ParentLength == 1 && Copy[0] == '/')
        {
            *Parent = 0;
        }
        else
        {
            Copy[ParentLength - 1] = 0;
            *Parent = ResolvePath(Copy);
        }
    }

    return *Parent >= 0 && Nodes[*Parent].Directory;
}

static int CreateNode(const char *Path, bool Directory)
{
    int Parent;
    char Name[FS_NAME_SIZE];

    if (!SplitPath(Path, &Parent, Name))
        return -1;

    if (FindChild(Parent, Name) >= 0)
        return -1;

    for (int Index = 1; Index < FS_MAX_NODES; Index++)
    {
        if (!Nodes[Index].Used)
        {
            Nodes[Index].Used = true;
            Nodes[Index].Directory = Directory;
            Nodes[Index].Parent = Parent;
            StringCopy(Nodes[Index].Name, Name, FS_NAME_SIZE);
            Nodes[Index].Data[0] = 0;
            return Index;
        }
    }

    return -1;
}

void FSPwd(void)
{
    int Stack[FS_MAX_NODES];
    int Count = 0;
    int Directory = CurrentDirectory;
    char Path[FS_PATH_SIZE] = "/";

    while (Directory != 0 && Count < FS_MAX_NODES)
    {
        Stack[Count++] = Directory;
        Directory = Nodes[Directory].Parent;
    }

    for (int Index = Count - 1; Index >= 0; Index--)
    {
        StringAppend(Path, Nodes[Stack[Index]].Name, sizeof(Path));

        if (Index > 0)
            StringAppend(Path, "/", sizeof(Path));
    }

    PrintLine(Path);
}

void FSPrintPrompt(void)
{
    int Stack[FS_MAX_NODES];
    int Count = 0;
    int Directory = CurrentDirectory;

    Print("STATUSOS");

    while (Directory != 0 && Count < FS_MAX_NODES)
    {
        Stack[Count++] = Directory;
        Directory = Nodes[Directory].Parent;
    }

    for (int Index = Count - 1; Index >= 0; Index--)
    {
        Print("/");
        Print(Nodes[Stack[Index]].Name);
    }

    Print("> ");
}

void FSChangeDirectory(const char *Path)
{
    int Directory = ResolvePath(Path);

    if (Directory < 0 || !Nodes[Directory].Directory)
    {
        PrintLine("Directory not found.");
        return;
    }

    CurrentDirectory = Directory;
}

void FSList(void)
{
    bool Found = false;

    for (int Index = 1; Index < FS_MAX_NODES; Index++)
    {
        if (!Nodes[Index].Used ||
            Nodes[Index].Parent != CurrentDirectory)
            continue;

        Print(Nodes[Index].Name);

        if (Nodes[Index].Directory)
            Print("/");

        PrintLine("");
        Found = true;
    }

    if (!Found)
        PrintLine("Directory is empty.");
}

void FSMakeDirectory(const char *Path)
{
    if (CreateNode(Path, true) < 0)
        PrintLine("Could not create directory.");
    else
        PrintLine("Directory created.");
}

void FSTouch(const char *Path)
{
    if (CreateNode(Path, false) < 0)
        PrintLine("Could not create file.");
    else
        PrintLine("File created.");
}

void FSCat(const char *Path)
{
    int File = ResolvePath(Path);

    if (File < 0 || Nodes[File].Directory)
    {
        PrintLine("File not found.");
        return;
    }

    PrintLine(Nodes[File].Data);
}

void FSWrite(const char *Path, const char *Text, bool Append)
{
    int File = ResolvePath(Path);

    if (File < 0)
        File = CreateNode(Path, false);

    if (File < 0 || Nodes[File].Directory)
    {
        PrintLine("Could not write file.");
        return;
    }

    if (!Append)
        Nodes[File].Data[0] = 0;

    StringAppend(Nodes[File].Data, Text, FS_DATA_SIZE);
    PrintLine("File saved.");
}

void FSRemoveFile(const char *Path)
{
    int File = ResolvePath(Path);

    if (File < 0 || Nodes[File].Directory)
    {
        PrintLine("File not found.");
        return;
    }

    Nodes[File].Used = false;
    PrintLine("File deleted.");
}

void FSRemoveDirectory(const char *Path)
{
    int Directory = ResolvePath(Path);

    if (Directory <= 0 || !Nodes[Directory].Directory)
    {
        PrintLine("Directory not found.");
        return;
    }

    for (int Index = 1; Index < FS_MAX_NODES; Index++)
    {
        if (Nodes[Index].Used && Nodes[Index].Parent == Directory)
        {
            PrintLine("Directory is not empty.");
            return;
        }
    }

    Nodes[Directory].Used = false;
    PrintLine("Directory deleted.");
}

static void FSTreeLevel(int Directory, int Level)
{
    for (int Index = 1; Index < FS_MAX_NODES; Index++)
    {
        if (!Nodes[Index].Used || Nodes[Index].Parent != Directory)
            continue;

        for (int Space = 0; Space < Level; Space++)
            Print("  ");

        Print(Nodes[Index].Name);

        if (Nodes[Index].Directory)
        {
            PrintLine("/");
            FSTreeLevel(Index, Level + 1);
        }
        else
        {
            PrintLine("");
        }
    }
}

void FSTree(void)
{
    FSTreeLevel(CurrentDirectory, 0);
}
