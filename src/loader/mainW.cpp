#if defined(_WIN32) || defined(__MINGW32__)
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <sys/stat.h>

#include <filesystem>
#include <string>
#include <vector>
#include <winsock2.h>
#include <windows.h>
#include <libgen.h>

#include "glad/gl.h"
#include "elfLoader/alsa2sdlBridge.hpp"
#include "elfLoader/segaapiBridge.hpp"
#include "elfLoader/gccBridge.hpp"
#include "elfLoader/ipcBridge.hpp"
#include "elfLoader/elfLoader.hpp"
#include "elfLoader/filesystemBridge.hpp"
#include "elfLoader/libcBridge.hpp"
#include "elfLoader/gccBridge.hpp"
#include "elfLoader/graphicsBridge.hpp"
#include "elfLoader/pthreadBridge.hpp"
#include "elfLoader/regexBridge.hpp"
#include "elfLoader/termiosBridge.hpp"
#include "elfLoader/networkBridge.hpp"
#include "elfLoader/mathBridge.hpp"
#include "elfLoader/sysBridge.hpp"
#include "elfLoader/rawThrillsBridge.hpp"
#include "elfLoader/libcMoreBridge.hpp"
#include "elfLoader/symbolResolver.hpp"
#include "elfLoader/pthread/pthreadEmu.hpp"
#include "loader/config/config.h"
#include "log/log.h"
#include "log/logFile.h"
#include "graphics/gpuVendor.h"
#include "init.h"
#include "patching/patch.h"
#include "input/sdlInput.h"
#include "mainShared.h"
#include "gui/gui.h"
#include "agent/agent.h"
#include "redirections/writeDir.h"

// On a laptop with two GPUs (NVIDIA Optimus, AMD PowerXpress), the dedicated one: the games were written for NVIDIA's
// (Gaelco's draw with its register combiners, translated for the others by nvEmulation.cpp)
extern "C"
{
    __declspec(dllexport) DWORD NvOptimusEnablement = 1;
    __declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}

std::string g_absoluteElfPath;
extern "C" { uint32_t partialElfCrc = 0; } // read from C (config.c)

extern SDLControllers sdlJoysticks;

extern "C" int gGrp;
extern "C" uint32_t gId;

extern "C" { HMODULE hGlDLL = NULL; } // read from C (gpuVendor.c)

extern "C" int jvsTestPressedRecently();

// The command line and the folder the loader was started from: segabootSupervise starts each program with them
static int s_argc = 0;
static char **s_argv = NULL;
static char s_startDir[MAX_PATH_LENGTH] = "";
static time_t s_startTime = 0;
static const char *s_writeDir = NULL; // --write-dir
static const char *s_seedDir = NULL;  // --seed-dir
static bool s_segabootChild = false;  // --segaboot-child: started by segabootSupervise, which reads the exit code

// The exit codes a program started by segabootSupervise ends with to ask for the next one
static const int SEGABOOT_EXIT_TEST = 0x5E6A0001; // the game left on Test: the test menu next
static const int SEGABOOT_EXIT_GAME = 0x5E6A0002; // the test menu ended: the game again

// What an exception, or the exit code of a process ended by one, means; NULL for any other value
static const char *exceptionName(DWORD code)
{
    switch (code)
    {
        case EXCEPTION_ACCESS_VIOLATION:
            return "access violation";
        case EXCEPTION_IN_PAGE_ERROR:
            return "memory page not readable (disk or network)";
        case EXCEPTION_ILLEGAL_INSTRUCTION:
            return "illegal instruction";
        case EXCEPTION_PRIV_INSTRUCTION:
            return "privileged instruction";
        case EXCEPTION_INT_DIVIDE_BY_ZERO:
            return "integer division by zero";
        case EXCEPTION_INT_OVERFLOW:
            return "integer overflow";
        case EXCEPTION_DATATYPE_MISALIGNMENT:
            return "misaligned data";
        case EXCEPTION_STACK_OVERFLOW:
            return "stack overflow";
        case EXCEPTION_BREAKPOINT:
            return "breakpoint";
        case 0xC0000135:
            return "a DLL was not found";
        case 0xC0000142:
            return "a DLL failed to initialise";
        case 0xC0000374:
            return "heap corruption";
        case 0xC0000409:
            return "fast fail (stack buffer overrun)";
        case 0xC000013A:
            return "stopped by Ctrl+C or the console closed";
        default:
            return NULL;
    }
}

