#ifndef __HEADLESS_H__
#define __HEADLESS_H__

#ifdef __cplusplus
extern "C" {
#endif

// Runs the headless editor: parses flags, executes the -script file and writes screenshots.
// Returns a process exit code (0 on success).
int headless_run(int argc, char* argv[]);

#ifdef __cplusplus
}
#endif

#endif
