#include "logging.h"

using namespace splashkit_lib;

void run_logging_test()
{
    write_line("[EXPECTED] Sample WARNING and ERROR messages are part of this logging demo.");

    const auto log_samples = [] {
        log(NONE, "Sample message without a severity");
        log(INFO, "Sample info");
        log(DEBUG, "Sample debug");
        log(WARNING, "[EXPECTED] Sample warning");
        log(ERROR, "[EXPECTED] Sample error");
    };

    write_line("\nConsole and test_logging.log");
    init_custom_logger("test_logging", true, LOG_CONSOLE_AND_FILE);
    log_samples();

    write_line("\nConsole only");
    init_custom_logger(LOG_CONSOLE);
    log_samples();

    write_line("\nLog file only");
    write_line("  The final batch replaces the contents of test_logging.log.");
    init_custom_logger("test_logging", true, LOG_FILE_ONLY);
    log_samples();
    init_custom_logger(LOG_CONSOLE);
}