// One line of a crash's report, straight to the standard error's handle: the crashing thread may hold the C runtime's
// locks (stdout, the heap), so neither printf nor malloc
static void crashLine(const char *format, ...)
{
    char line[256];
    va_list args;
    va_start(args, format);
    int length = vsnprintf(line, sizeof(line), format, args);
    va_end(args);
    if (length < 0)
        return;
    if (length >= (int)sizeof(line))
        length = (int)sizeof(line) - 1;
    DWORD written;
    WriteFile(GetStdHandle(STD_ERROR_HANDLE), line, (DWORD)length, &written, NULL);
}

// A Windows module and the offset in it, else the game: its ELF and libraries are not modules of Windows
static void describeAddress(const void *address, char *text, size_t size)
{
    HMODULE module = NULL;
    char path[MAX_PATH];
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           (LPCSTR)address, &module) &&
        GetModuleFileNameA(module, path, sizeof(path)))
    {
        const char *name = strrchr(path, '\\');
        snprintf(text, size, "%s + 0x%lX", name ? name + 1 : path, (unsigned long)((const char *)address - (const char *)module));
    }
    else
    {
        snprintf(text, size, "the game's code or libraries");
    }
}

// An exception nothing handled, reported before the process ends: what, where, the registers, the code addresses on
// the stack. The process then ends with the exception's code, which segabootSupervise logs
static LONG WINAPI reportCrash(PEXCEPTION_POINTERS info)
{
    static volatile LONG reported = 0;
    if (InterlockedExchange(&reported, 1)) // another thread at the same time: the first one's report is finished
    {
        Sleep(1000);
        return EXCEPTION_CONTINUE_SEARCH;
    }
    const EXCEPTION_RECORD *record = info->ExceptionRecord;
    const CONTEXT *context = info->ContextRecord;
    const DWORD code = record->ExceptionCode;
    const char *name = exceptionName(code);
    if (code == EXCEPTION_STACK_OVERFLOW) // little stack left: this line only
    {
        crashLine("CRASH: stack overflow at 0x%08lX, thread %lu\r\n", (unsigned long)record->ExceptionAddress, GetCurrentThreadId());
        return EXCEPTION_CONTINUE_SEARCH;
    }

    char detail[48] = "";
    if ((code == EXCEPTION_ACCESS_VIOLATION || code == EXCEPTION_IN_PAGE_ERROR) && record->NumberParameters >= 2)
    {
        const ULONG_PTR kind = record->ExceptionInformation[0];
        snprintf(detail, sizeof(detail), ", %s address 0x%08lX", kind == 0 ? "reading" : kind == 1 ? "writing" : "executing",
                 (unsigned long)record->ExceptionInformation[1]);
    }
    crashLine("CRASH: %s (0x%08lX)%s\r\n", name ? name : "exception", code, detail);
    char where[128];
    describeAddress(record->ExceptionAddress, where, sizeof(where));
    crashLine("CRASH: at 0x%08lX (%s), thread %lu\r\n", (unsigned long)record->ExceptionAddress, where, GetCurrentThreadId());
    crashLine("CRASH: eax=%08lX ebx=%08lX ecx=%08lX edx=%08lX esi=%08lX edi=%08lX ebp=%08lX esp=%08lX\r\n", context->Eax,
              context->Ebx, context->Ecx, context->Edx, context->Esi, context->Edi, context->Ebp, context->Esp);

    // What the stack holds that points to code, the most recent first: the calls in progress, and some left by older ones
    char line[200];
    int length = snprintf(line, sizeof(line), "CRASH: code addresses on the stack:");
    MEMORY_BASIC_INFORMATION region;
    const DWORD *stack = (const DWORD *)context->Esp;
    if (VirtualQuery(stack, &region, sizeof(region)) && region.State == MEM_COMMIT && !(region.Protect & (PAGE_GUARD | PAGE_NOACCESS)))
    {
        const DWORD *end = (const DWORD *)((const char *)region.BaseAddress + region.RegionSize);
        if (end > stack + 2048)
            end = stack + 2048;
        const DWORD executable = PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
        for (int found = 0; stack < end && found < 12; stack++)
        {
            MEMORY_BASIC_INFORMATION target;
            if (*stack < 0x10000 || !VirtualQuery((const void *)*stack, &target, sizeof(target)) || target.State != MEM_COMMIT ||
                !(target.Protect & executable))
                continue;
            length += snprintf(line + length, sizeof(line) - length, " %08lX", *stack);
            found++;
        }
    }
    crashLine("%s\r\n", line);
    return EXCEPTION_CONTINUE_SEARCH;
}

static bool isTestModeArg(const char *arg)
{
    return strcmp(arg, "-t") == 0 || strcmp(arg, "--test") == 0;
}

// The flag a game leaves for the boot program when Test is pressed, in its folder (/tmp/segaboot is redirected there):
// "test", "testmode" for OutRun. Only one written during this run counts, and it is removed, as the boot program does.
static bool takeTestFlag()
{
    bool found = false;
    for (const char *flag : {"tmp/segaboot/test", "tmp/segaboot/testmode"})
    {
        struct _stat64 info;
        if (_stat64(flag, &info) == 0 && info.st_mtime >= s_startTime)
        {
            found = true;
            remove(flag);
        }
    }
    return found;
}

// One argument on a Windows command line, quoted as CommandLineToArgvW reads it back (a path ending with a backslash)
static std::string quoteArg(const std::string &arg)
{
    std::string quoted = "\"";
    size_t backslashes = 0;
    for (char c : arg)
    {
        if (c == '\\')
        {
            backslashes++;
            continue;
        }
        quoted.append(c == '"' ? backslashes * 2 + 1 : backslashes, '\\');
        backslashes = 0;
        quoted += c;
    }
    quoted.append(backslashes * 2, '\\');
    return quoted + "\"";
}

// Opening a controller can hang for ever inside Windows' DirectInput, two of its own threads waiting for each other
// (seen in a memory dump; a report sent by the device at the wrong moment is the likely cause). Nothing in that process
// can undo it: only the one that waits for it can end it and start the game again.
static const DWORD CONTROLLERS_LIMIT_MS = 15000; // an opening takes well under a second; a wheel just switched on, more
static const DWORD ENDED_LIMIT_MS = 5000;

static void controllersEventName(char *name, size_t size, DWORD processId, const char *stage)
{
    snprintf(name, size, "Local\\linuxloader-%lu-controllers-%s", (unsigned long)processId, stage);
}

// The game's program, around the opening of the controllers and of the wheel's force feedback (init.c)
extern "C" void controllersOpening(int opening)
{
    if (!s_segabootChild)
        return;
    char name[64];
    controllersEventName(name, sizeof(name), GetCurrentProcessId(), opening ? "opening" : "opened");
    if (HANDLE event = OpenEventA(EVENT_MODIFY_STATE, FALSE, name))
    {
        SetEvent(event);
        CloseHandle(event);
    }
}

// Waits until the program ends or has its controllers open; true when it is stuck opening them
static bool controllersStuck(HANDLE process, HANDLE opening, HANDLE opened)
{
    if (!opening || !opened)
        return false;
    HANDLE begun[] = {process, opening};
    if (WaitForMultipleObjects(2, begun, FALSE, INFINITE) != WAIT_OBJECT_0 + 1)
        return false;
    HANDLE done[] = {process, opened};
    return WaitForMultipleObjects(2, done, FALSE, CONTROLLERS_LIMIT_MS) == WAIT_TIMEOUT;
}

// What Sega's boot program does on a cabinet: it starts the game, the test menu when the game leaves on Test, and the
// game again when the test menu ends. The process the front end started plays that part: each program runs in a
// process of its own, and this one ends only with the last of them, with its exit code. A front end that waits for it
// ("start /WAIT") does not come back while the test menu or the game runs. The programs end with this process
// whoever stops it (a job that kills them when it closes); the picker waits for them all.
static int segabootSupervise(int argc, char **argv)
{
    char exe[MAX_PATH];
    GetModuleFileNameA(NULL, exe, MAX_PATH);
    bool testMode = false;
    for (int i = 1; i < argc; i++)
        testMode = testMode || isTestModeArg(argv[i]);

    HANDLE job = CreateJobObjectA(NULL, NULL);
    if (job)
    {
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits = {};
        limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof(limits));
    }
    bool startedAgain = false; // after a program stuck opening the controllers: once, then the run ends
    while (true)
    {
        std::string command = quoteArg(exe);
        if (testMode)
            command += " -t";
        for (int i = 1; i < argc; i++)
            if (!isTestModeArg(argv[i]))
                command += " " + quoteArg(argv[i]);
        command += " --segaboot-child";

        // The same console and standard handles: a front end's "> log.txt" gets every program's output
        STARTUPINFOA startup = {};
        startup.cb = sizeof(startup);
        startup.dwFlags = STARTF_USESTDHANDLES;
        startup.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
        startup.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
        startup.hStdError = GetStdHandle(STD_ERROR_HANDLE);
        PROCESS_INFORMATION process = {};
        std::vector<char> commandLine(command.begin(), command.end());
        commandLine.push_back('\0');
        // Started by the front end in the foreground, this process may give the foreground: to the game's window
        AllowSetForegroundWindow(ASFW_ANY);
        if (!CreateProcessA(exe, commandLine.data(), NULL, NULL, TRUE, CREATE_SUSPENDED, NULL, s_startDir, &startup,
                            &process))
        {
            log_fatal("Could not start %s (error %lu)", command.c_str(), GetLastError());
            return 1;
        }
        if (job)
            AssignProcessToJobObject(job, process.hProcess);
        char name[64];
        controllersEventName(name, sizeof(name), process.dwProcessId, "opening");
        HANDLE opening = CreateEventA(NULL, TRUE, FALSE, name);
        controllersEventName(name, sizeof(name), process.dwProcessId, "opened");
        HANDLE opened = CreateEventA(NULL, TRUE, FALSE, name);
        ResumeThread(process.hThread);
        CloseHandle(process.hThread);
        bool stuck = controllersStuck(process.hProcess, opening, opened);
        if (opening)
            CloseHandle(opening);
        if (opened)
            CloseHandle(opened);
        if (stuck)
        {
            // Gone before the next start: the wheel is held until then
            TerminateProcess(process.hProcess, 1);
            bool ended = WaitForSingleObject(process.hProcess, ENDED_LIMIT_MS) == WAIT_OBJECT_0;
            CloseHandle(process.hProcess);
            log_error("The controllers still not opened after %lu s: %s",
                      (unsigned long)(CONTROLLERS_LIMIT_MS / 1000),
                      !ended         ? "the game's program cannot be ended, the run stops here"
                      : startedAgain ? "the second time in a row, the run stops here"
                                     : "the game's program ended and started again");
            if (!ended || startedAgain)
                return 1;
            startedAgain = true;
            continue;
        }
        startedAgain = false;
        WaitForSingleObject(process.hProcess, INFINITE);
        DWORD code = 1;
        GetExitCodeProcess(process.hProcess, &code);
        CloseHandle(process.hProcess);

        if ((int)code == SEGABOOT_EXIT_TEST)
            log_info("Test pressed: the test menu");
        else if ((int)code == SEGABOOT_EXIT_GAME)
            log_info("Leaving the test menu: the game again");
        else
        {
            // At every log level: a run that stops early leaves no other trace of how it ended
            if (const char *name = exceptionName(code))
                log_error("The game's program crashed: %s (exit code 0x%08lX)", name, code);
            else if (code >= 0xC0000000)
                log_error("The game's program ended with the Windows error 0x%08lX", code);
            else
                log_warn("The game's program ended (exit code %ld)", (long)code);
            return (int)code;
        }
        testMode = (int)code == SEGABOOT_EXIT_TEST;
    }
}

// The code the program ends with, for segabootSupervise: the test menu next when Test was pressed during the game,
// the game again when the test menu ends. Called when the game's program ends by itself (exit, or back from main),
// not for ExitGame or a closed window, which end the whole run.
int segabootExitCode(int status)
{
    if (!s_segabootChild || !s_argv || agentActive()) // an agent drives one program: it starts the next one itself
        return status;
    bool testMode = false;
    for (int i = 1; i < s_argc; i++)
        testMode = testMode || isTestModeArg(s_argv[i]);
    if (testMode)
        return SEGABOOT_EXIT_GAME;
    bool testFlag = takeTestFlag();
    // OutRun 2 leaves the same flag when it ends because the link lost a cabinet, to join the link anew: the game again,
    // which waits for the other cabinets, and not the test menu
    if (testFlag && status == 0 && (gId == OUTRUN_2_SP_SDX_SBMB || gId == OUTRUN_2_SP_SDX_SBMB_REVA) &&
        !jvsTestPressedRecently())
    {
        log_warn("OutRun 2 ended without Test pressed (the link lost a cabinet): the game again");
        return SEGABOOT_EXIT_GAME;
    }
    if (testFlag || jvsTestPressedRecently()) // the flag, or Test pressed just before
        return SEGABOOT_EXIT_TEST;
    return status;
}

LONG CALLBACK myVectoredHandler(PEXCEPTION_POINTERS ExceptionInfo)
{
    DWORD exceptionCode = ExceptionInfo->ExceptionRecord->ExceptionCode;
    PCONTEXT ctx = ExceptionInfo->ContextRecord;

    if (exceptionCode == EXCEPTION_ACCESS_VIOLATION || exceptionCode == EXCEPTION_PRIV_INSTRUCTION)
    {
        uint8_t *pint = (uint8_t *)ctx->Eip;
        if (pint && !IsBadReadPtr(pint, 2) && pint[0] == 0xCD && pint[1] == 0x80)
        {
            if (ctx->Eax == 0xE0)
            {
                ctx->Eax = (DWORD)PthreadEmu::pthreadSelf();
                ctx->Eip += 2;
                return EXCEPTION_CONTINUE_EXECUTION;
            }
        }
    }

    // LL_FAULTS=1: every access violation as it happens, handled later or not (a crash whose report never comes:
    // its stack, its handler gone)
    static const bool faults = getenv("LL_FAULTS") != NULL;
    if (faults && exceptionCode == EXCEPTION_ACCESS_VIOLATION)
    {
        char where[128];
        describeAddress(ExceptionInfo->ExceptionRecord->ExceptionAddress, where, sizeof(where));
        crashLine("FAULT: at 0x%08lX (%s), %s 0x%08lX, thread %lu, esp=%08lX ebp=%08lX eax=%08lX ecx=%08lX edx=%08lX\r\n",
                  (unsigned long)ctx->Eip, where, ExceptionInfo->ExceptionRecord->ExceptionInformation[0] ? "writing" : "reading",
                  (unsigned long)ExceptionInfo->ExceptionRecord->ExceptionInformation[1], GetCurrentThreadId(), ctx->Esp,
                  ctx->Ebp, ctx->Eax, ctx->Ecx, ctx->Edx);
        const uint32_t *stack = (const uint32_t *)ctx->Esp;
        if (!IsBadReadPtr(stack, 64 * 4))
            for (int i = 0; i < 64; i += 8)
                crashLine("FAULT: stack+%02X %08X %08X %08X %08X %08X %08X %08X %08X\r\n", i * 4, stack[i], stack[i + 1],
                          stack[i + 2], stack[i + 3], stack[i + 4], stack[i + 5], stack[i + 6], stack[i + 7]);
    }

    return EXCEPTION_CONTINUE_SEARCH;
}

void initBridges()
{
    FileSystemBridge::initBridges();
    GraphicsBridge::initBridges();
    LibcBridge::initBridges();
    PthreadBridge::initBridges();
    TermiosBridge::initBridges();
    GccBridge::initBridges();
    NetworkBridge::initBridges();
    IpcBridge::initBridges();
    SegaApiBridge::initBridges();
    Alsa2SdlBridge::initBridges();
    RegexBridge::initBridges();
    MathBridge::initBridges();
    SysBridge::initBridges();
    RawThrillsBridge::initBridges();
    LibcMoreBridge::initBridges(); // last: some are the others' under glibc's internal names
}

#ifdef _MSC_VER
// The UCRT kills the process when a CRT function gets an invalid argument (a bad fd from the game, a NULL
// stream...). Return the error to the caller instead, as msvcrt.dll does in the MinGW build.
static void ignoreInvalidParameter(const wchar_t *, const wchar_t *, const wchar_t *, unsigned int, uintptr_t)
{
}
#endif

int main(int argc, char *argv[], char *envp[])
{
    // No system box on a public cabinet: a library Windows cannot load, a missing drive or a crash ends with a log
    // line and an exit code, not a window that outlives the loader in front of everything and waits for a click
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(reportCrash);
#ifdef _MSC_VER
    _set_invalid_parameter_handler(ignoreInvalidParameter);
#endif
    logSetMinLevel(LOG_WARN);
    // LL_LOG=warn, info, debug or trace: that much of the log, unbuffered so that a crash keeps it
    if (const char *level = getenv("LL_LOG"))
    {
        logSetMinLevel(strcmp(level, "trace") == 0   ? LOG_TRACE
                       : strcmp(level, "debug") == 0 ? LOG_DEBUG
                       : strcmp(level, "warn") == 0  ? LOG_WARN
                                                     : LOG_INFO);
        setvbuf(stdout, NULL, _IONBF, 0);
    }

    // --agent / --agent-show: the game driven over stdin/stdout (agent/agent.c); --write-dir PATH: the folder
    // everything is written to, --seed-dir PATH: the templates of its first files (redirections/writeDir.c). Not
    // arguments of the game.
    static std::vector<char *> args;
    int agentMode = 0;
    bool agentDevices = false;
    const int rawArgc = argc; // as given, for the programs segabootSupervise starts
    char **const rawArgv = argv;
    for (int i = 0; i < argc; i++)
    {
        if (strcmp(argv[i], "--agent") == 0)
            agentMode = 1;
        else if (strcmp(argv[i], "--agent-show") == 0)
            agentMode = 2;
        else if (strcmp(argv[i], "--agent-inputs") == 0)
            agentDevices = true;
        else if (strcmp(argv[i], "--segaboot-child") == 0)
            s_segabootChild = true;
        else if (strncmp(argv[i], "--write-dir=", 12) == 0)
            s_writeDir = argv[i] + 12;
        else if (strcmp(argv[i], "--write-dir") == 0 && i + 1 < argc)
            s_writeDir = argv[++i];
        else if (strncmp(argv[i], "--seed-dir=", 11) == 0)
            s_seedDir = argv[i] + 11;
        else if (strcmp(argv[i], "--seed-dir") == 0 && i + 1 < argc)
            s_seedDir = argv[++i];
        else if (strncmp(argv[i], "--set=", 6) == 0)
            configAddOverride(argv[i] + 6);
        else if (strcmp(argv[i], "--set") == 0 && i + 1 < argc)
            configAddOverride(argv[++i]);
        else
            args.push_back(argv[i]);
    }
    if (agentMode)
        agentInit(agentMode == 2, agentDevices);
    // Output into a pipe (LOG_FILE's, log/logFile.c, or a front end's): each line through it at once, as on a console,
    // and none lost when the game crashes. Not the agent's, its answers flushed by the agent
    else if (GetFileType(GetStdHandle(STD_OUTPUT_HANDLE)) == FILE_TYPE_PIPE)
        setvbuf(stdout, NULL, _IONBF, 0);
    argc = (int)args.size();
    args.push_back(NULL);
    argv = args.data();

    // Started without a game: the game picker
    if (argc == 1)
        return guiRunPicker(argv[0]);

    char command[MAX_PATH_LENGTH] = {0};
    char originalDir[MAX_PATH_LENGTH] = {0};
    char gameELF[MAX_PATH_LENGTH] = {0};
    char libraryPath[MAX_PATH_LENGTH] = {0};
    char gamePath[MAX_PATH_LENGTH] = {0};

    log_info("Parsing arguments...\n");
    int parsed = parseArgs(argc, argv, command, originalDir, gameELF, libraryPath);
    if (parsed == PARSE_ARGS_FAILURE) // an unknown option
        return EXIT_FAILURE;
    if (parsed != PARSE_ARGS_SUCCESS)
        return EXIT_SUCCESS;
    s_argc = argc;
    s_argv = argv;
    s_startTime = time(NULL);
    snprintf(s_startDir, sizeof(s_startDir), "%s", originalDir);

    // The game, its test menu and the game again, each in a process of its own (segabootSupervise); their lines also
    // in linuxloader.log, the previous run's kept as linuxloader.old.log (LOG_FILE, log/logFile.c)
    if (!agentMode && !s_segabootChild)
    {
        char writeRoot[MAX_PATH_LENGTH];
        writeDirRootFor(s_writeDir, configPath, writeRoot, sizeof(writeRoot));
        bool logging = logFileWanted(configPath, writeRoot) && logFileStart(writeRoot);
        int code = segabootSupervise(rawArgc, rawArgv);
        if (logging)
            logFileStop();
        return code;
    }

    char elfPath[MAX_PATH_LENGTH];
    char elfArgs[MAX_PATH_LENGTH] = "";

    char *spacePos = strchr(gameELF, ' ');
    if (spacePos != NULL)
    {
        size_t elfPathLen = spacePos - gameELF;
        strncpy(elfPath, gameELF, elfPathLen);
        elfPath[elfPathLen] = '\0';
        strcpy(elfArgs, spacePos + 1);
    }
    else
    {
        strcpy(elfPath, gameELF);
    }

    ElfLoader::PreReserveAddressSpace(elfPath);

    log_info("Initializing library search paths...\n");
    GetCurrentDirectoryA(MAX_PATH_LENGTH, gamePath);
    SymbolResolver::GetInstance().InitSearchPaths(libraryPath, gamePath);

    // Install Exception Handler (BEFORE any C++ code runs)
    if (!AddVectoredExceptionHandler(1, myVectoredHandler))
        log_error("Failed to register MyVectoredHandler");

    log_info("Initializing bridges...\n");
    initBridges();

    // The settings, and what the game writes, in the write folder when there is one
    writeDirSettings(s_writeDir, s_seedDir, &configPath, &controlsPath);

    log_info("Loading ELF file: %s\n", elfPath);
    ElfLoader loader;

    if (!loader.Load(elfPath))
    {
        log_fatal("Failed to load ELF file: %s", elfPath);
        return 1;
    }

    uint8_t *baseAddr = (uint8_t *)loader.GetBaseAddress();
    if (baseAddr)
        partialElfCrc = getCrc32Mem(baseAddr + 10, 0x4000);

    initConfig(configPath);
    writeDirEnterGame(getConfig()->gameShortTitle); // from now on the current folder
    // The files still written when the write folder is refused: [Paths] TEMP_WRITES, and the boards' memories the
    // loader keeps (the game modules add theirs, patching/patch.c)
    writeDirTempWrites(getConfig()->tempWrites);
    writeDirTempWrites(getConfig()->eepromPath);
    writeDirTempWrites(getConfig()->sramPath);

    // The game's tmp folder, in the write folder; not made when it is refused (the current folder is then the game's)
    if (!writeDirRefused() && !std::filesystem::exists("tmp"))
        std::filesystem::create_directory("tmp");
    if (!writeDirRefused() && !std::filesystem::exists("tmp\\segaboot"))
        std::filesystem::create_directory("tmp\\segaboot");

    if (agentHidden()) // --agent: a window never shown, frames as fast as they go
    {
        getConfig()->fullscreen = 0;
        getConfig()->fpsLimiter = 0;
    }

    // LL_ZINK=1: OpenGL through Mesa's Zink on Vulkan (ll-deps\zink), its textures in the GPU's memory rather than also in
    // the process's address space (Raw Thrills' Cruis'n Blast fills a 32-bit one through NVIDIA's OpenGL)
    if (getenv("LL_ZINK") != NULL)
    {
        SymbolResolver::GetInstance().AddDllSearchSubPath("zink");
        SetEnvironmentVariableA("GALLIUM_DRIVER", "zink");
        std::string zinkGlPath = SymbolResolver::GetInstance().GetDllSearchBase() + "\\zink\\opengl32.dll";
        hGlDLL = LoadLibraryA(zinkGlPath.c_str());
    }
    else
    {
        hGlDLL = LoadLibraryA("opengl32.dll");
    }

    if (!hGlDLL)
    {
        printf("Failed to load OpenGL!\n");
        return -1;
    }

    log_debug("Initializing main...");
    initMain(configPath, controlsPath);

    // Nirin's cabinet starts it as "a.elf -netuse" (exec/init): without it, main makes no clNetwork and clSeqControl
    // no clBattle, and the game never links
    if (getConfig()->crc32 == NIRIN && elfArgs[0] == '\0')
        strcpy(elfArgs, "-netuse");

    int final_argc = 0;
    char *final_argv_arr[10];

    final_argv_arr[final_argc++] = elfPath;

    if (strlen(elfArgs) > 0)
    {
        char *token = strtok(elfArgs, " ");
        while (token != NULL && final_argc < 9)
        {
            final_argv_arr[final_argc++] = token;
            token = strtok(NULL, " ");
        }
    }
    final_argv_arr[final_argc] = NULL;

    if (!loader.Execute(final_argc, final_argv_arr, envp))
    {
        log_error("Failed to execute ELF file.");
        return 1;
    }

    log_info("ELF Execution Finished");
    return 0;
}

#endif